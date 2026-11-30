// PKTool — Nintendo DS entry point.
//
// Hardware glue only: sets up two 16-bit bitmap backgrounds, feeds buttons
// and touch input to ui::App and copies its canvases to VRAM. Everything
// else lives in ds/app (portable, also rendered on PC by tools/preview).

#include <fat.h>
#include <filesystem.h>
#include <malloc.h>
#include <nds.h>
#include <unistd.h>

#include <algorithm>
#include <cstdlib>
#include <new>
#include <vector>

#include "ds/app/app.h"
#include "ds/app/ui_common.h"
#include "ds/gfx/canvas.h"

using namespace pktool;

namespace {

constexpr size_t kScreenBytes = gfx::kScreenWidth * gfx::kScreenHeight * sizeof(uint16_t);

// Canvases render into RAM and are copied to VRAM in one go, so the screen
// never shows a half-drawn frame.
uint16_t g_topBuffer[gfx::kScreenWidth * gfx::kScreenHeight] __attribute__((aligned(32)));
uint16_t g_bottomBuffer[gfx::kScreenWidth * gfx::kScreenHeight] __attribute__((aligned(32)));

// The GBA slot (Slot-2) of a DS or DS Lite: cartridge ROM at 0x08000000 (read
// 16 bits at a time) and the save chip at 0x0A000000 (8-bit bus). Used by the
// beta, read-only backup of Gen III cartridges (core/saves/gba_cart).
class GbaSlot final : public saves::gba::Bus {
public:
    uint8_t readRom(uint32_t offset) override {
        const uint16_t word = reinterpret_cast<volatile uint16_t*>(GBAROM)[offset >> 1];
        return static_cast<uint8_t>((offset & 1) ? word >> 8 : word & 0xFF);
    }
    uint8_t readSave(uint16_t offset) override { return reinterpret_cast<volatile uint8_t*>(SRAM)[offset]; }
    void writeSave(uint16_t offset, uint8_t value) override { reinterpret_cast<volatile uint8_t*>(SRAM)[offset] = value; }
};

GbaSlot g_gbaSlot;

// The screen fade-in is blended by the 2D engines (free) instead of the CPU:
// BG3 (the bitmap) over the backdrop, which holds the background colour.
void applyFade(int alpha) {  // alpha 0-32: weight of the background colour
    if (alpha <= 0) {
        REG_BLDCNT = 0;
        REG_BLDCNT_SUB = 0;
        return;
    }
    const int evb = alpha / 2;  // the hardware weights go 0-16
    const uint16_t weights = static_cast<uint16_t>((16 - evb) | (evb << 8));
    REG_BLDCNT = BLEND_ALPHA | BLEND_SRC_BG3 | BLEND_DST_BACKDROP;
    REG_BLDCNT_SUB = BLEND_ALPHA | BLEND_SRC_BG3 | BLEND_DST_BACKDROP;
    REG_BLDALPHA = weights;
    REG_BLDALPHA_SUB = weights;
}

void present(uint16_t* topVram, uint16_t* bottomVram) {
    DC_FlushRange(g_topBuffer, kScreenBytes);
    DC_FlushRange(g_bottomBuffer, kScreenBytes);
    dmaCopy(g_topBuffer, topVram, kScreenBytes);
    dmaCopy(g_bottomBuffer, bottomVram, kScreenBytes);
}

#ifdef VPT_TRANSPORTER_PREVIEW
struct TransferFrameContext {
    ui::App* app;
    gfx::Canvas* top;
    gfx::Canvas* bottom;
    uint16_t* topVram;
    uint16_t* bottomVram;
};
void presentTransferFrame(void* ctx) {
    auto& c=*static_cast<TransferFrameContext*>(ctx);
    // Called on ARM9 by the same update() that owns the SD transaction,
    // between I/O chunks only. Do not scan keys or reenter app.update().
    c.app->draw(*c.top,*c.bottom);
    swiWaitForVBlank();
    present(c.topVram,c.bottomVram);
}
// Original, synthesized 8-bit one-shot sound effects. No Pokémon/Nintendo
// samples, copyrighted music, external files, timers, or heap allocations.
// Two permanent buffers allow adjacent cues to finish without overwriting
// live DMA audio in the other buffer.
constexpr int kSfxLength=2048;
constexpr int kSfxHz=11025;
alignas(32) int8_t gSfx[2][kSfxLength]{};
int gSfxNext=0;
void playTransferSound(void*,ui::TransferCue cue) {
    int start=440,end=660;
    switch(cue) {
        case ui::TransferCue::Depart: start=420;end=670;break;
        case ui::TransferCue::Capture: start=770;end=320;break;
        case ui::TransferCue::Transform: start=440;end=900;break;
        case ui::TransferCue::Reveal: start=520;end=880;break;
        case ui::TransferCue::Arrive: start=720;end=970;break;
        case ui::TransferCue::QuickArrive: start=720;end=830;break;
        case ui::TransferCue::Complete: start=600;end=960;break;
    }
    auto& buffer=gSfx[gSfxNext];
    gSfxNext^=1;
    uint32_t phase=0;
    for(int i=0;i<kSfxLength;++i) {
        const int hz=start+(end-start)*i/kSfxLength;
        phase=(phase+static_cast<uint32_t>(hz)*65536u/kSfxHz)&65535u;
        // Gently filtered chiptune-like triangle; short envelope prevents
        // clicks. The amplitude stays low so navigation sounds aren't harsh.
        const int triangle=phase<32768u?
            -128+static_cast<int>(phase)*256/32768:
            128-static_cast<int>(phase-32768u)*256/32768;
        const int fadeIn=std::min(128,i*128/80);
        const int fadeOut=std::min(128,(kSfxLength-i)*128/380);
        const int amplitude=44*std::min(fadeIn,fadeOut)/128;
        buffer[i]=static_cast<int8_t>(triangle*amplitude/128);
    }
    DC_FlushRange(buffer,sizeof(buffer));
    soundPlaySample(buffer,SoundFormat_8Bit,sizeof(buffer),kSfxHz,
                    cue==ui::TransferCue::QuickArrive?40:70,64,false,0);
}
#endif

// Free heap: what malloc has handed back plus what it can still grow into.
size_t freeMemory() {
    struct mallinfo info = mallinfo();
    return static_cast<size_t>(info.fordblks) + static_cast<size_t>(getHeapLimit() - getHeapEnd());
}

// Out of memory: a failed allocation used to abort the program in the middle
// of whatever it was doing, possibly a write, with the SD card's FAT cache not
// flushed. Flush it (unmounting writes the cache back), tell the user and
// leave once a button is pressed.
void onOutOfMemory() {
    fatUnmount("sd");
    fatUnmount("fat");
    consoleDemoInit();
    iprintf("PKTool ran out of memory.\n\nNothing more was written.\nPress any button to exit.\n");
    for (;;) {
        swiWaitForVBlank();
        scanKeys();
        if (keysDown()) break;
    }
    std::exit(1);
}

}  // namespace

int main() {
    std::set_new_handler(onOutOfMemory);
    // The main engine drives the top screen, the sub engine the bottom one.
    videoSetMode(MODE_5_2D);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);
    int topBg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    int bottomBg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    uint16_t* topVram = bgGetGfxPtr(topBg);
    uint16_t* bottomVram = bgGetGfxPtr(bottomBg);

    gfx::Canvas top(g_topBuffer);
    gfx::Canvas bottom(g_bottomBuffer);

    // Boot splash while the SD card is mounted.
    top.clear(gfx::rgb(12, 16, 30));
    bottom.clear(gfx::rgb(12, 16, 30));
    top.text(gfx::kFontLarge, 0, 80, gfx::kScreenWidth, gfx::Align::Center, "PKTool", gfx::rgb(238, 244, 255));
    top.text(gfx::kFontSmall, 0, 100, gfx::kScreenWidth, gfx::Align::Center, "Mounting SD card...",
             gfx::rgb(140, 160, 206));
    present(topVram, bottomVram);
    // Guarantee one visible dark splash frame BEFORE synchronous FAT/NitroFS
    // initialization. This cannot eliminate the loader's pre-main() white
    // screen, but prevents our own SD mount from looking like a freeze.
    swiWaitForVBlank();

    ui::Config config;
    config.storageReady = fatInitDefault();
    top.text(gfx::kFontSmall, 0, 100, gfx::kScreenWidth, gfx::Align::Center,
             "Preparing sprite index...", gfx::rgb(140, 160, 206));
    present(topVram, bottomVram);
    swiWaitForVBlank();
    config.freeMemory = freeMemory;
    // NitroFS gives read access to the sprite pack packed into PKTool.nds.
    // It may change the current device, so restore the SD card afterwards:
    // "/PKTOOL/..." paths (backups, saves) must keep pointing at the SD.
    char sdRoot[64] = "/";
    if (getcwd(sdRoot, sizeof(sdRoot)) == nullptr) {
        sdRoot[0] = '/';
        sdRoot[1] = '\0';
    }
    bool nitroReady = nitroFSInit(nullptr);
    chdir(sdRoot);
    if (nitroReady) {
        config.spriteDirs.push_back("nitro:/sprites");
        config.assetDirs.push_back("nitro:/");  // fonts/cjk.bin, lang/*.bin
    }
    config.spriteDirs.push_back("/PKTOOL/sprites");  // fallback: loaders without NitroFS
    config.assetDirs.push_back("/PKTOOL");
    config.hardwareFade = true;
    if (!isDSiMode()) {  // the DSi and the 3DS have no GBA slot
        sysSetCartOwner(BUS_OWNER_ARM9);
        REG_EXMEMCNT = (REG_EXMEMCNT & ~3) | 3;  // slowest save-chip access (18 cycles), safe for flash
        config.gbaSlot = &g_gbaSlot;
    }
    BG_PALETTE[0] = ui::detail::kBackground & 0x7FFF;  // backdrop the fade blends towards
    BG_PALETTE_SUB[0] = ui::detail::kBackground & 0x7FFF;
#ifdef VPT_TRANSPORTER_PREVIEW
    TransferFrameContext transferFrame{nullptr,&top,&bottom,topVram,bottomVram};
    config.transferFrame=presentTransferFrame;
    config.transferFrameContext=&transferFrame;
    if(config.transporterPreview) {
        soundEnable();
        config.transferCue=playTransferSound;
    }
#endif
    ui::App app(config);
#ifdef VPT_TRANSPORTER_PREVIEW
    transferFrame.app=&app;
#endif

    keysSetRepeat(15, 3);  // held D-pad: first repeat after 1/4 s, then 20 per second
    while (pmMainLoop()) {
        if (app.needsRedraw()) {
            app.draw(top, bottom);
            swiWaitForVBlank();
            present(topVram, bottomVram);
        } else {
            swiWaitForVBlank();
        }
        applyFade(app.fadeAlpha());

        scanKeys();
        ui::Input input;
        input.pressed = keysDown();
        input.repeated = keysDownRepeat();
        if (input.pressed & KEY_TOUCH) {
            touchPosition touch;
            touchRead(&touch);
            input.touched = true;
            input.touchX = touch.px;
            input.touchY = touch.py;
        }
        input.pressed &= 0x0FFF;  // buttons only (KEY_TOUCH and lid bits are handled above)
        input.repeated &= 0x0FFF;
        if (!app.update(input)) {
            break;
        }
    }
    return 0;
}

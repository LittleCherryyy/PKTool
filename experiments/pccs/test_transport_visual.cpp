// SPDX-License-Identifier: GPL-3.0-or-later
#include "experiments/pccs/transport_visual.h"
#include <cassert>
#include <filesystem>
#include <cstdio>
#include <cstdlib>
namespace v=pktool::transport_visual;namespace io=pktool::io;
using E=v::Edition;using C=v::Console;using G=pktool::saves::Game;using S=v::SpriteSet;
int main() {
    for(auto e:{E::Red,E::Green,E::Blue,E::Yellow}) assert(v::console(e)==C::DMG);
    for(auto e:{E::Gold,E::Silver,E::Crystal}) assert(v::console(e)==C::GBCPurple);
    for(auto e:{E::Ruby,E::Sapphire,E::FireRed,E::LeafGreen}) assert(v::console(e)==C::GBAIndigo);
    assert(v::console(E::Emerald)==C::GBASP&&v::console(E::Bank)==C::Bank);
    assert(v::spriteSet({E::Red,true})==S::RedGreenJP&&v::spriteSet({E::Blue,true})==S::BlueJP);
    assert(v::spriteSet({E::Blue,false})==S::RedBlueINT&&v::spriteSet({E::Green,false})==S::Unknown);
    assert(v::spriteSet({E::Gold,false})!=v::spriteSet({E::Silver,false}));
    assert(v::spriteSet({E::Emerald,false})!=v::spriteSet({E::Ruby,false}));
    assert(v::spriteSet({E::Bank,false})==S::BankClassic&&v::spriteSet({E::Bank,false},true)==S::BankPK3);

    // VPT031: edition-specific sheets must not silently alias other editions.
    assert(std::string(v::spriteKind({E::Red,true}))=="transport-redgreen-jp");
    assert(std::string(v::spriteKind({E::Red,false}))=="transport-redblue-int");
    assert(std::string(v::spriteKind({E::Blue,true}))=="transport-blue-jp");
    assert(std::string(v::spriteKind({E::Yellow,false}))=="transport-yellow");
    assert(std::string(v::spriteKind({E::Gold,false},true))=="transport-gold-shiny");
    assert(std::string(v::spriteKind({E::Silver,false},true))=="transport-silver-shiny");
    assert(std::string(v::spriteKind({E::Crystal,false},false))=="transport-crystal");
    assert(std::string(v::spriteKind({E::Ruby,false},false))=="transport-rs");
    assert(std::string(v::spriteKind({E::Sapphire,false},true))=="transport-rs-shiny");
    assert(std::string(v::spriteKind({E::FireRed,false},true))=="transport-frlg-shiny");
    assert(std::string(v::spriteKind({E::LeafGreen,false}))=="transport-frlg");
    assert(std::string(v::spriteKind({E::Emerald,false}))=="transport-emerald");
    assert(v::spriteKind({E::Unknown,false})==nullptr);
    assert(v::spriteKind({E::Bank,false})==nullptr);
    assert(v::spriteKind({E::Bank,false},false,true)==nullptr);

    // VPT043: 480 frames per Pokemon, including a slow, legible two-screen
    // capture. The Ball is open from frame 0, closed when the first journal
    // commit begins, and opened again before GBA art appears.
    using T=v::LinkStage;
    static_assert(v::kLinkFramesPerPokemon==480);
    assert(v::linkStage(0)==T::Departure&&v::linkStage(94)==T::Departure);
    assert(v::linkStage(95)==T::Outbound&&v::linkStage(209)==T::Outbound);
    assert(v::linkStage(210)==T::Transform&&v::linkStage(359)==T::Transform);
    assert(v::linkStage(360)==T::Inbound&&v::linkStage(429)==T::Inbound);
    assert(v::linkStage(430)==T::Arrival&&v::linkStage(479)==T::Arrival);
    assert(v::ballOpening(0)==v::kBallMaxOpening);
    assert(v::ballOpening(209)==v::kBallMaxOpening);
    assert(v::ballOpening(249)>0&&v::ballOpening(250)==0);
    assert(v::ballOpening(v::kCommitFrame)==0);
    assert(v::ballOpening(299)==0&&v::ballOpening(320)>0);
    assert(v::ballOpening(v::kRevealAt)==v::kBallMaxOpening);
    assert(!v::destinationArt(v::kRevealAt-1)&&v::destinationArt(v::kRevealAt));
    assert(v::kBallClosedAt<v::kCommitFrame&&v::kCommitFrame<v::kBallReopenAt);
    assert(v::cableX(95)==92&&v::cableX(209)==128);
    assert(v::cableX(360)==128&&v::cableX(429)==164);
    assert(v::previewX(95)==52&&v::previewX(209)==128);
    assert(v::previewX(360)==128&&v::previewX(429)==204);
    for(uint32_t i=0;i<v::kLinkFramesPerPokemon;++i) {
        assert(v::cableX(i)>=92&&v::cableX(i)<=164);
        assert(v::previewX(i)>=52&&v::previewX(i)<=204);
        assert(v::ballOpening(i)>=0&&v::ballOpening(i)<=v::kBallMaxOpening);
        if(v::linkStage(i)==T::Outbound) assert(!v::destinationArt(i));
        if(v::linkStage(i)==T::Inbound) assert(v::destinationArt(i));
        if(i>v::kDepartureEnd&&v::linkStage(i)==T::Outbound)
            assert(v::cableX(i)>=v::cableX(i-1));
        if(i>v::kInboundAt&&v::linkStage(i)==T::Inbound)
            assert(v::cableX(i)>=v::cableX(i-1));
    }
    // VPT046: do not accelerate SOLO transfers; the FIRST batch Pokemon
    // shortens to ~4.33 s, the next ones get readable 1.3–1.5 s journeys.
    // A 12–18 frame visible arrival hold makes the counter legible.
    static_assert(v::kFirstCinematicFrames==442);
    static_assert(v::kBatchFirstFrames==260);
    static_assert(v::animationFrames(0)==0);
    static_assert(v::animationFrames(1)==442);
    static_assert(v::animationFrames(2)==365);
    static_assert(v::animationFrames(5)==599);
    static_assert(v::animationFrames(6)==716);
    static_assert(v::animationFrames(19)==1808);
    static_assert(v::animationFrames(20)==2000);
    static_assert(v::animationFrames(30)==2900);
    assert(v::firstTransferFrames(1)==442);
    assert(v::firstTransferFrames(2)==260);
    for(uint32_t count=1;count<=30;++count) {
        const uint32_t duration=v::animationFrames(count);
        uint32_t previousIndex=0,previousArrived=0;
        uint32_t lastFirstPhase=0;
        std::vector<uint32_t> arrivalHolds(count,0);
        std::vector<uint8_t> stages(count,0);
        bool verifiedCheckpointCrossing=false;
        for(uint32_t frame=0;frame<duration;++frame) {
            const auto current=v::adaptiveFrame(count,frame);
            assert(current.pokemonIndex<count&&current.phase<=441);
            assert(current.pokemonIndex>=previousIndex);
            assert(current.arrived>=previousArrived&&current.arrived<=count);
            assert(current.finalPokemon==(current.pokemonIndex==count-1));
            assert(current.accelerated==(current.pokemonIndex>0));
            assert(current.arrived==current.pokemonIndex+
                   (current.phase>=v::kArrivalAt?1u:0u));
            const auto stage=v::linkStage(current.phase);
            const uint8_t mask=stage==v::LinkStage::Departure?1u:
                stage==v::LinkStage::Outbound?2u:
                stage==v::LinkStage::Transform?4u:
                stage==v::LinkStage::Inbound?8u:16u;
            stages[current.pokemonIndex]|=mask;
            if(current.phase>=v::kArrivalAt)
                ++arrivalHolds[current.pokemonIndex];
            const uint32_t first=v::firstTransferFrames(count);
            if(frame<first) {
                assert(current.pokemonIndex==0);
                const uint32_t expected=count==1?frame:
                    static_cast<uint32_t>(
                        static_cast<uint64_t>(frame)*441/(first-1));
                assert(current.phase==expected);
                assert(current.phase>=lastFirstPhase);
                if(lastFirstPhase<v::kCommitFrame &&
                   current.phase>=v::kCommitFrame) {
                    assert(v::ballOpening(current.phase)==0);
                    assert(frame<first);
                    verifiedCheckpointCrossing=true;
                }
                lastFirstPhase=current.phase;
            }
            previousIndex=current.pokemonIndex;
            previousArrived=current.arrived;
        }
        assert(verifiedCheckpointCrossing);
        assert(previousArrived==count);
        for(uint32_t idx=0;idx<count;++idx) {
            assert(stages[idx]==31u); // all five stages remain visible
            if(idx>0) assert(arrivalHolds[idx]>=12);
        }
        assert(v::adaptiveFrame(count,duration).arrived==count);
    }
    assert(std::string(v::spriteKind({E::Blue,false}))==std::string(v::spriteKind({E::Red,false})));
    assert(std::string(v::spriteKind({E::Ruby,false}))!=std::string(v::spriteKind({E::Emerald,false})));
    assert(v::options(G::RedBlue,true).size()==3&&v::options(G::RedBlue,false).size()==2);
    assert(v::filenameHint("/Gold/Pokemon - Silver Version (USA).sav",v::options(G::GoldSilver,false))==E::Silver);
    assert(v::filenameHint("Pokémon - Fire Red (USA).sav",v::options(G::FireRedLeafGreen,false))==E::FireRed);
    assert(v::filenameHint("Pokemon - LeafGreen.sav",v::options(G::FireRedLeafGreen,false))==E::LeafGreen);
    assert(v::filenameHint("silver-gold.sav",v::options(G::GoldSilver,false))==E::Unknown);
    assert(v::filenameHint("redacted.sav",v::options(G::RedBlue,false))==E::Unknown);
    assert(v::filenameHint("Pokemon Green.sav",v::options(G::RedBlue,false))==E::Unknown);
    char tmp[]="/tmp/vpt030-XXXXXX";assert(mkdtemp(tmp));
    struct Cleanup{const char* p;~Cleanup(){std::filesystem::remove_all(p);}} cleanup{tmp};
    const std::string root=tmp;
    auto makeGba=[](const std::string& code){
        std::vector<uint8_t> h(0xc0);
        std::copy(code.begin(),code.end(),h.begin()+0xac);h[0xb2]=0x96;
        uint8_t s=0;for(int i=0xa0;i<=0xbc;++i)s=static_cast<uint8_t>(s-h[i]);
        h[0xbd]=static_cast<uint8_t>(s-0x19);return h;
    };
    auto makeGb=[](const std::string& title,bool jp){
        std::vector<uint8_t> h(0x150);
        std::copy(title.begin(),title.end(),h.begin()+0x134);h[0x14a]=jp?0:1;
        uint8_t s=0;for(int i=0x134;i<=0x14c;++i)s=static_cast<uint8_t>(s-h[i]-1);
        h[0x14d]=s;return h;
    };
    auto put=[&](const std::string& path,const std::vector<uint8_t>& data){assert(io::safeWriteFile(path,data)==io::WriteResult::Ok);};
    put(root+"/ruby.gba",makeGba("AXPE"));
    io::resetReadStats();
    auto r=v::resolve(root+"/ruby.sav",G::RubySapphire,false);
    assert(r.suggested==E::Sapphire&&r.evidence==v::Evidence::RomHeader);
    assert(io::readStats().bytes==0xc0);
    r=v::resolve(root+"/ruby.sav",G::FireRedLeafGreen,false);
    assert(r.suggested==E::Unknown&&r.evidence==v::Evidence::Conflict);
    auto bad=makeGba("AXPE");bad[0xbd]^=1;put(root+"/ruby.gba",bad);
    r=v::resolve(root+"/ruby.sav",G::RubySapphire,false);
    assert(r.suggested==E::Ruby&&r.evidence==v::Evidence::Filename);
    assert(io::makeDirectories(root+"/saves"));
    put(root+"/gold.gbc",makeGb("POKEMON_SLV",false));
    r=v::resolve(root+"/saves/gold.sav",G::GoldSilver,false);
    assert(r.suggested==E::Silver&&r.evidence==v::Evidence::RomHeader);
    put(root+"/gold.gb",makeGb("POKEMON_GLD",false));
    r=v::resolve(root+"/saves/gold.sav",G::GoldSilver,false);
    assert(r.suggested==E::Unknown&&r.evidence==v::Evidence::Conflict);
    r=v::resolve(root+"/unlabeled.sav",G::GoldSilver,false);
    assert(r.suggested==E::Unknown&&r.choices.size()==2);
    r=v::resolve(root+"/Pokemon Green.sav",G::RedBlue,true);
    assert(r.suggested==E::Green&&r.evidence==v::Evidence::Filename);
    r=v::resolve(root+"/unlabeled.sav",G::Emerald,false);
    assert(r.suggested==E::Emerald&&r.evidence==v::Evidence::SaveFamily);
    std::puts("PASS: all edition/model mappings, JP choices, filename boundaries, bounded ROM header reads, conflicts, sibling saves and unknown editions");
}

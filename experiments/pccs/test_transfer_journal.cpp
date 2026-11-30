// SPDX-License-Identifier: GPL-3.0-or-later
#include "transfer_journal.h"
#include "core/pokemon/create4.h"
#include "core/pokemon/entity.h"
#include "core/pokemon/pk3.h"
#include "core/saves/save_commit.h"
#include "core/io/file_io.h"
#include "tests/fake_gb_saves.h"
#include "tests/fake_saves.h"
#include <filesystem>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

namespace pk=pktool::pokemon;
namespace sv=pktool::saves;
namespace br=pk::pccs_bridge;
namespace io=pktool::io;
namespace fs=std::filesystem;
void pktool::test::reportFailure(const char* f,int l,const char* e) {
    std::fprintf(stderr,"%s:%d: %s\n",f,l,e); std::exit(1);
}
#define REQUIRE(x) do {if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
bool writeFixture(const std::string& path,const std::vector<uint8_t>& bytes) {
    return io::safeWriteFile(path,bytes)==io::WriteResult::Ok;
}
bool exact(const std::string& p,const std::vector<uint8_t>& b) {
    std::vector<uint8_t> a;return io::readFile(p,a)&&a==b;
}
int main() {
    auto s=sv::loadSaveFile(fakegb::blankGen2(fakegb::kGen2Crystal));
    auto d=sv::loadSaveFile(fake::blankGen3(sv::Game::RubySapphire));
    REQUIRE(s&&d);
    pk::create4::Trainer tr;tr.name="ASH";tr.tid=12345;tr.version=41;tr.language=2;
    std::array<uint8_t,pk::entity::kMaxPartySize> e{};
    pk::create4::encode(pk::create4::newPokemon(tr,155,5,255),e.data());e[1]=0;
    REQUIRE(s->writeBoxSlot(0,0,e.data()));
    s->refreshChecksums();d->refreshChecksums();
    const auto sb=s->data(),db=d->data();
    char root[]="/tmp/vpt005-XXXXXX";REQUIRE(mkdtemp(root)!=nullptr);
    struct Cleanup { const char* p; ~Cleanup(){std::error_code ec;fs::remove_all(p,ec);} } cleanup{root};
#ifdef VPT_FAT_TEST
    // Host simulation of libfat path policy, not a FAT filesystem emulator.
    auto cwd=fs::current_path();
    struct RestoreCwd { fs::path p; ~RestoreCwd(){fs::current_path(p);} } restore{cwd};
    fs::current_path(root);
    REQUIRE(fs::create_directory("sd:"));
    const std::string prefix="sd:";
#else
    const std::string prefix=root;
#endif
    int n=0;
    for(auto stop:{br::StopPoint::None,br::StopPoint::DestinationMoved,
                   br::StopPoint::DestinationWritten,br::StopPoint::SourceMoved}) {
        std::string folder=prefix+"/"+std::to_string(n++);
        REQUIRE(fs::create_directory(folder));
        auto a=folder+"/Pok\xC3\xA9mon - Crystal Version.sav",b=folder+"/Pok\xC3\xA9mon - Ruby Version.sav",j=folder+"/transfer.vpt";
        REQUIRE(writeFixture(a,sb)&&writeFixture(b,db));
        std::vector<br::TransferPhase> milestones;
        const br::ProgressSink profile{nullptr,nullptr,
            [](void* ctx,br::TransferPhase phase) {
                static_cast<std::vector<br::TransferPhase>*>(ctx)->push_back(phase);
            }};
        // Exercise the same pre-reviewed transaction used by the DS UI.
        std::string error;std::vector<std::string> notes;
        std::fprintf(stderr,"TRACE vpt048 journal n=%d create\n",n);
        auto reviewed=br::ReviewedTransfer::create(a,b,sb,db,{0,0},{0,0},error,notes);
        REQUIRE(reviewed && error.empty());
        std::fprintf(stderr,"TRACE vpt048 journal n=%d persist\n",n);
        auto prep=reviewed->persist(j,profile);
        if(prep.status!=br::JournalStatus::Complete) std::fprintf(stderr,"%s\n",prep.message.c_str());
        REQUIRE(prep.status==br::JournalStatus::Complete);
        REQUIRE(exact(a,sb)&&exact(b,db));
        REQUIRE(br::prepareJournal(j,a,b,{0,0},{0,0}).status==br::JournalStatus::Conflict);
        std::fprintf(stderr,"TRACE vpt048 journal n=%d resume\n",n);
        auto first=br::resumeJournal(j,a,b,stop,profile);
        if(stop==br::StopPoint::None) REQUIRE(first.status==br::JournalStatus::Complete);
        else {
            REQUIRE(first.status==br::JournalStatus::Interrupted);
            if(stop!=br::StopPoint::SourceMoved) REQUIRE(exact(a,sb));
            if(stop==br::StopPoint::DestinationMoved) REQUIRE(!io::fileExists(b)&&exact(b+".vpt-old",db));
            if(stop==br::StopPoint::SourceMoved) REQUIRE(!io::fileExists(a)&&exact(a+".vpt-old",sb));
        }
        auto finish=br::resumeJournal(j,a,b,br::StopPoint::None,profile);
        if(finish.status!=br::JournalStatus::Complete) std::fprintf(stderr,"%s\n",finish.message.c_str());
        REQUIRE(finish.status==br::JournalStatus::Complete);
        REQUIRE(exact(a+".vpt-old",sb)&&exact(b+".vpt-old",db));
        std::vector<uint8_t> sa,da;REQUIRE(io::readFile(a,sa)&&io::readFile(b,da));
        auto sr=sv::loadSaveFile(sa),dr=sv::loadSaveFile(da);
        REQUIRE(sr&&dr&&sv::validateSave(*sr)&&sv::validateSave(*dr));
        REQUIRE(sr->readBoxSlot(0,0,e.data())==sv::SlotState::Empty);
        REQUIRE(dr->readBoxSlot(0,0,e.data())==sv::SlotState::Valid);
        REQUIRE(pk::pk3::toPokemon(e.data(),80).species==155);
        REQUIRE(br::resumeJournal(j,a,b).status==br::JournalStatus::Complete);
        REQUIRE(exact(a,sa)&&exact(b,da));
        REQUIRE(!milestones.empty() &&
                milestones.front()==br::TransferPhase::PreflightRead &&
                milestones.back()==br::TransferPhase::Finished);
        REQUIRE(std::find(milestones.begin(),milestones.end(),
                br::TransferPhase::JournalVerify)!=milestones.end());
        REQUIRE(std::find(milestones.begin(),milestones.end(),
                br::TransferPhase::DestinationWrite)!=milestones.end());
        REQUIRE(std::find(milestones.begin(),milestones.end(),
                br::TransferPhase::SourceVerify)!=milestones.end());
        // Archive format is unchanged: detailed history is RECONSTRUCTED from
        // the exact before/after images, not from a new or unsafe metadata file.
        std::fprintf(stderr,"TRACE vpt048 journal n=%d archive\n",n);
        REQUIRE(br::archiveActiveJournal(j).status==br::JournalStatus::Complete);
        std::string archive;
        for(const auto& e:fs::directory_iterator(folder)) {
            const auto name=e.path().filename().string();
            if(name.rfind("transfer.vpt.archive-",0)==0) archive=e.path().string();
        }
        REQUIRE(!archive.empty());
        br::TransferHistory history;
        std::fprintf(stderr,"TRACE vpt048 journal n=%d history\n",n);
        REQUIRE(br::readTransferHistory(archive,history));
        REQUIRE(history.pokemon.size()==1 && history.destinationSlots.size()==1);
        REQUIRE(history.pokemon[0].species==155);
        REQUIRE(history.destinationSlots[0].box==0 &&
                history.destinationSlots[0].slot==0);
        REQUIRE(br::inspectActiveJournal(j).state==br::StartupState::Clear);
        std::printf("PASS interruption case %d\n",n);
    }
    std::string folder=prefix+"/conflict";REQUIRE(fs::create_directory(folder));
    auto a=folder+"/crystal.sav",b=folder+"/ruby.sav",j=folder+"/transfer.vpt";
    REQUIRE(writeFixture(a,sb)&&writeFixture(b,db));
    REQUIRE(br::prepareJournal(j,a,b,{0,0},{0,0}).status==br::JournalStatus::Complete);
    REQUIRE(br::resumeJournal(j,b,a).status==br::JournalStatus::Conflict);
    auto changed=db;changed.back()^=1;
    REQUIRE(writeFixture(b,changed));
    REQUIRE(br::resumeJournal(j,a,b).status==br::JournalStatus::Conflict);
    REQUIRE(exact(a,sb)&&exact(b,changed));
    REQUIRE(writeFixture(b,db));
    std::vector<uint8_t> corrupt;REQUIRE(io::readFile(j,corrupt));corrupt.back()^=1;
    REQUIRE(writeFixture(j,corrupt));
    REQUIRE(br::resumeJournal(j,a,b).status==br::JournalStatus::InvalidJournal);
    REQUIRE(exact(a,sb)&&exact(b,db));
#ifdef VPT_FAT_TEST
    REQUIRE(br::prepareJournal("fat:/transfer.vpt",a,b,{0,0},{0,0}).status==br::JournalStatus::Conflict);
    REQUIRE(br::prepareJournal("sd:/../escape.vpt",a,b,{0,0},{0,0}).status==br::JournalStatus::Conflict);
    REQUIRE(br::prepareJournal("sd:/ALIAS~1.VPT",a,b,{0,0},{0,0}).status==br::JournalStatus::Conflict);
    REQUIRE(br::prepareJournal("sd:/conflict/CRYSTAL.SAV",a,b,{0,0},{0,0}).status==br::JournalStatus::Conflict);
    std::string accent=prefix+"/Pok\xC3\xA9mon";
    REQUIRE(fs::create_directory(accent));
    auto ga=accent+"/Pok\xC3\xA9mon - Crystal.sav";
    auto gb=accent+"/Pok\xC3\xA9mon - Ruby.sav";
    auto gj=accent+"/active.vpt";
    REQUIRE(writeFixture(ga,sb)&&writeFixture(gb,db));
    REQUIRE(br::prepareJournal(accent+"/POK\xC3\x89MON - CRYSTAL.SAV",ga,gb,{0,0},{0,0}).status==br::JournalStatus::Conflict);
    REQUIRE(br::prepareJournal(accent+"/bad\xC0\xAF.vpt",ga,gb,{0,0},{0,0}).status==br::JournalStatus::Conflict);
    REQUIRE(br::prepareJournal(gj,ga,gb,{0,0},{0,0}).status==br::JournalStatus::Complete);
    REQUIRE(br::recoverActiveJournal(gj).status==br::JournalStatus::Complete);
    REQUIRE(br::archiveActiveJournal(gj).status==br::JournalStatus::Complete);
    REQUIRE(br::inspectActiveJournal(gj).state==br::StartupState::Clear);
    std::puts("PASS: accented FAT paths, alias and malformed UTF-8 rejection");
#endif
    std::puts("PASS: four completion/recovery cases, path mismatch, edited destination, corrupt journal and idempotence");
    return 0;
}

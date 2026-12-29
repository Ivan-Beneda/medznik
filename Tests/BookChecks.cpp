// Fault, process and order checks. Use only a newly created test folder.
// This executable never derives a filename from the active game profile.
#include "FieldShelf.h"
#include "World/Rehearsal.h"
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <iostream>
#include <process.h>
#include <stdexcept>
#include <thread>

using namespace basin;
using namespace basin::book;
namespace fs=std::filesystem;
namespace
{
void require(bool ok,const char* message)
{
    if (!ok) throw std::runtime_error(message);
}

struct Grid
{
    std::vector<std::uint8_t> bytes;
    Data open(const fs::path& path)
    {
        bytes.resize(fs::file_size(path));
        std::ifstream in(path,std::ios::binary);
        in.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()));
        require(bool(in),"survey grid");
        return {bytes.data(),bytes.size()};
    }
};

struct Site
{
    Grid relief,surface,collar;
    Ground land;
    Scenery scenery;
    explicit Site(const fs::path& dir)
    {
        require(land.load(relief.open(dir/"Height.raw"),surface.open(dir/"Surface.raw"),
                          collar.open(dir/"Shoulder.raw")),"load terrain");
        scenery.populate(land);
    }
};
PageBytes pack(const Diary& d)
{
    const auto bytes=d.encode();
    require(bytes.size()==PageBytes::Length,"format changed");
    PageBytes result;
    result.size=int(bytes.size());
    std::copy(bytes.begin(),bytes.end(),result.bytes.begin());
    return result;
}
PageBytes preview(std::uint64_t generation)
{
    Diary d;
    d.generation=generation;
    d.preferences.volume=int(10+(generation*5)%80);
    d.record.active=true;
    return pack(d);
}
Pair readBack(const Lease& access)
{
    Pair disk{};
    require(inspect(access.names(),disk)==Issue::Clear,"read fixture");
    return disk;
}
void setup(Lease& access,const fs::path& root,int pages=2)
{
    require(fs::create_directory(root),"new profile required");
    require(access.acquire(root.native())==Issue::Clear,"acquire profile");
    for (std::uint64_t i=1;i<=std::uint64_t(pages);++i)
    {
        const auto result=commit({access.names(),readBack(access),preview(i),i});
        require(result.issue==Issue::Clear,"initial writes");
    }
}
Diary reopen(const Lease& access,Site& site)
{
    Diary d;
    Expedition game(site.land,site.scenery);
    require(restore(readBack(access),site.land,game.paths(),d)==Issue::Clear,"restore fixture");
    return d;
}

struct Gate
{
    static inline int trip=-1;
    static inline int flushes=0;
    static inline std::vector<std::uint64_t> order;
    static inline bool finishNext=false;
    static inline int concurrent=0;
    Ticket pending;
    static Answer run(const Ticket& job)
    {
        const auto result=commit(job,[](Phase part)
        {
            if (part==Phase::Flush) ++flushes;
            return int(part)!=trip;
        });
        if (result.issue==Issue::Clear) order.push_back(job.next);
        return result;
    }
    void start(Ticket job)
    {
        require(concurrent++==0,"parallel writer");
        pending=std::move(job);
    }
    static bool ready(){ return finishNext; }
    Answer finish()
    {
        require(--concurrent==0,"missing writer");
        finishNext=false;
        return run(pending);
    }
};

void restoreRules(Site& site)
{
    Expedition game(site.land,site.scenery);
    const auto& paths=game.paths();
    Diary restored;
    auto check=[&](const Pair& p,Issue result,std::uint64_t generation=0)
    {
        restored={};
        require(restore(p,site.land,paths,restored)==result,"bad page classification");
        require(restored.generation==generation,"unexpected generation");
    };
    check({},Issue::Clear);
    check({preview(2),preview(1)},Issue::Clear,2);
    check({PageBytes{},preview(1)},Issue::Clear,1);
    check({preview(2),{}},Issue::Clear,2);
    check({preview(1),preview(2)},Issue::Changed);
    check({preview(8),preview(1)},Issue::Changed);
    PageBytes p;
    p.size=0;
    check({preview(2),p},Issue::Clear,2);
    check({p,p},Issue::Unknown);
    p.size=PageBytes::Length;
    check({preview(2),p},Issue::Clear,2);
    p.bytes[50]=17;
    check({preview(2),p},Issue::Unknown);
    p=preview(3);
    p.bytes[8]=2;
    check({preview(2),p},Issue::Unknown);
    p=preview(3);
    p.bytes[55]^=27;
    check({preview(2),p},Issue::Clear,2);
    check({PageBytes{},p},Issue::Unknown);
    for (int n=1;n<PageBytes::Length;++n)
    {
        p=preview(3);
        p.size=n;
        std::fill(p.bytes.begin()+n,p.bytes.end(),std::uint8_t(0));
        check({preview(2),p},Issue::Clear,2);
    }
    std::cout << "Restoration passed including 161 partial lengths, opposite parity, gap, unknown version\n";
}

void failures(Site& site,const fs::path& root)
{
    for (int i=0;i<5;++i)
    {
        Lease access;
        setup(access,root/("failure-"+std::to_string(i)));
        const auto prior=readBack(access);
        Journal<Gate> queue;
        Expedition game(site.land,site.scenery);
        require(queue.open(access.names(),prior,site.land,game.paths())==Issue::Clear,"open gate");
        game.options=queue.confirmed().preferences;
        game.field=queue.confirmed().record;
        game.title();
        Gate::order.clear();
        Gate::flushes=0;
        Gate::trip=i;
        game.press(Act::Language);
        require(queue.submit(game,site.land),"queue entry");
        require(queue.pending()==1 && queue.confirmed().generation==2 && !queue.revision(),"premature success");
        // New input arrived while the first write was in progress. Never
        // discard the failed snapshot or report the new one as durable.
        game.options.volume=65;
        game.press(Act::Language);
        require(!queue.submit(game,site.land) && queue.issue()==Issue::Storage,"injected failure not seen");
        require(queue.pending()==1 && queue.confirmed().generation==2 && !queue.revision(),"failed write counted");
        require(readBack(access)[0]==prior[0],"last confirmed page was overwritten");
        require(!queue.submit(game,site.land,true),"failure bypassed");
        require(Gate::order.empty(),"unexpected write");
        Gate::trip=-1;
        const int before=Gate::flushes;
        require(queue.retry() && !queue.pending(),"ordered retry");
        require(Gate::flushes-before==1 && Gate::order==std::vector<std::uint64_t>{3} &&
                queue.revision()!=game.changes(),"retry durability");
        require(queue.submit(game,site.land,false,true) && Gate::flushes-before==2 &&
                Gate::order==std::vector<std::uint64_t>{3,4},"capture changed tick after retry");
        require(reopen(access,site).encode()==queue.confirmed().encode() && queue.revision()==game.changes(),"retry bytes");
    }
    {
        Lease access;
        setup(access,root/"bad-record");
        Journal<Gate> queue;
        Expedition game(site.land,site.scenery);
        const auto prior=readBack(access);
        require(queue.open(access.names(),prior,site.land,game.paths())==Issue::Clear,"invalid game profile");
        game.options.quality=99;
        require(!queue.submit(game,site.land,true) && queue.issue()==Issue::Invalid &&
            !queue.retry() && readBack(access)==prior,"invalid world written");
    }
    {
        Lease access;
        setup(access,root/"body-swap");
        const auto before=readBack(access);
        Journal<Gate> queue;
        Expedition game(site.land,site.scenery);
        require(queue.open(access.names(),before,site.land,game.paths())==Issue::Clear,"open stale profile");
        game.press(Act::Language);
        require(queue.submit(game,site.land),"delayed entry");
        require(commit({access.names(),before,preview(3),3}).issue==Issue::Clear,"competing profile");
        const auto changed=readBack(access);
        require(!queue.pump(true) && queue.issue()==Issue::Changed && !queue.retry(),"stale target accepted");
        require(readBack(access)==changed,"silent replacement");
    }
    {
        Lease access;
        setup(access,root/"other-swap");
        const auto before=readBack(access);
        Journal<Gate> queue;
        Expedition game(site.land,site.scenery);
        require(queue.open(access.names(),before,site.land,game.paths())==Issue::Clear,"open stale survivor");
        game.press(Act::Language);
        require(queue.submit(game,site.land),"waiting update");
        Diary alternate;
        alternate.generation=2;
        alternate.preferences.quality=0;
        require(commit({access.names(),before,pack(alternate),2}).issue==Issue::Invalid,"reused generation");
        Leaf old;
        require(old.edit(access.names()[0],before[0])==Issue::Clear &&
            old.replace(pack(alternate)) && old.Flush(true) && old.close(),"simulate legacy writer");
        const auto changed=readBack(access);
        require(changed!=before && !queue.pump(true) && queue.issue()==Issue::Changed &&
                !queue.retry() && readBack(access)==changed,"stale survivor accepted");
    }
    {
        Lease access;
        setup(access,root/"failed-then-changed");
        const auto before=readBack(access);
        Journal<Gate> queue;
        Expedition game(site.land,site.scenery);
        require(queue.open(access.names(),before,site.land,game.paths())==Issue::Clear,"open failed profile");
        game.press(Act::Language);
        Gate::trip=int(Phase::Verify);
        require(!queue.submit(game,site.land,false,true),"verification failure bypassed");
        Gate::trip=-1;
        const auto intermediate=readBack(access);
        require(commit({access.names(),intermediate,preview(4),4}).issue==Issue::Clear,"second app");
        const auto changed=readBack(access);
        require(!queue.retry() && queue.issue()==Issue::Changed && readBack(access)==changed,"unsafe retry");
    }
    std::cout << "Open, write, full flush, close and verify faults passed with ordered retry\n";
    std::cout << "Invalid, replaced target, replaced survivor and changed-on-retry passed\n";
}

struct Parallel
{
    static inline std::atomic<int> active=0,workerCount=0,saturations=0;
    static inline std::thread::id owner;
    static inline std::promise<void> blocked,go;
    static inline std::vector<std::uint64_t> order;
    std::future<Answer> running;
    static Answer run(const Ticket& job)
    {
        require(active.fetch_add(1)==0,"overlap");
        if (std::this_thread::get_id()!=owner)
        {
            ++workerCount;
            if (job.next==1)
            {
                blocked.set_value();
                go.get_future().wait();
            }
        }
        else ++saturations;
        const auto result=commit(job);
        order.push_back(job.next);
        require(active.fetch_sub(1)==1,"concurrent writer");
        return result;
    }
    void start(Ticket job)
    {
        running=std::async(std::launch::async,[task=std::move(job)]{return run(task);});
    }
    bool ready() { return running.wait_for(std::chrono::seconds(0))==std::future_status::ready; }
    Answer finish() { return running.get(); }
};

void restartFaults(Site& site,const fs::path& root)
{
    for (int i=0;i<5;++i)
    {
        Lease owner;
        setup(owner,root/("first-"+std::to_string(i)),0);
        Journal<Gate> queue;
        Expedition game(site.land,site.scenery);
        require(queue.open(owner.names(),readBack(owner),site.land,game.paths())==Issue::Clear,"blank first page");
        game.title();
        game.press(Act::Use);
        Gate::trip=i;
        require(!queue.submit(game,site.land,false,true) && queue.issue()==Issue::Storage &&
                !queue.confirmed().generation,"first write failure");
        Gate::trip=-1;
        require(queue.retry() && queue.confirmed().generation==1 && !queue.pending(),"first retry");
        require(reopen(owner,site).encode()==queue.confirmed().encode(),"first verification");
    }
    {
        Lease owner;
        setup(owner,root/"bad-checksum",3);
        auto pages=readBack(owner);
        Leaf damaged;
        auto corrupt=pages[1];
        corrupt.bytes.back()^=0x5a;
        require(damaged.edit(owner.names()[1],pages[1])==Issue::Clear && damaged.replace(corrupt) &&
            damaged.Flush(true) && damaged.close(),"corruption fixture");
        Journal<Gate> queue;
        Expedition game(site.land,site.scenery);
        require(queue.open(owner.names(),readBack(owner),site.land,game.paths())==Issue::Clear &&
            queue.confirmed().generation==2,"corrupted newest fallback");
        game.options=queue.confirmed().preferences;
        game.field=queue.confirmed().record;
        game.title();
        game.press(Act::Language);
        require(queue.submit(game,site.land,false,true) && queue.confirmed().generation==3,"safe repair");
        const auto repaired=readBack(owner);
        require(repaired[0]==pages[0] && repaired[1]!=corrupt &&
            reopen(owner,site).encode()==queue.confirmed().encode(),"repair bytes");
    }
    {
        Lease owner;
        setup(owner,root/"newer-format");
        auto pages=readBack(owner);
        auto next=pages[1];
        next.bytes[8]=2;
        Leaf future;
        require(future.edit(owner.names()[1],pages[1])==Issue::Clear && future.replace(next) &&
            future.Flush(true) && future.close(),"newer fixture");
        Journal<Gate> queue;
        Expedition game(site.land,site.scenery);
        const auto before=readBack(owner);
        require(queue.open(owner.names(),before,site.land,game.paths())==Issue::Unknown &&
            !queue.submit(game,site.land,true) && !queue.retry() && readBack(owner)==before,
            "unknown future format was modified");
    }
    std::cout << "First-write retries at all five stages, repair after checksum failure, newer-format refusal passed\n";
}

void pressure(Site& site,const fs::path& root)
{
    Lease access;
    setup(access,root/"pressure",0);
    Expedition game(site.land,site.scenery);
    game.title();
    Parallel::owner=std::this_thread::get_id();
    auto entered=Parallel::blocked.get_future();
    Pair expected{};
    {
        Journal<Parallel> queue;
        require(queue.open(access.names(),readBack(access),site.land,game.paths())==Issue::Clear,"open pressure");
        for (std::uint64_t i=1;i<=53;++i)
        {
            game.options.volume=int((7*i%20)*5);
            game.press(Act::Language);
            expected[i&1]=pack({game.options,game.field,i});
            require(queue.submit(game,site.land),"pressure input");
            if (i==1) entered.wait();
            if (i==1)
            {
                const auto jobs=queue.pending();
                const auto current=queue.confirmed().generation;
                Parallel::go.set_value();
                require(jobs==1 && !current,"early acknowledgement");
            }
            require(queue.pending()<=1 && queue.confirmed().generation>=i-1,"capacity");
            require(queue.submit(game,site.land),"duplicate poll");
        }
        // Simulate destruction with outstanding writes and subsequently
        // mutated live state. The last accepted snapshot remains immutable.
        game.options.volume=0;
        game.press(Act::Language);
    }
    require(readBack(access)==expected && !Parallel::active && Parallel::workerCount>0,"drain at destruction");
    require(Parallel::order.size()==53,"wrong count");
    for (std::size_t i=0;i<Parallel::order.size();++i)
        require(Parallel::order[i]==i+1,"ordering drift");
    std::cout << "53 writes in generation order, max 1 queued, "<<Parallel::workerCount<<" off thread, "
              <<Parallel::saturations<<" on barriers or backpressure\n";
}

void shutdown(Site& site,const fs::path& root)
{
    Lease access;
    setup(access,root/"new-game",0);
    Journal<Gate> queue;
    Expedition game(site.land,site.scenery);
    game.title();
    require(queue.open(access.names(),readBack(access),site.land,game.paths())==Issue::Clear,"open repeat profile");
    auto press=[&](Act a)
    {
        const auto fence=boundary(game.page,game.pick,a);
        if (fence) require(queue.submit(game,site.land,false,true),"pre-action drain");
        game.press(a);
        require(queue.submit(game,site.land,false,fence),"post-action drain");
        if (fence) require(queue.pending()==0 && queue.revision()==game.changes() &&
            reopen(access,site).encode()==queue.confirmed().encode(),"boundary durability");
    };
    press(Act::Use);
    for (int i=0;i<4;++i)
    {
        require(game.page==Page::Brief && game.field.active && !game.field.winter,"new briefing");
        press(Act::Use);
        game.advance(.04,{});
        press(Act::Back);
        require(game.page==Page::Pause && queue.pending()==1,"pending pause");
        game.hover(6);
        press(Act::Primary);
        require(game.page==Page::Title && !queue.pending(),"saved menu");
        game.hover(1);
        press(Act::Use);
        require(game.page==Page::Reset && game.pick==1,"confirmation defaults to cancel");
        game.hover(0);
        press(Act::Use);
        require(game.field.seconds==0 && !queue.pending(),"old state mixed with new");
    }
    press(Act::Use);
    press(Act::Back);
    game.hover(6);
    press(Act::Use);
    game.hover(6);
    press(Act::Use);
    require(game.quit && !queue.pending(),"title exit");
    require(queue.submit(game,site.land,true),"forced exit snapshot");
    require(queue.confirmed().encode()==reopen(access,site).encode(),"quit bytes");
    std::cout << "Four confirmed resets, pause, return, exit and reread passed\n";
}

Diary route(Site& site,const fs::path& folder,Trial trial)
{
    Lease access;
    if (!fs::exists(folder)) setup(access,folder,0);
    else require(access.acquire(folder.native())==Issue::Clear,"reopen trial");
    Journal<Gate> queue;
    Expedition game(site.land,site.scenery);
    Pair expected=readBack(access);
    require(queue.open(access.names(),expected,site.land,game.paths())==Issue::Clear,"route start");
    auto legacy=queue.confirmed();
    game.options=legacy.preferences;
    game.field=legacy.record;
    game.title();
    Rehearsal input(game,site.land,trial);
    std::uint32_t revision=0;
    std::uint64_t changes=0,steps=0;
    bool complete=false,rolling=false;
    auto reference=[&](bool force)
    {
        if (!force && revision==game.changes()) return;
        revision=game.changes();
        legacy={game.options,game.field,legacy.generation+1};
        ++changes;
        expected[legacy.generation&1]=pack(legacy);
    };
    for (int n=0;n<200000;++n)
    {
        const auto cmd=input.command();
        if (cmd.type==Instruction::Finish) { complete=true; break; }
        if (cmd.type==Instruction::Error) throw std::runtime_error(cmd.label);
        if (cmd.type==Instruction::Splice) { rolling=cmd.label!=nullptr; continue; }
        if (cmd.type==Instruction::Picture) continue;
        ++steps;
        Control axes;
        if (cmd.type==Instruction::Press)
        {
            const bool fence=boundary(game.page,game.pick,cmd.key);
            if (fence) require(queue.submit(game,site.land,false,true),"before major decision");
            game.press(cmd.key);
            if (fence) require(queue.submit(game,site.land,false,true) && !queue.pending(),"after major decision");
        }
        if (cmd.type==Instruction::Mouse) game.look(cmd.x,cmd.y);
        if (cmd.type==Instruction::Forward)
        {
            axes.forward=1.;
            axes.fast=cmd.sprint;
        }
        game.advance(double(float(rolling?1./30.:cmd.dt)),axes);
        game.sounds.clear();
        reference(false);
        Gate::finishNext=(n%4)==0;
        require(queue.submit(game,site.land),"route step");
    }
    require(complete && !rolling,"incomplete route");
    reference(true);
    require(queue.submit(game,site.land,true) && !queue.pending(),"final barrier");
    require(readBack(access)==expected && reopen(access,site).encode()==legacy.encode(),"v1 page mismatch");
    std::cout << "Trial "<<int(trial)<<", "<<steps<<" steps, "<<changes<<" saves, exact reference bytes\n";
    return legacy;
}

void adventures(Site& site,const fs::path& root)
{
    const std::array<Trial,4> trips{Trial::Basic,Trial::Rescue,Trial::Alternative,Trial::Full};
    for (std::size_t i=0;i<trips.size();++i)
    {
        const auto folder=root/("trip-"+std::to_string(i));
        const auto result=route(site,folder,trips[i]);
        require(result.record.verdict==Ending(i+1),"incorrect outcome");
        require(route(site,folder,Trial::Afterword).record.verdict==result.record.verdict,"ruling changed");
        if (i==3) require(route(site,folder,Trial::Winter).record.winter,"winter state");
    }
    route(site,root/"half",Trial::SaveAtA);
    require(route(site,root/"half",Trial::ContinueA).record.verdict==Ending::Freeze,"reload ending");
    route(site,root/"options",Trial::Menus);
    route(site,root/"rushes",Trial::Rushes);
}

#include "Interrupted.h"

int child(const std::wstring& directory,int stop)
{
    if (stop==-2 || stop==-3)
    {
        // Emulate an older process which did not recognise the lease.
        // Perform the same exclusive access check without truncating data.
        for (const auto* label:{L"North.sav",L"South.sav"})
        {
            Handle access;
            access.use(::CreateFileW((fs::path(directory)/label).c_str(),GENERIC_WRITE,0,
                       nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr));
            if (access.valid() || ::GetLastError()!=ERROR_SHARING_VIOLATION) return 18;
        }
        return 19;
    }
    if (stop==-4 || stop==-5)
    {
        // Synthetic legacy profile starts from the same revision. Simulate
        // a competing *valid* page immediately before target open or after
        // full flush and close, before readback. The survivor is untouched.
        Leaf target;
        const auto name=(fs::path(directory)/"South.sav").native();
        const auto previous=preview(stop==-4?1:3);
        if (target.edit(name,previous)!=Issue::Clear) return 20;
        Diary parallel;
        parallel.record.active=true;
        parallel.preferences.guide=0;
        parallel.generation=3;
        return target.replace(pack(parallel)) && target.Flush(true) && target.close()?21:22;
    }
    Lease access;
    const auto status=access.acquire(directory);
    if (stop==-1) return status==Issue::InUse ? 12 : 13;
    if (status!=Issue::Clear) return 14;
    const auto prior=readBack(access);
    if (prior!=Pair{preview(2),preview(1)}) return 15;
    if (stop==5)
    {
        require(commit({access.names(),prior,preview(3),3}).issue==Issue::Clear,"child commit");
        _exit(17);
    }
    const auto response=commit({access.names(),prior,preview(3),3},[stop](Phase p)
    {
        if (int(p)==stop) _exit(17);
        return true;
    });
    return response.issue==Issue::Clear ? 99 : 16;
}

void processChecks(Site& site,const fs::path& exe,const fs::path& root)
{
    const auto quote=[](const fs::path& p) { return L"\""+p.native()+L"\""; };
    auto spawn=[&](const fs::path& folder,int stop)
    {
        const auto command=quote(exe),name=quote(folder),phase=std::to_wstring(stop);
        const wchar_t* args[]={command.c_str(),L"--child",name.c_str(),phase.c_str(),nullptr};
        return _wspawnv(_P_WAIT,exe.c_str(),args);
    };
    {
        Lease primary;
        const auto folder=root/"second game";
        setup(primary,folder);
        const auto before=readBack(primary);
        require(spawn(folder,-1)==12,"second process entered live profile");
        require(readBack(primary)==before,"second process touched files");
    }
    for (int event=0;event<5;++event)
    {
        Lease owner;
        const auto folder=root/("race "+std::to_string(event));
        setup(owner,folder);
        int checks=0;
        const auto attempt=commit({owner.names(),readBack(owner),preview(3),3},[&](Phase p)
        {
            if (int(p)!=event) return true;
            ++checks;
            require(spawn(folder,-1)==12,"second journal lease succeeded");
            if (p==Phase::Write || p==Phase::Flush)
                require(spawn(folder,-2)==19,"legacy handles opened during active write");
            else require(spawn(folder,p==Phase::Open?-4:-5)==21,"legacy transaction");
            return true;
        });
        const bool protectedHandle=event==int(Phase::Write) || event==int(Phase::Flush);
        require(checks==1 && attempt.issue==(protectedHandle?Issue::Clear:Issue::Changed),
                "race result");
        const auto after=readBack(owner);
        require(after[0]==preview(2),"race damaged survivor");
        const auto restored=reopen(owner,site);
        require(restored.generation==3 && (protectedHandle?pack(restored)==preview(3):
                restored.preferences.guide==0),"race lost winning record");
    }
    std::cout << "Five concurrent process phases passed, both pages locked during write and flush\n";
    for (int stop=0;stop<6;++stop)
    {
        const auto folder=root/("self exit "+std::to_string(stop));
        {
            Lease primary;
            setup(primary,folder);
        }
        require(spawn(folder,stop)==17,"abrupt child did not reach phase");
        Lease recovered;
        require(recovered.acquire(folder.native())==Issue::Clear,"lease leak after child exit");
        const auto pages=readBack(recovered);
        require(pages[0]==preview(2),"hard exit damaged survivor");
        const auto d=reopen(recovered,site);
        require(d.generation==2 || d.generation==3,"invalid reader after process exit");
        if (stop<2) require(d.generation==2,"premature update");
        if (stop>=3) require(d.generation==3,"completed flush absent");
        require(pack(d)==preview(d.generation),"wrong bytes on recovery");
        std::cout << "Child exit phase "<<stop<<", reopened generation "<<d.generation<<"\n";
    }
    std::cout << "Separate process denied, no lock file, release after six self-exits passed\n";
}
}

int wmain(int argc,wchar_t** argv)
{
    try
    {
        const auto testArea=fs::canonical(argv[0]).parent_path()/"Profiles";
        if (argc==5 && std::wstring(argv[1])==L"--blocked")
        {
            const auto directory=fs::canonical(argv[2]);
            const auto phase=std::stoi(argv[4]);
            require(phase>=0 && phase<5 && directory.parent_path()==testArea &&
                    directory.filename()==("blocked-"+std::to_string(phase)),"unknown test profile");
            Site site(fs::absolute(argv[3]));
            delayedExample(site,directory,phase,0);
            return 35;
        }
        if (argc==4 && std::wstring(argv[1])==L"--child")
        {
            const auto directory=fs::canonical(argv[2]);
            require(directory.parent_path()==testArea,"child outside test profiles");
            return child(directory.native(),std::stoi(argv[3]));
        }
        require(argc==3,"Expected terrain directory and new scratch location");
        const auto dir=fs::absolute(argv[2]);
        require(dir.lexically_normal()==testArea && !fs::exists(dir) && fs::create_directory(dir),
                "use a new Profiles folder next to the newly built test");
        Site site(fs::absolute(argv[1]));
        restoreRules(site);
        failures(site,dir);
        processChecks(site,fs::canonical(argv[0]),dir);
        restartFaults(site,dir);
        delayedRecovery(site,fs::canonical(argv[0]),fs::canonical(argv[1]),dir);
        prefixTests(site,dir);
        pressure(site,dir);
        shutdown(site,dir);
        adventures(site,dir);
        for (const auto& entry:fs::recursive_directory_iterator(dir))
            if (!entry.is_directory()) require(entry.path().extension()==".sav" &&
                entry.file_size()==PageBytes::Length,"extra data or wrong page size");
        std::cout << "All journal checks passed\n";
        return 0;
    }
    catch (const std::exception& e){ std::cerr << e.what() << '\n'; return 1; }
}

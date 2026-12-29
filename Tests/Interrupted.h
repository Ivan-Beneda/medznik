// Additional deterministic tests for BookChecks.cpp. Only use fresh fixtures
// made by this test program. A child exits itself while its own writer waits.
// Synthetic delays represent a blocked operation, not a physical disk speed.
struct Delayed
{
    static inline int stop=-1;
    static inline std::promise<void> blocked,go;
    static inline std::atomic<int> workers=0;
    std::future<Answer> running;
    static Answer run(const Ticket& job) { return commit(job); }
    void start(Ticket job)
    {
        running=std::async(std::launch::async,[task=std::move(job)]
        {
            require(workers.fetch_add(1)==0,"overlap in slow writer");
            const auto response=commit(task,[&](Phase part)
            {
                if (int(part)==stop && task.next==3)
                {
                    blocked.set_value();
                    require(go.get_future().wait_for(std::chrono::seconds(15))==std::future_status::ready,
                            "release delayed writer");
                }
                return true;
            });
            require(workers.fetch_sub(1)==1,"multiple active writes");
            return response;
        });
    }
    bool ready() { return running.wait_for(std::chrono::seconds(0))==std::future_status::ready; }
    Answer finish() { return running.get(); }
};

void updateExample(Expedition& game,int step)
{
    game.options.volume=5*(step+3);
    game.press(Act::Language);
}

void delayedExample(Site& site,const fs::path& directory,int stage,int mode)
{
    Lease access;
    require(access.acquire(directory.native())==Issue::Clear,"open delayed fixture");
    const auto prior=readBack(access);
    require(prior==Pair{preview(2),preview(1)},"unexpected prior pages");
    Expedition game(site.land,site.scenery);
    Journal<Delayed> queue;
    require(queue.open(access.names(),prior,site.land,game.paths())==Issue::Clear,"open delayed writer");
    game.field=queue.confirmed().record;
    game.options=queue.confirmed().preferences;
    game.title();
    require(Delayed::workers==0,"leftover slow writer");
    Delayed::blocked=std::promise<void>{};
    Delayed::go=std::promise<void>{};
    Delayed::stop=stage;
    auto blocked=Delayed::blocked.get_future();
    updateExample(game,1);
    require(queue.submit(game,site.land),"queue delayed change");
    require(blocked.wait_for(std::chrono::seconds(10))==std::future_status::ready,
            "worker did not reach blocked phase");
    for (int n=0;n<100;++n)
    {
        require(queue.submit(game,site.land) && queue.pending()==1 && queue.confirmed().generation==2 &&
                !queue.revision() && Delayed::workers==1,"reported durable before completion");
    }
    if (!mode)
    {
        // Owner exits itself while a real worker owns the active operation.
        // No destructor runs. This does not disconnect hardware or cut power.
        std::this_thread::sleep_for(std::chrono::milliseconds(420));
        if (Delayed::workers!=1 || queue.pending()!=1) _exit(33);
        _exit(34);
    }
    auto release=std::async(std::launch::async,[]
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(750));
        Delayed::go.set_value();
    });
    const auto before=std::chrono::steady_clock::now();
    if (mode==2)
    {
        for (int step=2;step<=8;++step)
        {
            updateExample(game,step);
            require(queue.submit(game,site.land) && queue.confirmed().generation>=std::uint64_t(step+1)
                    && queue.pending()<=1,"prior change bypassed");
        }
    }
    require(queue.submit(game,site.land,false,true),"slow close failed");
    const auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now()-before).count();
    release.get();
    const std::uint64_t generation=mode==1?3:10;
    require(elapsed>=600 && !queue.pending() && Delayed::workers==0 &&
            queue.confirmed().generation==generation && queue.revision()==game.changes(),"early barrier");
    require(queue.confirmed().encode()==reopen(access,site).encode() &&
            queue.confirmed().encode()==Diary{game.options,game.field,generation}.encode(),"last delayed page");
    std::cout << (mode==1?"Orderly barrier":"Rapid changes") << " held " << elapsed
              << " ms, reopened generation " << generation << "\n";
}

void delayedRecovery(Site& site,const fs::path& exe,const fs::path& maps,const fs::path& root)
{
    const auto quote=[](const fs::path& p) { return L"\""+p.native()+L"\""; };
    Expedition game(site.land,site.scenery);
    game.title();
    Diary original;
    const auto saved=preview(2);
    require(original.read({saved.bytes.data(),saved.bytes.size()},site.land,game.paths()),"prior page");
    game.field=original.record;
    game.options=original.preferences;
    updateExample(game,1);
    const auto payload=pack({game.options,game.field,3});
    for (int stage=0;stage<5;++stage)
    {
        const auto directory=root/("blocked-"+std::to_string(stage));
        {
            Lease fresh;
            setup(fresh,directory);
        }
        const auto command=quote(exe),name=quote(directory),terrain=quote(maps),step=std::to_wstring(stage);
        const wchar_t* args[]={command.c_str(),L"--blocked",name.c_str(),terrain.c_str(),step.c_str(),nullptr};
        require(_wspawnv(_P_WAIT,exe.c_str(),args)==34,"child did not exit while journal was blocked");
        Lease recovered;
        require(recovered.acquire(directory.native())==Issue::Clear,"locked after owner exit");
        const auto disk=readBack(recovered);
        require(disk[0]==saved,"last verified page changed on forced exit");
        const auto user=reopen(recovered,site);
        require(user.generation==2 || user.generation==3,"recovered an unsubmitted edition");
        if (stage<2) require(user.generation==2 && disk[1]==preview(1),"unexpected early write");
        if (stage>=3) require(user.generation==3,"missing fully flushed page");
        require(pack(user)==(user.generation==2?saved:payload),"mixed snapshot after owner exit");
        std::cout << "Delayed worker, owner exit " << stage << ", queued 1, recovered generation "
                  << user.generation << ", prior generation 2 unchanged\n";
    }
    const auto normal=root/"delayed-close";
    {
        Lease fresh;
        setup(fresh,normal);
    }
    delayedExample(site,normal,int(Phase::Flush),1);
    const auto burst=root/"delayed-burst";
    {
        Lease fresh;
        setup(fresh,burst);
    }
    delayedExample(site,burst,int(Phase::Flush),2);
}

void prefixTests(Site& site,const fs::path& root)
{
    Expedition game(site.land,site.scenery);
    const auto latest=preview(2),older=preview(1),next=preview(3);
    int prefixes=0,combined=0,initial=0;
    for (int n=0;n<PageBytes::Length;++n)
    {
        PageBytes clipped,hybrid=older;
        clipped.size=n;
        std::copy_n(next.bytes.begin(),n,clipped.bytes.begin());
        std::copy_n(next.bytes.begin(),n,hybrid.bytes.begin());
        auto read=[&](const PageBytes& broken)
        {
            Diary loaded;
            require(restore({latest,broken},site.land,game.paths(),loaded)==Issue::Clear,"prefix recovery");
            require(pack(loaded)==latest || pack(loaded)==next,"accepted a mixed unsaved record");
        };
        read(clipped);
        ++prefixes;
        read(hybrid);
        ++combined;
        Diary none;
        if (restore({PageBytes{},clipped},site.land,game.paths(),none)==Issue::Unknown) ++initial;
    }
    require(prefixes==162 && combined==162 && initial==162,"partial outcome");
    // Make a selected sample physical, in new test-only folders. Restore it
    // through the production journal and prove the other page did not move.
    int repaired=0;
    for (int n:{0,1,7,9,10,11,18,24,64,96,157,158,159,160,161})
    {
        for (bool full:{false,true})
        {
            const auto fresh=root/(std::string(full?"mixed-":"short-")+std::to_string(n));
            Lease access;
            setup(access,fresh);
            const auto before=readBack(access);
            auto damage=full?older:PageBytes{};
            if (!full) damage.size=n;
            std::copy_n(next.bytes.begin(),n,damage.bytes.begin());
            {
                std::ofstream out(fresh/"South.sav",std::ios::binary|std::ios::trunc);
                out.write(reinterpret_cast<const char*>(damage.bytes.data()),damage.size);
                out.close();
                require(bool(out),"partial fixture write");
            }
            const auto during=readBack(access);
            require(during==Pair{before[0],damage},"partial fixture bytes");
            Journal<Gate> line;
            require(line.open(access.names(),during,site.land,game.paths())==Issue::Clear &&
                    pack(line.confirmed())==latest,"wrong partial survivor");
            game.field=line.confirmed().record;
            game.options=line.confirmed().preferences;
            game.title();
            updateExample(game,2);
            require(line.submit(game,site.land,false,true),"rewrite interrupted page");
            const auto after=readBack(access);
            require(after[0]==latest && after[1]==pack(line.confirmed()) &&
                    line.confirmed().generation==3 && reopen(access,site).encode()==line.confirmed().encode(),
                    "partial repair did not preserve the old slot");
            ++repaired;
        }
    }
    std::cout << prefixes << " prefix lengths, " << combined << " mixed tails, " << initial
              << " lone partial refusals and " << repaired << " physical recovery fixtures passed\n";
}

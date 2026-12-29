#include "Rehearsal.h"

namespace basin
{
void Rehearsal::script()
{
    if (trial==Trial::Rushes || trial==Trial::Flurries) { footage(); return; }
    auto task=[&](Task k,int n=0,const char* tag=nullptr){ list.push_back({k,n,tag}); };
    auto expect=[&](Page page){ task(Check,int(page)); };
    auto press=[&](Act a){ task(Tap,int(a)); };
    auto choose=[&](int n){ task(Select,n); press(Act::Use); };
    auto walk=[&](Stop stop){ expect(Page::Walk); task(Walk,int(stop)); task(Face,int(stop)); };
    auto use=[&](Stop stop){ walk(stop); press(Act::Use); };
    auto picture=[&](const char* name){ task(Photo,0,name); };
    auto paper=[&](){ expect(Page::Slip); press(Act::Use); };
    auto talk=[&](int answer){ expect(Page::Talk); choose(answer); expect(Page::Talk); press(Act::Use); };
    const bool full=trial==Trial::Full, winter=trial==Trial::Winter;
    const bool rescue=full || trial==Trial::Rescue;
    const bool spur=trial==Trial::Alternative || full || winter;
    const bool extended=full || winter;
    const bool charts=full || trial==Trial::SaveAtA || trial==Trial::ContinueA;
    auto survey=[&](Stop station)
    {
        use(station);
        if (station==Stop::A) { if (charts) picture("Training"); paper(); }
        expect(Page::Scope);
        if (station==Stop::A && charts) picture("Mounted");
        if (winter) picture(station==Stop::A?"RainGauge":station==Stop::B?"FrostBank":"Crest");
        press(Act::ZoomIn);
        press(Act::ZoomIn);
        for (int k=0;k<SightCount;++k)
        {
            if (k!=0 && !full && !(spur && k==3)) continue;
            task(Vane,k);
            task(Read,k);
            if (winter && station==Stop::A && k==3) picture("WinterSignal");
            if (charts)
            {
                if (station==Stop::A)
                    picture(k==0?"NorthVane":k==1?"WestVane":k==2?"EastVane":"CairnVane");
                if (station==Stop::B) picture(k==0?"BLine":k==1?"BWinch":k==2?"BEast":"BCairn");
                if (station==Stop::C) picture(k==0?"CLine":k==1?"CWinch":k==2?"CEast":"CCairn");
            }
            press(Act::Use);
            if (k==0 && charts && station==Stop::B) picture("Triangle");
        }
        task(Vane,-1);
        press(Act::Map);
        expect(Page::Map);
        if (charts) picture(station==Stop::A ? "RayMap" : station==Stop::B ? "FixMap" : "ControlMap");
        if (full && station==Stop::B)
        {
            press(Act::Focus);
            picture("SketchMap");
            press(Act::Focus);
            picture("PermitMap");
            press(Act::Focus);
            press(Act::Next);
            press(Act::ZoomIn);
            press(Act::ZoomIn);
            press(Act::Mark);
            picture("DetailMap");
            press(Act::Mark);
            press(Act::Home);
        }
        press(Act::Back);
        expect(Page::Scope);
        press(Act::Survey);
    };
    auto inspect=[&](Stop site)
    {
        use(site);
        expect(Page::Inspect);
        if (charts) picture(site==Stop::Stake?"BrightStamp":"OldStamp");
        task(TurnSeal);
        if (charts) picture(site==Stop::Stake?"Counterfeit":"Plate");
        press(Act::Use);
        expect(Page::Walk);
    };
    expect(Page::Title);
    if (trial==Trial::Menus)
    {
        picture("Title");
        choose(3);
        expect(Page::Options);
        picture("Options");
        task(Select,12);
        press(Act::Right);
        task(Select,13);
        press(Act::Right);
        task(Select,14);
        press(Act::Right);
        picture("Contrast");
        press(Act::Back);
        expect(Page::Title);
        choose(4);
        expect(Page::Guide);
        picture("Guide");
        press(Act::Right);
        picture("Guide2");
        press(Act::Right);
        picture("Guide3");
        press(Act::Right);
        picture("GuidePad");
        press(Act::Back);
        choose(5);
        expect(Page::Credits);
        picture("Credits");
        task(StopHere);
        return;
    }
    if (trial==Trial::Afterword)
    {
        const auto place=game.field.postscript();
        const auto verdict=game.field.verdict;
        if (place==Stop::None) { task(StopHere); return; }
        choose(0);
        expect(Page::Walk);
        press(Act::Book);
        task(Select,0);
        picture("Journal");
        press(Act::Mark);
        expect(Page::Map);
        picture("Pin");
        press(Act::Mark);
        press(Act::Back);
        walk(place);
        task(Framing,int(place));
        picture("Return");
        press(Act::Use);
        expect(Page::Slip);
        picture("Letter");
        press(Act::Use);
        if (verdict==Ending::Spur)
        {
            walk(Stop::Stake);
            task(Framing,int(Stop::Stake));
            picture("Uprooted");
            use(Stop::Pump);
            expect(Page::Talk);
            picture("Olga");
            press(Act::Use);
        }
        else if (verdict==Ending::Inquiry)
        {
            expect(Page::Switchboard);
            choose(1);
            expect(Page::Talk);
            picture("Marta");
            press(Act::Use);
            choose(2);
            expect(Page::Talk);
            picture("Bohus");
            press(Act::Use);
            press(Act::Back);
        }
        else
        {
            expect(Page::Drive);
            choose(0);
            expect(Page::Talk);
            picture("Julo");
            press(Act::Use);
            press(Act::Back);
            if (verdict==Ending::Relief)
            {
                walk(Stop::Motor);
                task(Framing,-1);
                picture("Seal");
            }
        }
        expect(Page::Walk);
        task(StopHere);
        return;
    }
    if (trial==Trial::ContinueA)
    {
        choose(0);
        expect(Page::Walk);
        picture("Restored");
        press(Act::Book);
        expect(Page::Book);
        press(Act::Right);
        picture("RestoredBook");
        press(Act::Back);
    }
    else
    {
        if (charts) picture("Title");
        choose(winter ? 2 : 1);
        if (winter) { expect(Page::Reset); picture("Reset"); choose(0); }
        expect(Page::Brief);
        if (charts || winter) picture("Brief");
        press(Act::Use);
        expect(Page::Walk);
        if (charts || winter) picture("Trailhead");
        use(Stop::Entrance);
        if (charts) picture("Porch");
        walk(Stop::Case);
        if (charts) picture("Ledger");
        press(Act::Use);
        if (charts) picture("GreenCase");
        paper();
        if (full)
        {
            walk(Stop::Tracks);
            picture("Tread");
            press(Act::Use);
            picture("Heel");
            paper();
            use(Stop::Phone);
            expect(Page::Switchboard);
            picture("Exchange");
            choose(1);
            choose(0);
            expect(Page::Talk);
            picture("Marta");
            press(Act::Use);
            choose(2);
            expect(Page::Talk);
            picture("Foreman");
            choose(1);
            expect(Page::Talk);
            picture("RedLine");
            press(Act::Use);
            press(Act::Back);
            use(Stop::Stove);
            paper();
        }
        if (trial==Trial::Arrive) { task(StopHere); return; }
        if (rescue)
        {
            use(Stop::Store);
            paper();
            press(Act::Light);
            press(Act::Light);
        }
        if (full)
        {
            use(Stop::Blind);
            paper();
            task(Wild,0);
            press(Act::Survey);
            expect(Page::Scope);
            task(FocusAnimal,0);
            picture("Wildlife");
            press(Act::Use);
            press(Act::Survey);
            use(Stop::Lens);
            paper();
            task(Wild,1);
            press(Act::Survey);
            task(FocusAnimal,1);
            picture("NorthAnimal");
            press(Act::Use);
            press(Act::Survey);
            press(Act::Pack);
            picture("Kit");
            task(Select,3);
            picture("Amber");
            task(Select,5);
            press(Act::Light);
            press(Act::Light);
            press(Act::Mark);
            expect(Page::Map);
            picture("Pinned");
            press(Act::Mark);
            press(Act::Back);
        }
        survey(Stop::A);
        if (trial==Trial::SaveAtA) { task(StopHere); return; }
    }
    if (rescue)
    {
        use(Stop::Slip);
        paper();
        use(Stop::Motor);
        expect(Page::Drive);
        if (full) picture("West");
        choose(0);
        if (full) picture("Mechanic");
        talk(0);
        press(Act::Back);
        use(Stop::Valve);
        expect(Page::Gauge);
        task(TurnGauge);
        if (full) picture("Sluice");
        press(Act::Use);
        paper();
    }
    survey(Stop::B);
    if (rescue)
    {
        use(Stop::Motor);
        choose(1);
        paper();
        expect(Page::Drive);
        choose(2);
        expect(Page::Ride);
        task(Hold,3);
        if (full) picture("Boarding");
        task(Hold,6);
        task(Pan,11);
        task(Hold,7);
        if (full) picture("Carrier");
        task(Hold,19);
        expect(Page::Walk);
    }
    if (spur)
    {
        use(Stop::Pump);
        if (full) picture("Spring");
        talk(1);
        expect(Page::Lab);
        if (full) picture("Assay");
        if (winter) press(Act::Hint);
        // Keep the tap open for one second on the middle tube and inspect
        // a real partial fill before continuing with the comparison.
        press(Act::Use);
        task(Hold,1);
        if (full) picture("Pour");
        task(TopUp);
        press(Act::Left);
        press(Act::Use);
        task(TopUp);
        press(Act::Left);
        press(Act::Use);
        task(TopUp);
        if (full) picture("Silt");
        task(Hold,3);
        if (full) picture("Sample");
        if (!winter)
        {
            press(Act::Use);
            expect(Page::Lab);
            if (full) picture("Mismatch");
            press(Act::Left);
        }
        press(Act::Use);
        paper();
        inspect(Stop::Stake);
    }
    if (extended) survey(Stop::C);
    inspect(Stop::Stone);
    if (full)
    {
        use(Stop::Archive);
        picture("Carbon");
        paper();
        press(Act::Book);
        expect(Page::Book);
        task(Select,0);
        picture("Cases");
        task(Select,1);
        picture("Readings");
        task(Select,2);
        picture("Proofs");
        task(Select,3);
        press(Act::Next);
        picture("Record");
        task(Select,4);
        for (int I=0;I<3;++I) press(Act::Next);
        picture("Routes");
        press(Act::Back);
        use(Stop::Archive);
    }
    else use(Stop::Phone);
    expect(Page::Switchboard);
    if (full) picture("Office");
    choose(0);
    expect(Page::Report);
    const int choice=full ? 3 : rescue ? 1 : spur ? 2 : 0;
    task(Select,choice);
    picture("Report");
    press(Act::Use);
    expect(Page::Confirm);
    picture("Confirm");
    choose(0);
    expect(Page::End);
    picture("Outcome");
    choose(0);
    expect(Page::Credits);
    picture("Credits");
    task(StopHere);
}

Instruction Rehearsal::fail(const char* label) const
{
    Instruction r;
    r.type=Instruction::Error;
    r.label=label;
    return r;
}
Instruction Rehearsal::lookAt(Aim target) const
{
    Instruction command;
    command.type=Instruction::Mouse;
    command.x=delta(target.bearing,game.field.aim.bearing);
    command.y=target.altitude-game.field.aim.altitude;
    return command;
}
Instruction Rehearsal::drive(Point goal)
{
    if (route.empty())
    {
        route=trail.trace(game.field.at,goal,game.field.access());
        point=0;
        if (route.empty()) return fail("route unavailable");
    }
    while (point<route.size() && (route[point]-game.field.at).sq()<1.e-7) ++point;
    if (point==route.size()) { route.clear(); return {}; }
    const auto offset=route[point]-game.field.at;
    const auto desired=offset.bearing();
    if (std::abs(delta(desired,game.field.aim.bearing))>.001)
        return lookAt({desired,-3.3});
    Instruction command;
    command.type=Instruction::Forward;
    command.sprint=!game.options.walkToggle;
    const double speed=game.outdoors() ? (command.sprint?5.85:3.14) : 2.15;
    command.dt=std::min(1./30.,offset.length()/speed);
    walked+=command.dt*speed;
    return command;
}

Instruction Rehearsal::command()
{
    for (int cycle=0;cycle<30 && next<list.size();++cycle)
    {
        const auto step=list[next];
        const int n=step.value;
        if (++attempts>20000) return fail("rehearsal stalled");
        auto done=[&](){ ++next; attempts=0; };
        auto tap=[&](Act key)
        {
            Instruction command;
            command.type=Instruction::Press;
            command.key=key;
            return command;
        };
        switch (step.kind)
        {
            case Tap:done(); return tap(Act(n));
            case Select:
                if (n>=game.choices() || attempts>game.choices()+1) return fail("selection unavailable");
                if (game.pick!=n) return tap(Act::Down);
                done();
                break;
            case Check:
                if (game.page!=Page(n)) return fail("screen mismatch");
                done();
                break;
            case Walk: case Wild:
            {
                if (game.page!=Page::Walk) return fail("walker inactive");
                Point target=step.kind==Wild ? overlooks[std::size_t(n)]
                                             : info(Stop(n)).approach;
                auto action=drive(target);
                if (action.type!=Instruction::Wait) return action;
                done();
                break;
            }
            case Face:
            {
                const auto k=Stop(n);
                if (attempts==1)
                {
                    if (tripod(k)>=0) return lookAt({(landmarks[0]-game.field.at).bearing()-4.,0});
                    return lookAt({(info(k).at-game.field.at).bearing(),k==Stop::Stone?-42.: k==Stop::Stake?-49.:
                        k==Stop::Tracks?-47.: k==Stop::Case?-23.: k==Stop::Phone?-27.: k==Stop::Stove?-23.:-13.});
                }
                if (game.stop()!=k) return fail("interaction missing");
                done();
                break;
            }
            case Framing:
            {
                done();
                if (n==-1) return lookAt({216.,-22.});
                if (Stop(n)==Stop::Archive) return lookAt({37.,-10.});
                if (Stop(n)==Stop::Cairn) return lookAt({66.,-37.});
                if (Stop(n)==Stop::Stake) return lookAt({87.,-48.});
                if (Stop(n)==Stop::East) return lookAt({167.,-32.});
                return lookAt({180.,-20.});
            }
            case Vane:
                if (game.stand<0 || !game.inLens() || attempts>SightCount+1) return fail("selector unavailable");
                if (int(game.mapVane)!=(n<0?int(game.field.target()):n)) return tap(Act::Next);
                done();
                break;
            case Read:
            {
                if (game.stand<0 || !game.inLens()) return fail("instrument missing");
                if (attempts==1)
                {
                    const auto p=landmarks[n];
                    auto aim=directionTo(game.field.at,game.camera().z,p,field.z(p)+signals[n]);
                    aim.bearing+=game.stand==0 ? .022 : -.018;
                    aim.altitude+=.012;
                    return lookAt(aim);
                }
                auto eye=game.camera();
                auto hit=Survey::trace(field,eye.at,eye.z,eye.aim);
                if (!hit.through || hit.target!=n) return fail("shot not centred");
                done();
                break;
            }
            case FocusAnimal:
            {
                const auto subject=game.animal(n);
                const auto target=directionTo(game.field.at,game.camera().z,subject.at,subject.shoulder());
                done();
                return lookAt(target);
            }
            case TurnGauge:
                if (attempts>25) return fail("dial blocked");
                if (game.gaugeTick()!=game.desiredTick()) return tap(Act::Right);
                done();
                break;
            case TopUp:
                if (attempts>176) return fail("tap did not close");
                if (!game.lab.open()) { done(); break; }
                if (game.lab.glass(game.lab.tap).volume>=.75) return tap(Act::Use);
                {
                    Instruction wait;
                    wait.dt=1./30.;
                    return wait;
                }
            case TurnSeal:
                if (attempts>24) return fail("plate blocked");
                if (game.turnAngle()!=180.) return tap(Act::Right);
                done();
                break;
            case Roll:
            {
                done();
                Instruction cut;
                cut.type=Instruction::Splice;
                cut.label=step.tag;
                return cut;
            }
            case Beat: case Amble: case Sweep: case Align: case Follow:
            {
                // A fixed number of ordinary inputs per take. The camera,
                // wildlife, contacts and sight lines all belong to gameplay.
                Instruction motion;
                if (attempts==1) first=game.field.aim;
                const auto t=smooth(0.,double(n),double(attempts));
                if (step.kind==Amble)
                {
                    if (game.page!=Page::Walk) return fail("subject cannot walk here");
                    motion.type=Instruction::Forward;
                }
                if (step.kind==Sweep || step.kind==Align)
                {
                    if (!game.live()) return fail("view locked");
                    Aim target{step.bearing,step.tilt};
                    if (step.kind==Align)
                    {
                        if (game.stand<0 || !game.inLens()) return fail("tripod required");
                        const auto k=std::size_t(game.mapVane);
                        const auto p=landmarks[k];
                        target=directionTo(game.field.at,game.camera().z,p,field.z(p)+signals[k]);
                        target.bearing+=game.stand==0?.022:-.018;
                        target.altitude+=.012;
                    }
                    motion=lookAt({wrap(first.bearing+delta(target.bearing,first.bearing)*t),
                                   first.altitude+(target.altitude-first.altitude)*t});
                }
                if (step.kind==Follow)
                {
                    const auto subject=game.animal(int(step.bearing));
                    motion=lookAt(directionTo(game.field.at,game.camera().z,subject.at,subject.shoulder()));
                }
                motion.dt=1./30.;
                if (attempts==n) done();
                return motion;
            }
            case Pan: done(); return lookAt({double(n),-16.});
            case Photo:
            {
                done();
                Instruction shot;
                shot.type=Instruction::Picture;
                shot.label=step.tag;
                return shot;
            }
            case Hold:
                if (hold<n)
                {
                    Instruction wait;
                    wait.dt=1./30.;
                    hold+=wait.dt;
                    return wait;
                }
                hold=0;
                done();
                break;
            case StopHere:
            {
                Instruction finish;
                finish.type=Instruction::Finish;
                return finish;
            }
        }
    }
    return fail("missing terminal");
}
}

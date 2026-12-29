#include "Expedition.h"
#include "Chart.h"

namespace basin
{
void Expedition::enterScope(int station)
{
    if (!field.has(Fact::Case)) { raise(Alert::MissingCase); return; }
    stand=station;
    zoom=station>=0 ? 0 : 1;
    walkBlend=0;
    filter=field.has(Fact::Amber);
    if (station>=0)
    {
        field.at=stations[std::size_t(station)];
        // Start level but preserve the observer's azimuth. Finding the
        // signal remains the player's task, even with numeric notes enabled.
        field.aim.altitude=0;
        sound(Effect::Lock);
        if (!field.has(Fact::Orient))
        {
            field.set(Fact::Orient);
            slip(Paper::Instructions,Page::Scope);
            checkpoint();
            return;
        }
    }
    else sound(Effect::Snap);
    change(Page::Scope);
    memoAge=4.;
}
void Expedition::closeScope()
{
    stand=-1;
    zoom=0;
    filter=false;
    sound(Effect::Lock);
    change(Page::Walk);
}
void Expedition::capture()
{
    if (zoom==0) { raise(Alert::NeedZoom); return; }
    const auto observer=camera();
    for (int i=0;i<2;++i)
    {
        const auto subject=animal(i);
        const auto target=directionTo(observer.at,observer.z,subject.at,subject.shoulder());
        const double difference=delta(observer.aim.bearing,target.bearing);
        const double vertical=observer.aim.altitude-target.altitude;
        const double distance=(subject.at-observer.at).length();
        const double width=std::min(5.,.53+std::atan2(.60,distance)/Degree);
        if (distance<1.6 || distance>105 || difference*difference+vertical*vertical>width*width
             || land.visible(observer.at,observer.z,subject.at,subject.shoulder())<0) continue;
        lastAnimal=i;
        field.set(i ? Fact::AnimalNorth : Fact::AnimalWest);
        field.set(Fact::Amber,field.has(Fact::AnimalWest)&&field.has(Fact::AnimalNorth));
        raise(Alert::Sighted,4.5);
        sound(Effect::Snap);
        checkpoint();
        return;
    }
    if (stand<0) { raise(Alert::NeedStation); sound(Effect::Tap); return; }
    const auto hit=Survey::trace(land,observer.at,observer.z,observer.aim);
    if (!hit.through)
    {
        raise(hit.miss<4.2 ? Alert::Skim : Alert::Miss,2.4);
        sound(Effect::Tap);
        return;
    }
    const auto k=Beacon(hit.target);
    // A centred physical vane wins over an earlier map selection. Keep the
    // entry visible and make Next advance from the target actually recorded.
    mapVane=k;
    const bool solved=field.book.fix(k).valid;
    const bool added=field.book.record(stand,hit.target,observer.aim);
    const auto result=field.book.fix(k);
    if (result.count==3) field.set(Fact::ThirdSight);
    const bool crosses=result.valid && (!solved || (added && result.count==3));
    raise(crosses ? Alert::Crossed : added ? Alert::Reading : Alert::Replaced,3.8);
    sound(Effect::Snap);
    sound(crosses ? Effect::Success : Effect::Pencil);
    checkpoint();
}
void Expedition::sheet(Page next)
{
    if (page==next) { back(); return; }
    if (page!=Page::Map && page!=Page::Book && page!=Page::Pack)
        beforeSheet=page==Page::Scope ? Page::Scope : page==Page::Pause ? Page::Pause : Page::Walk;
    change(next,next==Page::Book ? chapter : 0);
    // Keep a chosen overlay, instrument target and scale between
    // consultations. Follow the walker if the old crop lost them.
    if (next==Page::Map && mapZoom>1.)
    {
        const Point offset=field.at-mapCenter;
        if (std::abs(offset.x)*mapZoom>Chart::HalfWidth*.9 ||
            std::abs(offset.y)*mapZoom>Chart::HalfHeight*.9)
        {
            mapCenter=field.at;
            dragMap(0.,0.);
        }
    }
    sound(Effect::Fold);
}
void Expedition::press(Act key)
{
    if (key==Act::Language)
    {
        options.english=!options.english;
        sound(Effect::Tick);
        checkpoint();
        return;
    }
    if (key==Act::Use || key==Act::Primary) { answer(); return; }
    if (key==Act::Back || key==Act::Auxiliary) { back(); return; }
    if (page==Page::Walk || page==Page::Scope || page==Page::Map || page==Page::Book || page==Page::Pack)
    {
        if (key==Act::Map || key==Act::Book || key==Act::Pack)
        {
            sheet(key==Act::Map ? Page::Map : key==Act::Book ? Page::Book : Page::Pack);
            return;
        }
    }
    if ((page==Page::Book || page==Page::Pack) && key==Act::Mark)
    {
        const auto place=errand();
        if (page==Page::Book && (chapter==0 || chapter==4))
        {
            const auto need=field.lead(chapter==4?Ending(proposal+1):Ending::Freeze);
            if (need==Lead::Original) mapVane=field.target();
            if (need==Lead::Drive) mapVane=Beacon::Drive;
            if (need==Lead::East) mapVane=Beacon::Trestle;
            if (need==Lead::North) mapVane=field.winter?Beacon::Signal:Beacon::Cairn;
            mapLayer=need==Lead::Duplicate?2:0;
        }
        sheet(Page::Map);
        if (mapZoom>1.)
        {
            // Keep the full segment to the destination on paper.
            const auto gap=place-field.at;
            if (std::abs(gap.x)*mapZoom>Chart::HalfWidth*1.73 ||
                std::abs(gap.y)*mapZoom>Chart::HalfHeight*1.73) mapZoom=1.;
            mapCenter=(place+field.at)*.5;
            dragMap(0.,0.);
        }
        markMap(place,false);
        return;
    }
    if (key==Act::Next && (page==Page::Map || (page==Page::Scope && stand>=0)))
    {
        mapVane=Beacon((int(mapVane)+1)%SightCount);
        if (notice==Alert::Reading || notice==Alert::Replaced || notice==Alert::Crossed)
        {
            notice=Alert::None;
            noticeTime=0;
        }
        sound(Effect::Turn);
        return;
    }
    if (page==Page::Book && key==Act::Next)
    {
        if (chapter==3) speaker=(speaker+1)%int(Witness::Count);
        else if (chapter==4) proposal=(proposal+1)%4;
        else return;
        sound(Effect::Fold);
        return;
    }
    if (page==Page::Pack && key==Act::Light)
    {
        if (!field.has(Fact::Workshop)) { raise(Alert::NeedTools); return; }
        field.set(Fact::Lamp,!field.has(Fact::Lamp));
        sound(Effect::Snap);
        checkpoint();
        return;
    }
    if (page==Page::Map)
    {
        if (key==Act::ZoomIn || key==Act::ZoomOut)
        {
            if (mapZoom==1 && key==Act::ZoomIn) mapCenter=field.at;
            mapZoom=clamp(mapZoom*(key==Act::ZoomIn ? 1.35 : 1./1.35),1.,4.);
            dragMap(0,0);
            sound(Effect::Turn);
        }
        else if (key==Act::Home) { mapCenter={}; mapZoom=1; }
        else if (key==Act::Focus) { mapLayer=(mapLayer+1)%3; sound(Effect::Fold); }
        else if (key==Act::Mark)
        {
            if (pinned) { pinned=false; sound(Effect::Pencil); }
            else markMap(mapCenter);
        }
        else if (key==Act::Hint) { help=!help; sound(Effect::Paper); }
        return;
    }
    if (page==Page::Lab)
    {
        if (key==Act::Hint)
        {
            lab.assist=!lab.assist;
            sound(Effect::Tick);
            return;
        }
        const int changeTap=(key==Act::Up || key==Act::Left || key==Act::ZoomOut)?-1:
                            (key==Act::Down || key==Act::Right || key==Act::ZoomIn)?1:0;
        if (changeTap && !lab.open())
        {
            lab.move(changeTap);
            flash=0;
            sound(Effect::Turn);
        }
        return;
    }
    if (page==Page::Ride) return;
    if (page==Page::Walk || page==Page::Scope)
    {
        if (key==Act::Hint)
        {
            help=!help;
            memoAge=help ? 12 : 4;
            sound(Effect::Paper);
        }
        else if (key==Act::Light)
        {
            if (!field.has(Fact::Workshop)) { raise(Alert::NeedTools); return; }
            field.set(Fact::Lamp,!field.has(Fact::Lamp));
            raise(field.has(Fact::Lamp) ? Alert::LampOn : Alert::LampOff,2.1);
            sound(Effect::Snap);
            checkpoint();
        }
        else if (key==Act::Survey)
        {
            if (page==Page::Scope) closeScope();
            else enterScope(tripod(stop()));
        }
        else if (key==Act::Home)
        {
            field.aim.altitude=0;
            raise(Alert::ResetView,1.3);
            sound(Effect::Tick);
        }
        else if (key==Act::Focus && page==Page::Scope && field.has(Fact::Amber))
        {
            filter=!filter;
            sound(Effect::Snap);
        }
        else if (key==Act::ZoomIn || key==Act::ZoomOut)
        {
            if (page!=Page::Scope)
            {
                if (key==Act::ZoomIn) enterScope(tripod(stop()));
                return;
            }
            const int newZoom=clamp(zoom+(key==Act::ZoomIn ? 1 : -1),0,maxZoom());
            if (!newZoom && stand<0) { closeScope(); return; }
            if (newZoom!=zoom) { zoom=newZoom; sound(Effect::Turn); }
            else if (!newZoom) closeScope();
        }
        return;
    }
    if (key==Act::Up || key==Act::Down)
    {
        const int changeBy=key==Act::Up ? -1 : 1;
        if (page==Page::Gauge || page==Page::Inspect) wheel(-changeBy);
        else hover((pick+changeBy+choices())%choices());
        if (page==Page::Book) chapter=pick;
    }
    else if (key==Act::Left || key==Act::Previous || key==Act::ZoomOut) adjust(-1);
    else if (key==Act::Right || key==Act::Next || key==Act::ZoomIn) adjust(1);
}
void Expedition::look(double dx,double dy)
{
    if (!live()) return;
    if (page==Page::Ride && (std::abs(dx)>.0001 || std::abs(dy)>.0001))
        followCable=false;
    field.aim.bearing=wrap(field.aim.bearing+dx);
    field.aim.altitude=clamp(field.aim.altitude+dy,-78.,78.);
}

void Expedition::advance(double elapsed,const Control& keys)
{
    const double dt=clamp(elapsed,0.,.10);
    age+=dt;
    captionLeft=std::max(0.,captionLeft-dt);
    noticeTime=std::max(0.,noticeTime-dt);
    if (!noticeTime) notice=Alert::None;
    if (page==Page::Map)
    {
        const double amount=96*dt/mapZoom;
        dragMap(keys.right*amount,-keys.forward*amount);
    }
    if (page==Page::Lab)
    {
        flash=std::max(0.,flash-dt);
        const int mask=field.sample;
        feedback(lab.advance(dt,field.sample));
        if (field.sample!=mask) checkpoint();
        return;
    }
    if (!live()) return;
    field.seconds+=dt;
    wildlife(dt);
    autoSave+=dt;
    field.rest=std::max(0.,field.rest-dt);
    memoAge=std::max(0.,memoAge-dt);
    blockedTime=std::max(0.,blockedTime-dt);
    const double angular=dt*(keys.fine ? 18. : 74.)/magnification[std::size_t(zoom)];
    look(keys.yaw*angular,keys.pitch*angular*.79);
    retract=std::max(0.,retract-dt);
    if (page==Page::Ride)
    {
        const double beforeRide=rideTime;
        rideTime+=dt;
        if (followCable)
        {
            // The first deliberate look ends camera steering for this trip.
            // Start looking into the open cage, then ease towards travel.
            const double enter=smooth(.15,4.52,rideTime);
            const double swing=smooth(4.65,8.85,rideTime);
            const double travel=(site::Trestle-site::Drive).bearing()+(rideEast?0.:180.);
            field.aim.bearing=wrap(boarding.bearing+delta(180.,boarding.bearing)*enter
                                   +delta(travel,180.)*swing);
            field.aim.altitude=boarding.altitude*(1.-enter)-8.*enter+(rideEast?10.:-.4)*swing;
        }
        for (double t:{0.,3.1,5.1,8.5,25.5,28.5,32.2})
            if (beforeRide<t && rideTime>=t) sound(t<6||t>26 ? Effect::Lock : Effect::Gear);
        if (rideTime>=TravelSeconds) leaveRide();
        return;
    }
    if (autoSave>=24) checkpoint();
    if (field.seconds>=nextBird)
    {
        nextBird=field.seconds+20.+7.*std::sin(field.seconds*.37);
        if (outdoors()) sound((field.at-site::Clearing).sq()<44*44 ? Effect::Chamois : Effect::Bird);
    }
    if (page!=Page::Walk) return;
    const auto facing=direction(field.aim.bearing);
    auto requested=facing*keys.forward+facing.right()*keys.right;
    if (requested.sq()>1) requested=requested.unit();
    const bool brisk=options.walkToggle ? runLatch : keys.fast;
    const double speed=Paths::indoors(field.at) ? 2.15 : brisk ? 5.85 : 3.14;
    const double before=field.steps;
    if (requested.sq()>.0001)
    {
        const auto m=walking.move(field.at,requested*(dt*speed),field.access());
        field.at=m.at;
        field.steps+=m.distance;
        stall=m.distance<dt*speed*.14 ? stall+dt : 0.;
        if (stall>.31 && blockedTime<=0 && noticeTime<=0)
        {
            if (m.reason==Obstruction::Water) raise(Alert::Wet,2.4);
            else if (m.reason==Obstruction::Slope) raise(Alert::Fall,2.4);
            else if (m.reason==Obstruction::Boundary) raise(Alert::Outside,2.4);
            else if (m.reason==Obstruction::Door) raise(Alert::Key,2.4);
            else if (m.reason==Obstruction::Obstacle && (help || options.guide>0))
                raise(Alert::Blocked,2.4);
            blockedTime=3.2;
        }
    }
    else stall=0;
    const double below=walking.underfoot(field.at);
    stepLift+=(below-stepLift)*(1.-std::exp(-dt*(below>stepLift?9.:6.)));
    const double distance=field.steps-before;
    const double walk=distance>dt*.2 ? (brisk ? 1. : .63) : 0.;
    walkBlend+=(walk-walkBlend)*std::min(1.,dt*11.);
    const double uneven=1.+.059*std::sin(field.steps*1.162)+.031*std::sin(field.steps*3.771);
    const double stride=(brisk?1.575:1.21)*uneven;
    stepTime+=distance;
    if (stepTime>=stride)
    {
        stepTime=std::fmod(stepTime,stride);
        if (Paths::decking(field.at)) sound(Effect::FootBoard);
        else if (below<.02 && (land.path(field.at)>.58 || land.slope(field.at).sq()<.14)) sound(Effect::FootEarth);
        else sound(Effect::FootStone);
    }
}

Air Expedition::weather() const
{
    if (!field.active || page==Page::Title) return {.13,.06,.02,.08};
    const double t=field.seconds;
    const double progress=std::min(1.,t/1370.)*.63+.12*std::min(2,field.crossing().count)
                         +(field.has(Fact::Original) ? .13 : 0);
    const double front=(.16+.77*smooth(180,420,t))*(.51+.49*std::sin(t*.014-.8));
    const double breakLight=1-.93*smooth(0.,34.,field.rest);
    const double rain=saturate(front*breakLight+(field.winter?.29:0));
    const double snow=saturate((field.winter?.50:.02)+.34*rain+.23*progress);
    const double dusk=.85*smooth(.42,1.,progress);
    return {progress,rain,dusk,snow};
}
double Expedition::carriage() const
{
    if (page!=Page::Ride) return field.has(Fact::CarEast)?1.:0.;
    const double t=rideTime<0 ? 1.-saturate((rideTime+20.)/20.) :
                                saturate((rideTime-8.)/18.);
    // The traction motor ramps up, cruises at constant speed and brakes.
    constexpr double ramp=.135;
    const double u=t<ramp ? t*t/(2*ramp) : t>1-ramp ? 1.-(1.-t)*(1.-t)/(2*ramp) : t-ramp*.5;
    const double x=t>1-ramp ? 1.-(1.-u)/(1.-ramp) : u/(1.-ramp);
    return rideEast ? x : 1.-x;
}

Hoist Expedition::hoist() const
{
    const double s=carriage();
    const auto at=cablePoint(s);
    const double rail=cableLevel(s);
    const bool transitActive=page==Page::Ride;
    const double t=rideTime;
    const double down=transitActive ? smooth(0.,3.,t)-smooth(5.,8.,t)+smooth(26.,29.,t)
                                    : smooth(0.,3.1,retract);
    const double open=transitActive ? smooth(2.4,3.2,t)-smooth(4.5,5.2,t)
                                  +smooth(28.8,29.52,t)-smooth(31.3,32.16,t) : 0.;
    const double top=rail-1.96-Eye;
    const double level=down>0 ? top*(1.-down)+(walking.floor(at)+.064)*down : top;
    return {s,rail,level,open,at};
}
Camera Expedition::camera() const
{
    if (page==Page::Title || (!field.active && page!=Page::Brief))
        return {{-106,28},9.09,{67.,3.8},80};
    Camera eye{field.at,walking.floor(field.at)+Eye,field.aim,fieldOfView(options.fov,zoom)};
    // Close-ups use the same accessible operating positions and real moving
    // parts as a visitor on foot. They never alter the saved view or location.
    auto close=[&](Stop place,double bearing,double pitch,double angle)
    {
        const auto station=info(place).approach;
        return Camera{station,walking.floor(station)+Eye,{wrap(bearing),pitch},angle};
    };
    if (page==Page::Gauge)
        return close(Stop::Valve,-15.,-19.,74.);
    if (page==Page::Lab) return close(Stop::Pump,79.,-14.,52.);
    if (page==Page::Switchboard || (page==Page::Talk && (person==Witness::Marta || person==Witness::Bohus)))
        return field.at.x>0 ? close(Stop::Archive,21.,-12.,74.) : close(Stop::Phone,17.,-23.,72.);
    if (page==Page::Talk && person==Witness::Olga) return close(Stop::Pump,110.,-14.,74.);
    if (page==Page::Drive || (page==Page::Talk && person==Witness::Julo))
        return close(atEast?Stop::East:Stop::Motor,162.,-7.,72.);
    if (page==Page::Inspect)
        return inspectStake?close(Stop::Stake,90.,-44.,78.):close(Stop::Stone,47.,-46.,78.);
    if (page==Page::Ride)
    {
        const auto lift=hoist();
        const Point start=info(rideEast ? Stop::Motor : Stop::East).approach;
        const Point end=info(rideEast ? Stop::East : Stop::Motor).approach;
        const double centre=smooth(.2,2.52,rideTime);
        const double board=smooth(3.2,4.87,rideTime),exit=smooth(29.5,31.25,rideTime);
        const Point pad=field.at*(1.-centre)+start*centre;
        eye.at=pad*(1-board)+lift.at*(board-exit)+end*exit;
        eye.z=(walking.floor(pad)+Eye)*(1-board)+(lift.floor+Eye)*(board-exit)+(walking.floor(end)+Eye)*exit;
    }
    if (page==Page::Walk && !options.reduced)
    {
        const double phase=field.steps*Circle/2.63;
        eye.at=eye.at+direction(eye.aim.bearing).right()*(std::sin(phase)*.012*walkBlend);
        eye.z+=stepLift+std::sin(phase*2)*.018*walkBlend;
    }
    return eye;
}
}

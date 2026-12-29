#include "Expedition.h"

namespace basin
{
Stop Expedition::stop() const
{
    return walking.nearby(field.at,field.aim.bearing,field.access(),field.located());
}
void Expedition::slip(Paper paper,Page next)
{
    note=paper;
    beforePaper=next;
    change(Page::Slip);
    sound(Effect::Paper);
}
void Expedition::converse(Witness caller)
{
    person=caller;
    // Keep the witness statement used by the board intact after the ruling.
    response=afterCall();
    change(Page::Talk);
    sound(Effect::Ring);
}
void Expedition::reply(int choice)
{
    const auto k=std::size_t(person);
    field.answers[k]=clamp(choice+1,1,2);
    constexpr std::array<Fact,4> answers{Fact::ArchiveCall,Fact::ForemanCall,Fact::Mechanic,Fact::TalkedSpring};
    field.set(answers[k]);
    response=true;
    pick=0;
    age=0;
    sound(Effect::Relay);
    checkpoint();
}
void Expedition::wheel(int step)
{
    if (page==Page::Inspect)
    {
        turn=wrap(turn+step*15.);
        if (std::abs(delta(180,turn))<=31) seenBack=true;
    }
    else
    {
        auto& current=field.valve;
        current=(current+step+24)%24;
    }
    sound(Effect::Gear);
}
void Expedition::feedback(Suspension::Feedback value)
{
    using F=Suspension::Feedback;
    if (value==F::None) return;
    latest=value;
    flash=1.6;
    switch (value)
    {
        case F::Start:sound(Effect::Pour);break;
        case F::Over:sound(Effect::Drain);break;
        case F::Locked:sound(Effect::Glass);break;
        case F::Wait:case F::None:break;
        default:sound(Effect::Snap);break;
    }
}
void Expedition::sampleWater()
{
    if (!lab.ready()) { feedback(lab.pour()); return; }
    if (lab.tap!=lab.lower())
    {
        lab.incorrect=true;
        sound(Effect::Tap);
        return;
    }
    field.set(Fact::Sample);
    sound(Effect::Pencil);
    slip(Paper::Hydrology);
    checkpoint();
}
void Expedition::chooseDrive()
{
    if (pick==0) { converse(Witness::Julo); return; }
    if (pick==1)
    {
        if (field.has(Fact::Motor)) { raise(Alert::Already); return; }
        if (!field.has(Fact::Workshop)) { raise(Alert::NeedTools); return; }
        if (!field.has(Fact::Valve)) { raise(Alert::NeedValve); return; }
        if (!field.current()) { raise(Alert::Filed); return; }
        field.set(Fact::Motor);
        sound(Effect::Motor);
        slip(Paper::Motor,Page::Drive);
        checkpoint();
        return;
    }
    if (pick==2)
    {
        if (!field.power()) { raise(Alert::NoPower); return; }
        rideEast=!atEast;
        boarding=field.aim;
        followCable=!options.reduced;
        // If the cage is on the other side, first run it back empty.
        rideTime=atEast==field.has(Fact::CarEast) ? 0 : -20.;
        retract=0;
        change(Page::Ride);
        sound(Effect::Relay);
        checkpoint();
        return;
    }
    back();
}
void Expedition::leaveRide()
{
    field.at=info(rideEast ? Stop::East : Stop::Motor).approach;
    followCable=false;
    field.set(Fact::LoadTest);
    field.set(Fact::CarEast,rideEast);
    retract=3.1;
    change(Page::Walk);
    sound(Effect::Lock);
    raise(Alert::Reached);
    checkpoint();
}

void Expedition::visit(Stop stopAt)
{
    if (stopAt==Stop::Entrance)
    {
        field.set(Fact::Door);
        raise(Alert::DoorOpen,2.4);
        sound(Effect::Door);
        checkpoint();
        return;
    }
    if (stopAt==Stop::Case)
    {
        if (field.has(Fact::Case)) { slip(Paper::Case); return; }
        field.set(Fact::Case);
        sound(Effect::Drawer);
        slip(Paper::Case);
        checkpoint();
        return;
    }
    if (stopAt==Stop::Tracks)
    {
        field.set(Fact::Heel);
        sound(Effect::Pencil);
        slip(Paper::Heel);
        checkpoint();
        return;
    }
    if (!field.has(Fact::Case))
    {
        raise(Alert::MissingCase);
        return;
    }
    const int position=tripod(stopAt);
    if (position>=0) { enterScope(position); return; }
    switch (stopAt)
    {
        case Stop::Phone:
            change(Page::Switchboard,field.has(Fact::Original) ? 0 : 1);
            sound(Effect::Ring);
            break;
        case Stop::Stove:
            field.set(Fact::Heater);
            field.rest=180;
            sound(Effect::Stove);
            slip(Paper::Stove);
            break;
        case Stop::Store:
            field.set(Fact::Workshop);
            sound(Effect::Take);
            slip(Paper::Shed);
            break;
        case Stop::Valve:
            if (field.has(Fact::Valve)) { slip(Paper::Intake); break; }
            gaugeTarget=field.winter ? 16 : 8;
            change(Page::Gauge);
            sound(Effect::Turn);
            break;
        case Stop::Motor: case Stop::East:
            atEast=stopAt==Stop::East;
            if (stopAt==field.postscript())
            {
                if (atEast) field.set(Fact::InspectedEast);
                slip(atEast?Paper::East:Paper::Motor,Page::Drive);
            }
            else if (atEast && !field.has(Fact::InspectedEast))
            {
                field.set(Fact::InspectedEast);
                slip(Paper::East,Page::Drive);
            }
            else change(Page::Drive,field.power() ? 2 : field.has(Fact::Mechanic) ? 1 : 0);
            break;
        case Stop::Pump:
            if (!field.has(Fact::TalkedSpring) || (!field.current() && field.has(Fact::Sample)))
            { converse(Witness::Olga); break; }
            if (field.has(Fact::Sample)) { slip(Paper::Hydrology); break; }
            lab.begin(field.winter,field.sample,help);
            flash=0;
            latest=Suspension::Feedback::None;
            change(Page::Lab);
            sound(Effect::Glass);
            sound(Effect::Turn);
            break;
        case Stop::Stone: case Stop::Stake:
            inspectStake=stopAt==Stop::Stake;
            turn=0;
            seenBack=field.has(inspectStake ? Fact::Replica : Fact::Original);
            change(Page::Inspect);
            sound(Effect::Take);
            break;
        case Stop::Archive:
            if (field.postscript()==Stop::Archive)
            {
                slip(Paper::Archive,Page::Switchboard);
                break;
            }
            if (field.has(Fact::CarbonCopy) && field.power())
            {
                change(Page::Switchboard,field.has(Fact::Original) ? 0 : 1);
                sound(Effect::Ring);
                break;
            }
            field.set(Fact::CarbonCopy);
            slip(Paper::Archive);
            break;
        case Stop::Blind:
            field.set(Fact::Ranger);
            field.set(Fact::DryBoots);
            sound(Effect::Take);
            slip(Paper::Blind);
            break;
        case Stop::Cairn:
            field.set(Fact::CornerRead);
            slip(Paper::Cairn);
            break;
        case Stop::Lens:
            field.set(Fact::Lens);
            sound(Effect::Take);
            slip(Paper::Lens);
            break;
        case Stop::Slip:
            field.set(Fact::Slip);
            slip(Paper::Slip);
            break;
        default:
            if (help) raise(Alert::Help);
            else { memoAge=5; sound(Effect::Paper); }
            return;
    }
    checkpoint();
}

void Expedition::recordDecision()
{
    const auto choice=Ending(reportChoice+1);
    if (!field.current() || !field.eligible(choice)) { change(Page::Report); return; }
    field.verdict=choice;
    options.unlocks|=1<<reportChoice;
    sound(Effect::Success);
    change(Page::End);
    checkpoint();
}

void Expedition::answer()
{
    switch (page)
    {
        case Page::Title:
            if (pick==0)
            {
                if (!field.active) { raise(Alert::NoSample); return; }
                change(Page::Walk);
                memoAge=5;
            }
            else if (pick==1 || pick==2)
            {
                restartWinter=pick==2;
                if (restartWinter && !winterUnlocked()) { raise(Alert::AwaitProof); return; }
                if (field.active) change(Page::Reset,1);
                else start(restartWinter);
            }
            else if (pick==6) { checkpoint(); quit=true; }
            else
            {
                beforeChoices=Page::Title;
                slotBeforeOptions=pick;
                change(pick==3 ? Page::Options : pick==4 ? Page::Guide : Page::Credits);
            }
            break;
        case Page::Reset:
            if (pick==0) start(restartWinter); else back();
            break;
        case Page::Brief:
            change(Page::Walk);
            memoAge=7;
            sound(Effect::Fold);
            break;
        case Page::Walk:visit(stop());break;
        case Page::Scope:capture();break;
        case Page::Pause:
            if (pick==0) back();
            else if (pick==6) { checkpoint(); title(); }
            else if (pick<=3) sheet(pick==1 ? Page::Map : pick==2 ? Page::Book : Page::Pack);
            else
            {
                beforeChoices=Page::Pause;
                slotBeforeOptions=pick;
                change(pick==4 ? Page::Options : Page::Guide);
            }
            break;
        case Page::Options:changeOption(1);break;
        case Page::Guide: if (pick+1<choices()) hover(pick+1); else back(); break;
        case Page::Map: case Page::Book: case Page::Pack: case Page::Slip: case Page::Credits:back();break;
        case Page::Switchboard:
            if (pick==0)
            {
                if (!field.current()) change(Page::End);
                else if (field.has(Fact::Original)) change(Page::Report);
                else raise(Alert::AwaitProof);
            }
            else if (pick==1) converse(Witness::Marta);
            else if (pick==2) converse(Witness::Bohus);
            else back();
            break;
        case Page::Talk:if (response) back(); else reply(pick);break;
        case Page::Drive:chooseDrive();break;
        case Page::Ride:leaveRide();break;
        case Page::Gauge:
            if (gaugeTick()!=gaugeTarget) { raise(Alert::GaugeOff); sound(Effect::Lock); return; }
            field.set(Fact::Valve);
            sound(Effect::Lock);
            slip(Paper::Intake);
            checkpoint();
            break;
        case Page::Lab:sampleWater();break;
        case Page::Inspect:
            if (!seenBack) { raise(Alert::LookBack); return; }
            field.set(inspectStake ? Fact::Replica : Fact::Original);
            sound(Effect::Pencil);
            change(Page::Walk);
            raise(inspectStake ? Alert::Rubbing : Alert::MarkFound,5.);
            memoAge=5.;
            checkpoint();
            break;
        case Page::Report:
            if (pick==4) { back(); return; }
            if (!field.eligible(Ending(pick+1))) { raise(Alert::AwaitProof); return; }
            reportChoice=pick;
            change(Page::Confirm,1);
            sound(Effect::Fold);
            break;
        case Page::Confirm:if (pick==0) recordDecision(); else back();break;
        case Page::End:
            if (pick==0) { beforeChoices=Page::End; slotBeforeOptions=0; change(Page::Credits); }
            else if (pick==1) { change(Page::Walk); memoAge=7.; }
            else title();
            break;
    }
}

void Expedition::back()
{
    sound(Effect::Fold);
    switch (page)
    {
        case Page::Title:pick=6;break;
        case Page::Brief:change(Page::Walk); memoAge=6; break;
        case Page::Scope:closeScope();break;
        case Page::Walk:checkpoint(); change(Page::Pause);break;
        case Page::Options:case Page::Credits:case Page::Guide:change(beforeChoices,slotBeforeOptions);break;
        case Page::Map:case Page::Book:case Page::Pack:
            change(beforeSheet);
            break;
        case Page::Slip:
            change(beforePaper,beforePaper==Page::Drive && field.power()?2:0);
            memoAge=5.;
            break;
        case Page::Talk:
            if (person==Witness::Bohus || person==Witness::Marta)
            {
                int next=person==Witness::Marta ? 1 : 2;
                if (field.has(Fact::Original)) next=0;
                else if (response && !field.has(Fact::ArchiveCall)) next=1;
                else if (response && !field.has(Fact::ForemanCall)) next=2;
                change(Page::Switchboard,next);
            }
            else if (person==Witness::Julo) change(Page::Drive,field.power()?2:1);
            else if (response && !afterCall()) visit(Stop::Pump);
            else change(Page::Walk);
            response=false;
            break;
        case Page::Report:change(Page::Switchboard);break;
        case Page::Confirm:change(Page::Report,reportChoice);break;
        case Page::Reset:change(Page::Title,restartWinter ? 2 : 1);break;
        case Page::Ride:leaveRide();break;
        case Page::Pause:case Page::End:case Page::Gauge:case Page::Lab:case Page::Inspect:
        case Page::Drive:case Page::Switchboard:
            change(Page::Walk);
            break;
    }
}
}

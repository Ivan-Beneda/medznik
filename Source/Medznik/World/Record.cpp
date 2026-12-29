#include "Expedition.h"
#include "Chart.h"

namespace basin
{
bool Preferences::legal() const
{
    return guide>=0 && guide<=2 && sensitivity>=1 && sensitivity<=12 && fov>=71 && fov<=99
        && quality>=0 && quality<=3 && scale>=60 && scale<=100 && volume>=0 && volume<=100
        && ambient>=0 && ambient<=100 && text>=0 && text<=2 && window>=0 && window<=2
        && limit>=0 && limit<=3 && unlocks>=0 && unlocks<=15;
}
Goal Record::goal() const
{
    if (!active || !has(Fact::Case)) return Goal::Desk;
    if (!current()) return Goal::Complete;
    if (has(Fact::Original)) return Goal::CallIn;
    if (located()) return Goal::FindStone;
    const auto n=crossing().count;
    if (n==0) return Goal::FirstSight;
    if (winter && n==2) return Goal::ThirdSight;
    return Goal::SecondSight;
}
Stop Record::postscript() const
{
    // One new place to revisit after each ruling. This is derived from the
    // signed report, so existing saved surveys can open the same afterword.
    switch (verdict)
    {
        case Ending::Freeze:return Stop::Motor;
        case Ending::Relief:return Stop::East;
        case Ending::Spur:return Stop::Cairn;
        case Ending::Inquiry:return Stop::Archive;
        default:return Stop::None;
    }
}
Lead Record::lead(Ending outcome) const
{
    // One source of truth for both the board and the journal. Ordering is
    // advisory. Evidence may still be gathered in any order.
    if (!has(Fact::Original)) return Lead::Original;
    if (outcome==Ending::Inquiry)
    {
        if (!has(Fact::ArchiveCall)) return Lead::Marta;
        if (!has(Fact::ForemanCall)) return Lead::Bohus;
    }
    if (outcome==Ending::Relief || outcome==Ending::Inquiry)
    {
        if (!has(Fact::Mechanic)) return Lead::Julo;
        if (!has(Fact::Motor))
        {
            if (!has(Fact::Workshop)) return Lead::Tools;
            if (!has(Fact::Valve)) return Lead::Water;
            return Lead::Fuse;
        }
    }
    if (outcome==Ending::Relief && !has(Fact::Slip)) return Lead::Manifest;
    if (outcome==Ending::Inquiry || outcome==Ending::Spur)
    {
        if (!has(Fact::Replica)) return Lead::Duplicate;
        if (!has(Fact::Sample)) return Lead::Spring;
    }
    if (outcome==Ending::Spur && !book.fix(winter?Beacon::Signal:Beacon::Cairn).valid)
        return Lead::North;
    if (outcome==Ending::Inquiry)
    {
        if (!has(Fact::CarbonCopy)) return Lead::Copy;
        if (!book.fix(Beacon::Drive).valid) return Lead::Drive;
        if (!book.fix(Beacon::Trestle).valid && !(matchingHeel() && has(Fact::Slip)))
            return Lead::East;
    }
    return Lead::Ready;
}
bool Record::eligible(Ending outcome) const
{
    return outcome>Ending::None && outcome<Ending::Count && lead(outcome)==Lead::Ready;
}

Point Expedition::errand() const
{
    const auto& r=field;
    auto at=[](Stop k){ return info(k).approach; };
    if (!r.current() && page==Page::Book && chapter==0) return at(r.postscript());
    if (page==Page::Pack)
    {
        switch (pick)
        {
            case 2:return at(Stop::Lens);
            case 3:case 4:return at(Stop::Blind);
            case 5:case 6:return at(Stop::Store);
            case 7:return at(Stop::Pump);
            case 8:return at(Stop::Stake);
            case 9:return at(Stop::Slip);
            default:return at(r.has(Fact::Door)?Stop::Case:Stop::Entrance);
        }
    }
    if (page==Page::Book && chapter==3)
    {
        if (speaker==int(Witness::Julo))
            return r.answers[2]==2?at(Stop::Slip):at(Stop::Motor);
        if (speaker==int(Witness::Olga)) return at(Stop::Pump);
        if (r.answers[std::size_t(speaker)]==2) return at(Stop::Archive);
        return at(Stop::Phone);
    }
    auto nextStation=[&](Beacon mark)
    {
        const auto& angles=r.book.rows[std::size_t(mark)];
        if (r.book.total()==0) return stations[0];
        double best=1.e9;
        auto station=stations[0];
        for (std::size_t i=0;i<angles.size();++i)
        {
            const double distance=(stations[i]-r.at).sq();
            if (!angles[i].valid() && distance<best)
            {
                best=distance;
                station=stations[i];
            }
        }
        return station;
    };
    const auto pending=r.lead(chapter==4?Ending(proposal+1):Ending::Freeze);
    switch (pending)
    {
        case Lead::Original:
            if (!r.has(Fact::Case)) return at(r.has(Fact::Door)?Stop::Case:Stop::Entrance);
            return r.located()?r.search():nextStation(r.target());
        case Lead::Tools:return at(Stop::Store);
        case Lead::Water:return at(Stop::Valve);
        case Lead::Fuse:case Lead::Julo:return at(Stop::Motor);
        case Lead::Manifest:return at(Stop::Slip);
        case Lead::Duplicate:return at(Stop::Stake);
        case Lead::Spring:return at(Stop::Pump);
        case Lead::Copy:return at(Stop::Archive);
        case Lead::Drive:return nextStation(Beacon::Drive);
        case Lead::East:return nextStation(Beacon::Trestle);
        case Lead::North:return nextStation(r.winter?Beacon::Signal:Beacon::Cairn);
        case Lead::Marta:case Lead::Bohus:case Lead::Ready:
            if (r.has(Fact::CarbonCopy) && r.power() &&
                (r.at-at(Stop::Archive)).sq()<(r.at-at(Stop::Phone)).sq()) return at(Stop::Archive);
            return at(Stop::Phone);
    }
    return site::Lodge;
}
bool Record::legal(const Ground& land,const Paths& paths) const
{
    if ((facts>>int(Fact::Count))!=0 || verdict>=Ending::Count) return false;
    if (!std::isfinite(at.x) || !std::isfinite(at.y) || !std::isfinite(aim.bearing)
        || !std::isfinite(aim.altitude) || !std::isfinite(seconds) || !std::isfinite(steps)
        || !std::isfinite(rest)) return false;
    if (aim.bearing<0 || aim.bearing>=360 || std::abs(aim.altitude)>82) return false;
    if (seconds<0 || seconds>1.e9 || steps<0 || steps>1.e10 || rest<0 || rest>180) return false;
    if (valve<0 || valve>=24 || sample<0 || sample>7) return false;
    for (int a:answers) if (a<0 || a>2) return false;
    if (paths.canStand(at,access())!=Obstruction::Free) return false;
    if (!book.consistent(land)) return false;
    if (book.total() && !has(Fact::Case)) return false;
    if (has(Fact::Original) && !located()) return false;
    if (has(Fact::Motor) && !(has(Fact::Workshop) && has(Fact::Valve))) return false;
    if (has(Fact::CarEast) && !has(Fact::LoadTest)) return false;
    if (has(Fact::LoadTest) && !has(Fact::Motor)) return false;
    if ((sample && !has(Fact::TalkedSpring)) || (has(Fact::Sample) && sample!=7)) return false;
    if (has(Fact::Lamp) && !has(Fact::Workshop)) return false;
    if (has(Fact::Amber) && !(has(Fact::AnimalWest) && has(Fact::AnimalNorth))) return false;
    return current() || eligible(verdict);
}

void Expedition::checkpoint() { ++serial; autoSave=0; }
void Expedition::sound(Effect fx)
{
    if (sounds.size()<30) sounds.push_back(fx);
    if (fx==Effect::Door || fx==Effect::Bird || fx==Effect::Chamois ||
        (page==Page::Ride && (fx==Effect::Lock || fx==Effect::Gear || fx==Effect::Relay)))
    {
        caption=fx;
        captionLeft=2.78;
    }
}
void Expedition::raise(Alert message,double duration)
{
    notice=message;
    noticeTime=duration;
}
void Expedition::change(Page next,int selection)
{
    page=next;
    pick=selection;
    age=0;
    notice=Alert::None;
    noticeTime=0;
    runLatch=false;
}
void Expedition::title()
{
    stand=-1;
    zoom=0;
    help=options.guide==2;
    filter=false;
    mapVane=field.target();
    mapCenter={};
    mapZoom=1.;
    mapLayer=0;
    change(Page::Title,field.active ? 0 : 1);
}
void Expedition::start(bool winter)
{
    field=Record{};
    captionLeft=0;
    lab={};
    latest=Suspension::Feedback::None;
    flash=0;
    field.active=true;
    field.winter=winter;
    stand=-1;
    zoom=0;
    help=options.guide==2;
    filter=false;
    walkBlend=stepTime=blockedTime=memoAge=stepLift=stall=0;
    rideTime=retract=0;
    avoidance={};
    urge={};
    extraStride={};
    nextBird=17;
    lastAnimal=-1;
    pinned=false;
    mapVane=field.target();
    mapCenter={};
    mapZoom=1.;
    mapLayer=0;
    chapter=speaker=proposal=0;
    change(Page::Brief);
    checkpoint();
}
int Expedition::extraProof() const
{
    int n=0;
    for (auto f:{Fact::Workshop,Fact::Valve,Fact::Motor,Fact::Mechanic,Fact::ArchiveCall,
                 Fact::ForemanCall,Fact::Slip,Fact::Replica,Fact::Sample,Fact::CarbonCopy,
                 Fact::Ranger,Fact::Lens,Fact::AnimalWest,Fact::AnimalNorth,Fact::DryBoots,Fact::Heel})
        if (field.has(f)) ++n;
    return n;
}
int Expedition::choices() const
{
    switch (page)
    {
        case Page::Title: case Page::Pause: return 7;
        case Page::Options:return Preferences::Rows;
        case Page::Switchboard: case Page::Drive:return 4;
        case Page::Talk:return response ? 1 : 2;
        case Page::Report:return 5;
        case Page::Reset: case Page::Confirm:return 2;
        case Page::End:return 3;
        case Page::Guide:return 4;
        case Page::Book:return 5;
        case Page::Pack:return 10;
        default:return 1;
    }
}
void Expedition::hover(int index)
{
    if (index>=0 && index<choices() && index!=pick)
    {
        pick=index;
        if (page==Page::Book) chapter=pick;
        sound(Effect::Tick);
    }
}
void Expedition::changeOption(int amount)
{
    auto& o=options;
    const bool positive=amount>=0;
    const int step=positive ? 1 : -1;
    auto wrapIndex = [step](int x,int count) { return (x+step+count)%count; };
    switch (pick)
    {
        case 0:o.english=!o.english;break;
        case 1:o.guide=wrapIndex(o.guide,3);help=o.guide==2;break;
        case 2:o.sensitivity=clamp(o.sensitivity+step,1,12);break;
        case 3:o.fov=clamp(o.fov+2*step,71,99);break;
        case 4:o.quality=wrapIndex(o.quality,4);break;
        case 5:o.scale=clamp(o.scale+5*step,60,100);break;
        case 6:o.window=wrapIndex(o.window,3);break;
        case 7:o.limit=wrapIndex(o.limit,4);break;
        case 8:o.verticalSync=!o.verticalSync;break;
        case 9:o.volume=clamp(o.volume+5*step,0,100);break;
        case 10:o.ambient=clamp(o.ambient+5*step,0,100);break;
        case 11:o.subtitles=!o.subtitles;break;
        case 12:o.text=wrapIndex(o.text,3);break;
        case 13:o.contrast=!o.contrast;break;
        case 14:o.reduced=!o.reduced;break;
        case 15:o.invert=!o.invert;break;
        case 16:o.walkToggle=!o.walkToggle;break;
        case 17:o.toolToggle=!o.toolToggle;break;
        default:back();return;
    }
    sound(Effect::Turn);
    checkpoint();
}
void Expedition::adjust(int step)
{
    if (page==Page::Options) { changeOption(step); return; }
    if (page==Page::Gauge || page==Page::Inspect) { wheel(step); return; }
    const int count=choices();
    if (count>1)
    {
        hover((pick+count+(step>0 ? 1 : -1))%count);
        if (page==Page::Book) chapter=pick;
    }
}
void Expedition::dragMap(double east,double south)
{
    const double limitX=mapZoom>1 ? Chart::PaperX-Chart::HalfWidth/mapZoom : 0.;
    const double limitY=mapZoom>1 ? Chart::PaperY-Chart::HalfHeight/mapZoom : 0.;
    mapCenter.x=clamp(mapCenter.x+east,-limitX,limitX);
    mapCenter.y=clamp(mapCenter.y+south,-limitY,limitY);
}

void Expedition::markMap(Point p,bool allowToggle)
{
    if (page!=Page::Map || !std::isfinite(p.x) || !std::isfinite(p.y)) return;
    if (pinned && allowToggle && (p-pin).length()<8./mapZoom) pinned=false;
    else if (std::abs(p.x)<=Chart::PaperX && std::abs(p.y)<=Chart::PaperY)
    {
        pinned=true;
        pin=p;
    }
    else return;
    sound(Effect::Pencil);
}
}

#pragma once
#include "Route.h"
#include "Suspension.h"

namespace basin
{
enum class Page : std::uint8_t
{
    Title, Brief, Walk, Scope, Pause, Options, Guide, Credits,
    Map, Book, Pack, Slip, Switchboard, Talk, Drive, Gauge, Inspect,
    Report, Confirm, End, Reset, Ride, Lab
};
enum class Act : std::uint8_t
{
    Up,Down,Left,Right,Use,Back,Survey,Map,Book,Pack,Hint,Focus,
    Previous,Next,ZoomIn,ZoomOut,Light,Home,Language,Primary,Auxiliary,Point,Mark
};
enum class Fact : std::uint8_t
{
    Door, Case, ArchiveCall, ForemanCall, Workshop, Valve, Motor, Mechanic,
    Sample, Replica, Original, CarbonCopy, Ranger, Lens, Slip, AnimalWest,
    AnimalNorth, Heater, Orient, Lamp, DryBoots, Amber, TalkedSpring,
    CornerRead, InspectedEast, LoadTest, ThirdSight, CarEast, Heel, Count
};
enum class Witness : std::uint8_t { Marta, Bohus, Julo, Olga, Count };
enum class Ending : std::uint8_t { None, Freeze, Relief, Spur, Inquiry, Count };
enum class Paper : std::uint8_t
{
    Case, Archive, Shed, Instructions, Motor, Slip, Lens, Intake,
    Hydrology, Blind, Animal, Cairn, Stove, East, Index, Heel
};
enum class Alert : std::uint8_t
{
    None, Outside, Fall, Wet, Blocked, Key, MissingCase, NeedStation,
    NeedZoom, Miss, Skim, Reading, Replaced, Crossed, Sighted, NoSample,
    NoPower, NeedTools, NeedValve, Started, LampOn, LampOff, ResetView,
    MarkFound, Rubbing, GaugeOff, Inspected, LookBack, AwaitProof, Saved, Unsaved,
    Filed, Reached, Help, Waiting, Already, TimeShift, DoorOpen
};
enum class Effect : std::uint8_t
{
    Paper, Tick, Pencil, Lock, Snap, Turn, Ring, Fold, Drawer, Take, Tap, FootStone,
    FootEarth, FootBoard, Gear, Door, Stove, Motor, Relay, Wind, Bird, Chamois, Success, Pour, Glass, Drain
};
enum class Lead : std::uint8_t
{
    Original, Marta, Bohus, Julo, Tools, Water, Fuse, Manifest,
    Duplicate, Spring, Copy, Drive, East, North, Ready
};
enum class Goal : std::uint8_t
{
    Desk, FirstSight, SecondSight, ThirdSight, FindStone, CallIn, Complete
};
struct Preferences
{
    bool english=false;
    int guide=1;       // minimal, field notes, numerical help
    int sensitivity=6;
    int fov=83;        // 16:9 horizontal reference angle, maintains height
    int quality=2;     // low, medium, high, very high
    int scale=100;     // scene resolution percentage
    int volume=70;
    int ambient=84;
    int text=1;
    int window=0;
    int limit=1;
    bool invert=false,subtitles=true,reduced=false,contrast=false;
    bool walkToggle=false,toolToggle=false,verticalSync=true;
    int unlocks=0;
    static constexpr int Rows=19;
    bool legal() const;
};

struct Record
{
    bool active=false,winter=false;
    std::uint64_t facts=0;
    std::array<int,4> answers{};
    Ending verdict=Ending::None;
    Point at=site::FirstView;
    Aim aim{34,-4};
    double seconds=0,steps=0,rest=0;
    Survey book{};
    int valve=1,sample=0;
    bool has(Fact fact) const { return (facts & (std::uint64_t(1)<<int(fact)))!=0; }
    void set(Fact fact,bool enabled=true)
    {
        const auto bit=std::uint64_t(1)<<int(fact);
        if (enabled) facts|=bit;
        else facts&=~bit;
    }
    Passage access() const { return {has(Fact::Door),has(Fact::DryBoots)}; }
    Beacon target() const { return winter ? Beacon::Cairn : Beacon::Signal; }
    Crossing crossing() const { return book.fix(target()); }
    Point search() const { return crossing().point+(winter ? winterOffset : summerOffset); }
    bool located() const { auto mark=crossing(); return mark.valid && (!winter || mark.count==3); }
    bool current() const { return verdict==Ending::None; }
    bool matchingHeel() const { return has(Fact::Heel) && has(Fact::Replica); }
    bool power() const { return has(Fact::Motor) && verdict!=Ending::Freeze && verdict!=Ending::Spur; }
    Goal goal() const;
    Stop postscript() const;
    Lead lead(Ending outcome) const;
    bool eligible(Ending outcome) const;
    bool legal(const Ground& land,const Paths& paths) const;
};

struct Control
{
    double forward=0,right=0,yaw=0,pitch=0;
    bool fast=false,fine=false;
};
struct Air
{
    double hour=0,rain=0,dusk=0,snow=0;
};
struct Camera
{
    Point at{};
    double z=0;
    Aim aim{};
    double fov=0;
};
struct Hoist
{
    // One counterbalanced freight cage travels on the centre rope.
    double progress=0, pole=0, floor=0, gate=0;
    Point at{};
};
struct Animal
{
    Point at{};
    double elevation=0,bearing=0,pace=0;
    double size=1, pitch=0, neck=0, glance=0, bounce=0;
    double shoulder() const { return elevation+bounce+.704*size; }
};
struct Limb
{
    // World positions in metres. Hip, knee, hock and ankle.
    std::array<Point,4> at;
    std::array<double,4> height;
};

class Expedition
{
    const Ground& land;
    const Paths walking;
    double stepTime=0,noticeTime=0,blockedTime=0,autoSave=0,nextBird=18;
    double memoAge=0,stepLift=0,stall=0;
    int slotBeforeOptions=0;
    Page beforeChoices=Page::Title,beforePaper=Page::Walk,beforeSheet=Page::Walk;
    bool restartWinter=false,rideEast=false,followCable=false;
    Aim boarding{};
    double rideTime=0,retract=0;
    std::array<Point,2> avoidance{},urge{};
    std::array<double,2> extraStride{};
    void wildlife(double dt);
    bool inspectStake=false;
    int gaugeTarget=0;
    void feedback(Suspension::Feedback value);
    void sampleWater();
    double turn=0;
    bool seenBack=false;
    std::uint32_t serial=0;
    void change(Page next,int selection=0);
    void visit(Stop stop);
    void slip(Paper note,Page next=Page::Walk);
    void converse(Witness caller);
    void reply(int choice);
    void start(bool winter);
    void enterScope(int stand);
    void closeScope();
    void capture();
    void chooseDrive();
    void recordDecision();
    void leaveRide();
    void wheel(int step);
    void answer();
    void back();
    void changeOption(int step);
    void sheet(Page next);
    void checkpoint();
public:
    explicit Expedition(const Ground& ground,const Scenery& props)
        :land(ground),walking(ground,props){}
    Preferences options;
    Record field;
    Page page=Page::Title;
    int pick=0,stand=-1,zoom=0,chapter=0,reportChoice=0;
    int speaker=0,proposal=0;
    Point errand() const;
    Paper note=Paper::Case;
    Witness person=Witness::Marta;
    Alert notice=Alert::None;
    int lastAnimal=-1;
    Effect caption=Effect::Wind;
    double captionLeft=0;
    bool help=false,quit=false,runLatch=false,filter=false,response=false;
    bool atEast=false;
    bool choosingWinter() const { return restartWinter; }
    double age=0,walkBlend=0,mapZoom=1;
    Point mapCenter{},pin{};
    bool pinned=false;
    int mapLayer=0;
    Beacon mapVane=Beacon::Signal;
    void markMap(Point p,bool allowToggle=true);
    std::vector<Effect> sounds;
    std::uint32_t changes() const { return serial; }
    Suspension lab;
    Suspension::Feedback latest=Suspension::Feedback::None;
    double flash=0;
    int desiredTick() const { return gaugeTarget; }
    int gaugeTick() const { return field.valve; }
    bool isSeal() const { return inspectStake; }
    double turnAngle() const { return turn; }
    bool canRead() const { return seenBack; }
    bool toEast() const { return rideEast; }
    double transit() const { return rideTime; }
    bool afterCall() const { return !field.current() && (person!=Witness::Olga || field.has(Fact::Sample)); }
    bool live() const { return page==Page::Walk || page==Page::Scope || page==Page::Ride; }
    bool outdoors() const { return !Paths::indoors(field.at); }
    bool inLens() const { return page==Page::Scope && zoom>0; }
    int maxZoom() const { return field.has(Fact::Lens) ? 3 : 2; }
    bool winterUnlocked() const { return options.unlocks!=0; }
    int extraProof() const;
    int choices() const;
    double noticeLeft() const { return noticeTime; }
    double memoLeft() const { return memoAge; }
    const Paths& paths() const { return walking; }
    Stop stop() const;
    Animal animal(int index) const;
    Limb stance(const Animal& goat,int leg) const;
    Air weather() const;
    Camera camera() const;
    static constexpr double TravelSeconds=34.;
    Hoist hoist() const;
    double carriage() const;
    void title();
    void raise(Alert message,double duration=3.2);
    void sound(Effect fx);
    void look(double dx,double dy);
    void advance(double elapsed,const Control& keys);
    void press(Act key);
    void hover(int index);
    void adjust(int step);
    void dragMap(double east,double south);
};
}

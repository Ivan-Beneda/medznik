#pragma once
#include "Expedition.h"
#include "TrailGuide.h"
#include <string>

namespace basin
{
enum class Trial
{
    Basic, Rescue, Alternative, Full, SaveAtA, ContinueA, Winter, Menus, Arrive, Reader, Afterword, Rushes, Flurries, None
};
struct Instruction
{
    enum Type { Wait, Press, Mouse, Forward, Picture, Splice, Finish, Error } type=Wait;
    Act key=Act::Use;
    double x=0,y=0,dt=0;
    bool sprint=false;
    const char* label=nullptr;
};

// Read-only observer. It can ask a test driver for ordinary key presses,
// mouse movement and walking time. It cannot change a record or set a pose.
class Rehearsal
{
    enum Task
    {
        Tap,Select,Walk,Wild,Face,Framing,Vane,Read,FocusAnimal,TurnGauge,TopUp,TurnSeal,
        Check,Hold,Pan,Photo,Roll,Beat,Amble,Sweep,Align,Follow,StopHere
    };
    struct Step
    {
        Task kind;
        int value;
        const char* tag;
        double bearing=0,tilt=0;
    };
    const Expedition& game;
    const Ground& field;
    TrailGuide trail;
    Trial trial;
    std::vector<Step> list;
    std::vector<Point> route;
    std::size_t next=0,point=0;
    int attempts=0;
    double hold=0,walked=0;
    Aim first{};
    void script();
    void footage();
    Instruction fail(const char* label) const;
    Instruction drive(Point goal);
    Instruction lookAt(Aim target) const;
public:
    Rehearsal(const Expedition& state,const Ground& data,Trial exercise)
        :game(state),field(data),trail(state.paths(),data),trial(exercise){ script(); }
    Instruction command();
    int index() const { return int(next); }
    double distance() const { return walked; }
};
}

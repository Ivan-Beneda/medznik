#pragma once
#include "Land.h"

namespace basin
{
// A short, fictional comparison of visible sediment. Units of the glass
// are tenths of a litre. Settling times and the amount of visible sediment
// are exaggerated for play. This is not a water quality test.
struct Suspension
{
    static constexpr double Mark=.75, Band=.073, Rest=2.65;
    enum class Mode { Closed, Flow, Draining, Resting, Ready };
    enum class Feedback { None, Closed, Under, Over, Locked, Drain, Start, Wait };
    struct Cylinder
    {
        double volume=0,settled=0;
        Mode mode=Mode::Closed;
    };
    std::array<Cylinder,3> jars{};
    int tap=1;
    bool winter=false,assist=false,incorrect=false;
    int lower() const { return winter?2:0; }
    int upper() const { return 2-lower(); }
    int source(int i) const { return i==1?1:i==lower()?0:2; }
    double weight(int i) const { return i==1?.135:i==lower()?.150:.016; }
    const Cylinder& glass(int i) const { return jars[std::size_t(i)]; }
    double depth(int i) const { return glass(i).volume*weight(i)*glass(i).settled*.94; }
    double haze(int i) const { return weight(i)*(1.-.94*glass(i).settled); }
    bool open() const { return glass(tap).mode==Mode::Flow; }
    bool ready() const
    {
        for (auto& j:jars) if (j.mode!=Mode::Ready) return false;
        return true;
    }
    void begin(bool cold,int completed,bool guided)
    {
        *this=Suspension{};
        winter=cold;
        assist=guided;
        for (int i=0;i<3;++i)
            if (completed&(1<<i)) jars[std::size_t(i)]={Mark,1.,Mode::Ready};
        if (completed&2) tap=completed&1?2:0;
        if (ready()) tap=0;
    }
    void move(int deltaTap)
    {
        if (open()) return;
        tap=(tap+deltaTap+3)%3;
        if (ready() && tap==1) tap=(tap+deltaTap+3)%3;
        incorrect=false;
    }
    Feedback pour()
    {
        auto& current=jars[std::size_t(tap)];
        switch (current.mode)
        {
        case Mode::Ready:return Feedback::Locked;
        case Mode::Draining:case Mode::Resting:return Feedback::Wait;
        case Mode::Closed:current.mode=Mode::Flow; return Feedback::Start;
        case Mode::Flow:
            current.mode=Mode::Closed;
            if (current.volume>Mark+Band) { current.mode=Mode::Draining; return Feedback::Over; }
            if (current.volume<Mark-Band) return Feedback::Under;
            current.mode=Mode::Resting;
            return Feedback::Closed;
        }
        return Feedback::None;
    }
    Feedback advance(double dt,int& mask)
    {
        Feedback note=Feedback::None;
        const bool finished=ready();
        for (int i=0;i<3;++i)
        {
            auto& current=jars[std::size_t(i)];
            if (current.mode==Mode::Flow)
            {
                // Three constant-head feeds. The needle valve restricts
                // flow above the first six marks for a forgiving stop.
                const double speed=i==1?.344:i==lower()?.381:.309;
                const double head=std::max(0.,.6-current.volume);
                const double fast=std::min(dt,head/speed);
                current.volume=std::min(1.,current.volume+speed*(fast+(dt-fast)*.445));
                if (assist && current.volume>=Mark)
                {
                    current.volume=Mark;
                    note=pour();
                }
                else if (current.volume>=1.) note=pour();
            }
            else if (current.mode==Mode::Draining)
            {
                current.volume=std::max(.0,current.volume-dt*.856);
                if (current.volume==0.) { current={}; note=Feedback::Drain; }
            }
            else if (current.mode==Mode::Resting)
            {
                current.settled=std::min(1.,current.settled+dt/Rest);
                if (current.settled>=1.)
                {
                    current.mode=Mode::Ready;
                    mask|=1<<i;
                    if (note==Feedback::None) note=Feedback::Locked;
                }
            }
        }
        if (!finished && ready() && tap==1) tap=0;
        return note;
    }
};
}

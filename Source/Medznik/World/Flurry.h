#pragma once
#include "Expedition.h"

namespace basin
{
// Analytical world-space paths. Sampling the same second at 30 Hz or 120 Hz
// gives the same position, including after a saved survey is resumed.
struct Flurry
{
    static constexpr int Count=3456;
    struct Seed
    {
        Point source;
        double level,drift,fall,radius,phase,priority;
    };
    struct Grain
    {
        Point at,velocity;
        double z=0,dz=0,width=0,length=0;
    };
    std::array<Seed,Count> seeds;
    Flurry();
    static bool covered(Point p,double z,const Hoist& carriage);
    static double strength(const Air& air,bool winter);
    static Grain trace(const Seed& seed,const Camera& eye,double seconds,bool snow);
};
}

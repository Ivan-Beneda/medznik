#include "Flurry.h"

namespace basin
{
namespace
{
double radical(int n,int base)
{
    double digit=1.,v=0;
    while (n>0)
    {
        digit/=base;
        v+=(n%base)*digit;
        n/=base;
    }
    return v;
}
// Reuse a distant particle only beyond the fading perimeter.
double cell(double point,double camera,double step)
{
    return point-step*std::floor((point-camera)/step+.5);
}
}

Flurry::Flurry()
{
    for (int i=0;i<Count;++i)
    {
        const int n=i+37;
        seeds[std::size_t(i)]={{22*radical(n,2),22*radical(n,3)},18*radical(n,5),
                              radical(n,7),radical(n,11),radical(n,13),
                              Circle*radical(n,17),radical(n,19)};
    }
}
bool Flurry::covered(Point p,double z,const Hoist& cage)
{
    // Hide the footprint beneath the eaves, not the view through the windows.
    if (p.x>=-137.94 && p.x<=-126.08 && std::abs(p.y-67)<4.68 && z<17.71) return true;
    if (p.x>=-126.08 && p.x<=-124.23 && std::abs(p.y-67)<3.15 && z<14.89) return true;
    if (std::abs(p.x-site::Shed.x)<2.57 && std::abs(p.y-site::Shed.y)<2.33) return true;
    if (std::abs(p.x-site::Outpost.x)<3.02 && std::abs(p.y-site::Outpost.y+1.83)<2.19) return true;
    if (std::abs(p.x-site::Hide.x)<1.86 && std::abs(p.y-site::Hide.y)<1.35) return true;
    return (p-cage.at).sq()<1.29*1.29 && z<cage.floor+2.67 && z>cage.floor-.18;
}
double Flurry::strength(const Air& air,bool winter)
{
    return winter?.35+.65*smooth(.28,.92,air.rain):smooth(.152,.69,air.rain);
}
Flurry::Grain Flurry::trace(const Seed& seed,const Camera& eye,double seconds,bool snow)
{
    const auto t=seconds;
    const auto a=t*.541+seed.phase;
    const auto b=t*.273+seed.phase*.41;
    const double roll=snow?.63:.163;
    const double speed=snow?.59+seed.fall*1.08:4.15+seed.fall*3.;
    const double drag=(.81+seed.drift*.81)*(snow?1.:1.38);
    const auto x=seed.source.x+drag*t+roll*std::sin(a);
    const auto y=seed.source.y-drag*.72*t+roll*std::cos(b);
    const auto z=seed.level-speed*t+roll*.41*std::sin(b);
    const Point place={cell(x,eye.at.x,22),cell(y,eye.at.y,22)};
    const auto height=cell(z,eye.z,18);
    const double line=(place-eye.at).sq()+(eye.z-height)*(eye.z-height);
    const double visibility=smooth(.82,3.8,line)*(1.-smooth(36.,80.,line));
    // Width and length include a short shutter integration for readability.
    const double width=(.66+.77*seed.radius)*visibility;
    const Point v={drag+roll*.541*std::cos(a),-drag*.72-roll*.273*std::sin(b)};
    return {place,v,height,-speed+roll*.41*.273*std::cos(b),
            width*(snow?.025:.0074),width*(snow?.033:speed*.022)};
}
}

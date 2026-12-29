#pragma once
#include "Land.h"

namespace basin
{
// The printed 480 x 380 m sheet surrounds a 476 x 340 m viewport. All
// operations use the same local axes as the field and the sighting model.
struct Chart
{
    Point origin;
    Point centre;
    double zoom,unit;
    static constexpr double HalfWidth=238.,HalfHeight=170.;
    static constexpr double PaperX=240.,PaperY=190.;
    Point plot(Point point) const { return centre+(point-origin)*unit; }
    Point field(Point paper) const { return origin+(paper-centre)/unit; }
    Point texture(Point paper) const
    {
        const auto v=field(paper);
        return {.5+.5*v.x/PaperX,.5+.5*v.y/PaperY};
    }
    Point extent() const { return {HalfWidth*unit/zoom,HalfHeight*unit/zoom}; }
    bool inside(Point paper,double margin=0) const
    {
        const auto t=paper-centre;
        return std::abs(t.x)<=extent().x-margin && std::abs(t.y)<=extent().y-margin;
    }
    // Clip a line already expressed in sheet coordinates to the current
    // window. This also handles long rays whose ends are both off the paper.
    bool clip(Point& a,Point& b) const
    {
        const auto direction=b-a,limit=extent();
        const auto start=a-centre;
        double first=0,last=1;
        auto slab=[&](double v,double step,double bound)
        {
            if (std::abs(step)<1.e-10) return std::abs(v)<=bound;
            const double x=(-bound-v)/step,y=(bound-v)/step;
            first=std::max(first,std::min(x,y));
            last=std::min(last,std::max(x,y));
            return first<=last;
        };
        if (!slab(start.x,direction.x,limit.x) || !slab(start.y,direction.y,limit.y)) return false;
        b=a+direction*last;
        a=a+direction*first;
        return (b-a).sq()>1.e-10;
    }
};
}

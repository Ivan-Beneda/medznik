#include "Sight.h"

namespace basin
{
Aim directionTo(Point from,double eye,Point target,double height)
{
    const Point d=target-from;
    return {d.bearing(),std::atan2(height-eye,d.length())/Degree};
}
double fieldOfView(double horizontal,int zoom)
{
    const double mag=magnification[std::size_t(clamp(zoom,0,3))];
    return 2*std::atan(std::tan(horizontal*Degree*.5)/mag)/Degree;
}
Observation Observation::stamped(Aim sight)
{
    return {int(std::lround(100*wrap(sight.bearing)))%36000,
            int(std::lround(100*clamp(sight.altitude,-89.,89.)))};
}

Crossing intersection(const std::array<Observation,StandCount>& notes)
{
    Crossing result;
    double xx=0,xy=0,yy=0,rx=0,ry=0;
    for (std::size_t i=0;i<notes.size();++i)
    {
        if (!notes[i].valid()) continue;
        const Point n=direction(notes[i].line().bearing).right();
        const double intercept=dot(n,stations[i]);
        xx+=n.x*n.x;
        xy+=n.x*n.y;
        yy+=n.y*n.y;
        rx+=n.x*intercept;
        ry+=n.y*intercept;
        ++result.count;
    }
    const double determinant=xx*yy-xy*xy;
    if (result.count<2 || determinant<.0064) return result;
    const Point fitted{(rx*yy-ry*xy)/determinant,(ry*xx-rx*xy)/determinant};
    double squares=0;
    for (std::size_t i=0;i<notes.size();++i)
    {
        if (!notes[i].valid()) continue;
        const auto w=direction(notes[i].line().bearing);
        const auto line=fitted-stations[i];
        if (dot(w,line)<=0) return result;
        const double d=cross(line,w);
        squares+=d*d;
    }
    result.residual=std::sqrt(squares/result.count);
    // A conservative search mark, not a statistical guarantee. The scale
    // grows with fan geometry and observed disagreement between three rays.
    result.radius=clamp((.97+result.residual)*std::sqrt((xx+yy)/determinant),.65,7.5);
    result.point=fitted;
    result.valid=std::abs(fitted.x)<230 && std::abs(fitted.y)<165;
    return result;
}

int Survey::total() const
{
    int count=0;
    for (auto& row:rows) for (auto& line:row) if (line.valid()) ++count;
    return count;
}

bool Survey::consistent(const Ground& land) const
{
    for (int target=0;target<SightCount;++target)
    {
        for (int i=0;i<StandCount;++i)
        {
            const auto o=rows[target][i];
            if (o.bearing==-1 && o.altitude==0) continue;
            if (!o.valid()) return false;
            const auto t=landmarks[target];
            const auto a=stations[i];
            const auto aim=directionTo(a,land.z(a)+Eye,t,land.z(t)+signals[target]);
            const double tolerance=std::atan2(vaneWidth[target]+.05,(t-a).length())/Degree+.01;
            if (std::abs(delta(aim.bearing,o.line().bearing))>tolerance ||
                std::abs(aim.altitude-o.line().altitude)>tolerance) return false;
        }
    }
    return true;
}

bool Survey::record(int station,int target,Aim sight)
{
    if (station<0 || station>=StandCount || target<0 || target>=SightCount) return false;
    auto& note=rows[target][station];
    const bool fresh=!note.valid();
    note=Observation::stamped(sight);
    return fresh;
}

SightHit Survey::trace(const Ground& land,Point at,double eye,Aim sight)
{
    SightHit best;
    const Point w=direction(sight.bearing);
    const double grade=std::tan(sight.altitude*Degree);
    for (int k=0;k<SightCount;++k)
    {
        const Point diff=landmarks[k]-at;
        const double forward=dot(diff,w);
        if (forward<2) continue;
        const double top=land.z(landmarks[k])+signals[k];
        // The signal consists of two crossed boards sharing one centre.
        // Intersect both physical planes. A dot-product cone alone would let
        // players shoot through the empty corners of the silhouette.
        for (int face=0;face<2;++face)
        {
            const double component=face ? w.y : w.x;
            if (std::abs(component)<1.e-6) continue;
            const double d=(face ? diff.y : diff.x)/component;
            if (d<2 || std::abs(d-forward)>3.5) continue;
            const Point offset=w*d-diff;
            const double horizontal=face ? offset.x : offset.y;
            const double vertical=eye+d*grade-top;
            const double miss=std::max(std::abs(horizontal)/vaneWidth[k],std::abs(vertical)/vaneHeight[k]);
            if (miss>=best.miss) continue;
            const bool inside=miss<=1 && land.visible(at,eye,at+w*d,top+vertical)>.03;
            best={k,inside,dot(offset,w.right()),vertical,miss};
        }
    }
    return best;
}
}

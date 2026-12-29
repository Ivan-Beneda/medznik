#include "Route.h"

namespace basin
{
namespace
{
struct Rect
{
    double x0,x1,y0,y1;
    constexpr bool contains(Point p,double radius=0) const
    {
        return p.x>=x0-radius && p.x<=x1+radius && p.y>=y0-radius && p.y<=y1+radius;
    }
};
constexpr Rect Interior{-137.40,-126.60,63,71};
constexpr Rect Porch{-126.60,-124.49,64.15,69.85};
constexpr Rect Pier{-92.62,-69.84,46.94,49.06};
constexpr Rect Bridge{-41.22,-20.78,114.45,117.55};
constexpr Rect Door{-126.78,-126.39,66.09,67.91};
constexpr Rect Solids[] = {
    // Hut walls, table, receiver, heater, bunks and storage chest.
    {-137.47,-137.23,62.94,71.06},{-137.42,-126.51,62.94,63.17},
    {-137.42,-126.51,70.83,71.06},{-126.76,-126.49,62.99,66.12},
    {-126.76,-126.49,67.88,71.01},{-134.04,-130.61,63.19,64.24},
    {-130.06,-128.21,63.18,64.19},{-136.74,-135.53,63.69,64.93},
    {-137.21,-135.96,66.26,70.63},{-133.64,-131.49,70.07,70.8},
    {-131.622,-129.458,70.337,70.827},
    {-126.61,-124.47,64.07,64.25},{-126.61,-124.47,69.75,69.93},
    // Shed is open to the south. The keeper's outpost faces the lake.
    {-151.34,-146.66,72.,73.33},{-151.34,-151.14,72.,76.},
    {-146.86,-146.66,72.,76.},{174.36,179.6,-109.4,-106.24},
    {176.04,177.94,-106.251,-105.607},
    // The machinery is behind the hand controls on both platforms.
    {-75.66,-70.34,124.87,129.15},{162.12,165.88,37.31,40.86},
    {-41.21,-20.79,114.38,114.61},{-41.21,-20.79,117.39,117.62},
    {-36.4,-29.2,109.18,114.39},
    {126.54,127.51,38.44,39.58},{-159.7,-156.45,-32.84,-31.25},
    {-73.78,-72.62,48.24,48.92},
    {-92.4,-70.05,46.88,47.04},{-92.4,-70.05,48.96,49.12}
};
inline bool occupied(Point p)
{
    for (const auto& boundary:Solids)
        if (boundary.contains(p,.245)) return true;
    for (const auto& post:wayposts)
    {
        const auto axis=direction(post.yaw+90.);
        const auto deltaTo=p-post.at;
        if (std::abs(dot(deltaTo,axis))<.798 && std::abs(cross(axis,deltaTo)-.074)<.326)
            return true;
    }
    for (auto v:{site::Cairn,site::Signal,site::Forgery,site::Marker,site::Ledge})
        if ((p-v).sq()<.49*.49) return true;
    return false;
}
}

bool Paths::indoors(Point p) { return Interior.contains(p); }
bool Paths::bridge(Point p) { return Bridge.contains(p); }
bool Paths::decking(Point p) { return Pier.contains(p)||Bridge.contains(p)||Porch.contains(p)||indoors(p); }
bool Paths::within(Point p) { return std::abs(p.x)<214 && p.y>-158 && p.y<156; }

double Paths::floor(Point p) const
{
    if (Interior.contains(p) || Porch.contains(p)) return 11.46;
    if (Bridge.contains(p)) return 2.67;
    if (Pier.contains(p)) return 1.29;
    return field.z(p);
}

Obstruction Paths::canStand(Point p,Passage access) const
{
    if (!within(p)) return Obstruction::Boundary;
    if (!access.open && Door.contains(p,.24)) return Obstruction::Door;
    if (occupied(p)||props.contact(p,.275)) return Obstruction::Obstacle;
    if (decking(p)) return Obstruction::Free;
    if (field.water(p)) return Obstruction::Water;
    const double limit=access.spikes ? 1.44 : .86;
    if (field.path(p)<.29 && field.slope(p,.39).sq()>limit*limit) return Obstruction::Slope;
    return Obstruction::Free;
}

Obstruction Paths::segment(Point a,Point b,Passage access) const
{
    const int count=std::max(1,int(std::ceil((b-a).length()/.124)));
    double previous=floor(a);
    for (int i=1;i<=count;++i)
    {
        const Point q=a+(b-a)*(double(i)/count);
        const auto status=canStand(q,access);
        if (status!=Obstruction::Free) return status;
        const double level=floor(q);
        if (std::abs(level-previous)>(access.spikes ? .37 : .288)) return Obstruction::Slope;
        previous=level;
    }
    return Obstruction::Free;
}

Motion Paths::move(Point p,Point travel,Passage access) const
{
    Motion result{p,Obstruction::Free,0};
    const int n=std::max(1,int(std::ceil(travel.length()/.12)));
    const Point step=travel/double(n);
    auto attempt = [&](Point v)
    {
        if (v.sq()<1.e-12) return false;
        const Point q=result.at+v;
        const auto status=segment(result.at,q,access);
        if (status!=Obstruction::Free)
        {
            if (result.reason==Obstruction::Free) result.reason=status;
            return false;
        }
        result.at=q;
        result.distance+=v.length();
        return true;
    };
    for (int i=0;i<n;++i)
    {
        if (attempt(step)) continue;
        // Keep contact tangent to round boulders and trunks. Resolve a
        // centre hit consistently instead of grinding into a bounding box.
        Point normal{};
        if (!occupied(result.at+step) && props.contact(result.at+step,.275,&normal))
        {
            const Point tangent=normal.right();
            const double weight=dot(step.unit(),tangent);
            const double pace=.44+.56*std::abs(weight);
            const Point aside=tangent*(step.length()*pace*(weight<0 ? -1. : 1.));
            if (attempt(aside)) continue;
            if (std::abs(weight)<.18 && attempt(aside*(-1.))) continue;
        }
        const bool horizontal=std::abs(step.x)>std::abs(step.y);
        const Point first{horizontal ? step.x : 0,horizontal ? 0 : step.y};
        if (!attempt(first)) attempt(step-first);
    }
    return result;
}

Stop Paths::nearby(Point p,double bearing,Passage access,bool uncover) const
{
    const auto look=direction(bearing);
    Stop candidate=Stop::None;
    double best=1.e6;
    for (std::size_t i=1;i<places.size();++i)
    {
        const auto k=Stop(i);
        const auto& item=places[i];
        if ((k==Stop::Motor || k==Stop::East) && p.y>item.at.y+.08) continue;
        if (k==Stop::Stone && !uncover) continue;
        if (k==Stop::Entrance && access.open) continue;
        if (Paths::indoors(p)!=Paths::indoors(item.at) && k!=Stop::Entrance) continue;
        const Point vec=item.at-p;
        const double length=vec.length();
        if (length>item.reach) continue;
        const double alignment=length<.1 ? 1 : dot(vec,look)/length;
        if (tripod(k)<0 && length>1.17 && alignment<-.12) continue;
        const double merit=length-.46*alignment;
        if (merit<best) { best=merit; candidate=k; }
    }
    return candidate;
}
}

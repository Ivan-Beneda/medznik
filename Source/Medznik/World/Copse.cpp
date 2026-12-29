#include "Land.h"

namespace basin
{
namespace
{
// Two populations share a wind exposure and a wetness field. Grouping by
// species and elevation leaves the survey lanes open without regular rows.
double shelter(Point p)
{
    return .38*std::sin(p.x*.056+p.y*.037)+.34*std::cos(p.y*.079-p.x*.035)
         + .17*std::sin(p.x*.139-p.y*.17)+.11*std::sin(p.x*.277+p.y*.221);
}
double autumn(Point p)
{
    return .58+.25*std::sin(.042*p.x-.074*p.y)+.22*std::cos(.122*p.x+.015*p.y);
}
}

void Scenery::copse(const Ground& land)
{
    using K=Species;
    Random gen{1150728};
    auto append = [&](K kind,Instance item)
    {
        groups[std::size_t(kind)].push_back(item);
    };
    auto tree = [&](Point p,bool close,bool larch,double scale)
    {
        const double h=land.z(p);
        if (h<1.38 || h>124 || land.water(p)) return;
        const double lean=land.slope(p,1.4).sq();
        if (lean>.34 || (lean>.19 && !larch)) return;
        if (protectedArea(p,3.55*scale,true) || nearTrail(land,p,1.18*scale)
            || blocked(p,1.77*scale)) return;
        K kind=K::LarchSlope;
        if (close)
        {
            if (larch) kind=gen.unit()<.52 ? K::LarchA : K::LarchB;
            else kind=gen.unit()<.39 ? K::SpruceA : K::SpruceB;
        }
        else if (!larch) kind=K::SpruceSlope;
        const double yaw=gen.range(0,360);
        const double pitch=gen.range(-3,3);
        const double roll=gen.range(-3,3);
        const double factor=gen.range(.89,1.19);
        append(kind,{p,h-.048*scale,yaw,pitch,roll,scale,scale,scale*factor});
        addWall(p,(kind==K::LarchA ? .218 : .167)*scale);
    };
    // Small recognisable groups frame the descent and the forecourt.
    for (auto p:std::array<Point,11>{{
        {-160,86},{-163,83},{-142,104},{-134,95},{-116,83},{-124,50},
        {-104,71},{-101,20},{-86,116},{57,121},{-31,-129}
    }}) tree(p,true,true,gen.range(.91,1.21));
    for (int i=0;i<17500;++i)
    {
        const bool near=i<4700;
        const Point p=gen.square(near ? 229 : 601);
        const double d=std::max(std::abs(p.x),std::abs(p.y));
        if (!near && d<223) continue;
        const double h=land.z(p);
        if (h<1.4 || h>119) continue;
        const double forest=shelter(p);
        const double margin=(near?.12:.08) + .38*smooth(38,99,h)
                            + .22*(1-smooth(5,16,h)) + (p.x>70 ? .09 : 0);
        if (forest<margin && gen.unit()>(near?.043:.064)) continue;
        const double red=autumn(p);
        const bool larch=gen.unit()<red*.87;
        const double scale=gen.range(.65,1.16)*(1-.29*smooth(51,122,h));
        tree(p,near,larch,scale);
    }
    // Wind and snow leave broken fingers of small spruce along the far
    // shoulders. A separate seed keeps the walkable area and sight lines
    // exactly as before. No trunk here adds collision in the survey area.
    Random ribbon{344991};
    for (int i=0;i<1260;++i)
    {
        const Point seed=ribbon.square(675);
        const double radius=std::max(std::abs(seed.x),std::abs(seed.y));
        if (radius<243 || radius>651) continue;
        const double mid=land.z(seed);
        const Point uphill=land.slope(seed,8.);
        const double cap=141.+39.*std::sin(seed.y*.019+seed.x*.007)+22.*shelter(seed);
        if (mid<1.6 || mid>cap || uphill.sq()>.37) continue;
        const double shade=shelter(seed);
        if (shade<-.13 && ribbon.unit()>.12) continue;
        const auto across=uphill.sq()<.0001 ?
            direction(ribbon.range(0.,360.)):uphill.unit().right();
        const double colour=clamp(autumn(seed)*.62+shade*.23,.051,.77);
        const int cluster=6+int(21*ribbon.unit());
        const double extent=ribbon.range(14.,42.);
        const double breadth=ribbon.range(5.,22.);
        for (int j=0;j<cluster;++j)
        {
            const double arc=ribbon.range(-1.,1.);
            const auto p=seed+across*(arc*extent)+across.right()*((arc*arc-.47+ribbon.range(-1.,1.))*breadth);
            const double edge=std::max(std::abs(p.x),std::abs(p.y));
            if (edge<246 || edge>701) continue;
            const double high=land.z(p);
            if (high<1.4 || high>cap+18 || land.slope(p,1.8).sq()>.48) continue;
            const auto species=ribbon.unit()<colour ? K::LarchSlope : K::SpruceSlope;
            const double size=ribbon.range(.75,1.33)*(1.-.41*smooth(38,cap+15,high));
            const double tilt=ribbon.range(-4,4);
            append(species,{p,high-.155*size,ribbon.range(0,360),tilt,ribbon.range(-4.,4.),
                            size,size,size*ribbon.range(.95,1.32)});
        }
    }
    for (int i=0;i<16300;++i)
    {
        const bool near=i<7200;
        const Point p=gen.square(near ? 218 : 468);
        const double d=std::max(std::abs(p.x),std::abs(p.y));
        if (!near && d<210) continue;
        const double h=land.z(p);
        const double quality=shelter(p+Point{-7,3});
        if (h<.97 || h>148 || land.water(p) || (quality<.06 && gen.unit()>.15)) continue;
        if (land.slope(p,1.28).sq()>.51 || blocked(p,.34)) continue;
        const double s=gen.range(.61,1.42);
        if (protectedArea(p,1.27*s,false) || nearTrail(land,p,1.12*s)) continue;
        const K kind=near ? (gen.unit()<.53 ? K::MugoA : K::MugoB) : K::MugoSlope;
        const double yaw=gen.range(0,360);
        const double pitch=gen.range(-7,7),roll=gen.range(-7,7);
        const double stretch=gen.range(.73,1.26);
        append(kind,{p,h-.115*s,yaw,pitch,roll,s,s*stretch,s*.87});
    }
    // Grass clumps use a separate stream so larger trees remain in place if
    // a low preset reduces the draw distance of just this last layer.
    Random seed{72811};
    for (int i=0;i<82400;++i)
    {
        const Point p{seed.range(-210,211),seed.range(-157,156)};
        const double h=land.z(p);
        if (h<.21 || h>52 || land.path(p)>.56 || land.water(p)) continue;
        if (land.slope(p).sq()>.31 || protectedArea(p,.08,false)) continue;
        const double chance=seed.unit();
        if (chance>.53+.38*shelter(p+Point{22,33})) continue;
        const int n=2+int(seed.unit()*5);
        for (int k=0;k<n;++k)
        {
            const Point q=p+seed.square(.81);
            if (land.path(q)>.51 || land.water(q)) continue;
            const double yaw=seed.range(-180,180),s=seed.range(.43,1.25);
            const double w=seed.range(1.05,1.73);
            append(K::Sedge,{q,land.z(q)-.012,yaw,0,0,s*w,s*w,s});
        }
    }
}
}

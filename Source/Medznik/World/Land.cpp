#include "Land.h"

namespace basin
{
namespace
{
constexpr int Detailed=1025, Margin=721;
bool decode(Data input,std::vector<std::int16_t>& field,int span)
{
    const auto n=std::size_t(span)*span;
    if (!input.first || input.count!=n*2) return false;
    field.resize(n);
    for (std::size_t i=0;i<n;++i)
    {
        const int word = input.first[2*i]+int(input.first[2*i+1])*256;
        field[i]=static_cast<std::int16_t>(word<32768 ? word : word-65536);
    }
    return true;
}
}

bool Ground::load(Data elevation,Data paint,Data shoulder)
{
    if (!paint.first || paint.count!=2*Detailed*Detailed) return false;
    if (!decode(elevation,height,Detailed) || !decode(shoulder,outer,Margin)) return false;
    surfaces.assign(paint.first,paint.first+paint.count);
    return ready();
}

double Ground::lookup(const std::vector<std::int16_t>& data,Point p,int count,double scale,double units)
{
    const double x=clamp(p.x*scale+(count-1)*.5,0.,count-1.000001);
    const double y=clamp(p.y*scale+(count-1)*.5,0.,count-1.000001);
    const int i=int(x),j=int(y),nw=j*count+i;
    const double u=x-i,v=y-j;
    // NW--SE cut, identical to the indexed landscape. A bilinear patch
    // would disagree with a tripod touching the steep side of a triangle.
    return (u>v
        ? data[nw]*(1-u)+data[nw+1]*(u-v)+data[nw+count+1]*v
        : data[nw]*(1-v)+data[nw+count]*(v-u)+data[nw+count+1]*u) * units;
}

std::size_t Ground::sample(Point p)
{
    const int i=clamp(int(512.5+p.x*2),0,Detailed-1);
    const int j=clamp(int(512.5+p.y*2),0,Detailed-1);
    return std::size_t(j*Detailed+i)*2;
}

double Ground::z(Point p) const
{
    if (height.empty() || outer.empty()) return 0.;
    if (std::abs(p.x)>256 || std::abs(p.y)>256)
        return lookup(outer,p,Margin,.5,.1);
    return lookup(height,p,Detailed,2,.01);
}
double Ground::path(Point p) const
{
    if (surfaces.empty() || std::abs(p.x)>256 || std::abs(p.y)>256) return 0;
    return surfaces[sample(p)]/255.;
}
int Ground::water(Point p) const
{
    if (surfaces.empty() || std::abs(p.x)>256 || std::abs(p.y)>256) return 0;
    return surfaces[sample(p)+1];
}
Point Ground::slope(Point p,double radius) const
{
    const Point dx{radius,0},dy{0,radius};
    return {(z(p+dx)-z(p-dx))/(2*radius),(z(p+dy)-z(p-dy))/(2*radius)};
}
double Ground::visible(Point a,double eye,Point b,double top) const
{
    const int pieces=std::max(2,int(std::ceil((b-a).length()*4)));
    double minimum=1.e6;
    for (int i=1;i<pieces;++i)
    {
        const double u=double(i)/pieces;
        minimum=std::min(minimum,eye+(top-eye)*u-z(a+(b-a)*u));
    }
    return minimum;
}

int Scenery::cell(double axis)
{
    return clamp(int(std::floor(axis/Width))+Side/2,0,Side-1);
}
void Scenery::addWall(Point p,double r,double low)
{
    if (std::abs(p.x)>245 || std::abs(p.y)>245) return;
    const auto lo=Point{p.x-r,p.y-r},hi=Point{p.x+r,p.y+r};
    for (int j=cell(lo.y);j<=cell(hi.y);++j)
        for (int i=cell(lo.x);i<=cell(hi.x);++i)
            walls[j*Side+i].push_back({p,r,low});
}
double Scenery::underfoot(Point p) const
{
    double rise=0;
    for (const auto& wall:walls[cell(p.y)*Side+cell(p.x)])
    {
        if (wall.stepHeight<=0) continue;
        const double t=(p-wall.p).sq()/(wall.radius*wall.radius);
        if (t<1.) rise=std::max(rise,wall.stepHeight*(1.-smooth(.03,1.,t)));
    }
    return rise;
}

bool Scenery::obstacle(Point p,double radius,bool walking,Point* normal) const
{
    for (int j=cell(p.y-radius);j<=cell(p.y+radius);++j)
    {
        for (int i=cell(p.x-radius);i<=cell(p.x+radius);++i)
        {
            for (const auto& wall:walls[j*Side+i])
            {
                const double r=wall.radius+radius;
                if ((p-wall.p).sq()>=r*r || (walking && wall.stepHeight>0)) continue;
                if (normal) *normal=(p-wall.p).unit();
                return true;
            }
        }
    }
    return false;
}

bool Scenery::nearTrail(const Ground& land,Point p,double r) const
{
    if (std::abs(p.x)>224+r || std::abs(p.y)>167+r) return false;
    if (land.path(p)>.025) return true;
    const double edge=r+.55;
    for (double d=.74;d<=edge+.29;d+=.68)
    {
        for (int i=0;i<8;++i)
            if (land.path(p+direction(i*45.)*std::min(d,edge))>.048) return true;
    }
    return false;
}

bool Scenery::protectedArea(Point p,double r,bool tall) const
{
    using namespace site;
    if (std::abs(p.x)>224+r || std::abs(p.y)>167+r) return false;
    const auto clear = [&](Point q,double width)
    {
        return (q-p).sq()<(width+r)*(width+r);
    };
    if (clear(Lodge,8.35) || clear(Forecourt,3.15) || clear(Shed,4.35) || clear(FirstView,3.15)
        || clear(Drive,7.5) || clear(Intake,4.7) || clear(Trestle,6.8) || clear(Spring,4.2)
        || clear(Marker,2.4) || clear(Forgery,2.9) || clear(Signal,3.4) || clear(Outpost,5.3)
        || clear(Cairn,3.) || clear(Hide,4.2) || clear(Clearing,2.8) || clear(Ledge,2.8) || clear(Scree,3.8))
        return true;
    if (separation(p,Pier,pierEnd)<r+2.25 || separation(p,westEnd,eastEnd)<r+2.7) return true;
    for (std::size_t k=0;k<pastures.size();++k)
    {
        if (clear(pastures[k],4.84) || clear(overlooks[k],1.18)) return true;
        if (tall && separation(p,overlooks[k],pastures[k])<r+1.89) return true;
    }
    if (tall && (separation(p,FirstView,Lodge)<r+6.6 || separation(p,Drive,Trestle)<r+3.4)) return true;
    for (auto q:stations)
    {
        if (clear(q,3.7)) return true;
        if (tall) for (auto target:landmarks)
            if (separation(p,q,target)<r+1.24) return true;
    }
    return false;
}

void Scenery::populate(const Ground& land)
{
    for (auto& b:walls) b.clear();
    for (auto& g:groups) g.clear();
    if (!land.ready()) return;
    auto put = [&](Species kind,Instance item)
    {
        groups[std::size_t(kind)].push_back(item);
    };
    Random gen{5268137};
    using K=Species;
    // Long split faces and talus below the steep lips of the basin.
    for (int i=0;i<4200;++i)
    {
        const bool remote=i<2000;
        const Point p=gen.square(remote ? 655 : 263);
        const double h=land.z(p);
        if (h<(remote ? 55 : 23)) continue;
        const Point uphill=land.slope(p,6);
        const double fracture=.47*std::sin(p.x*.027+p.y*.038)
                             +.33*std::sin(p.y*.079-p.x*.036)
                             +.19*std::cos(p.y*.036-p.x*.088);
        if (uphill.sq()<.15 || (fracture<-.03 && i%10)) continue;
        const double s=gen.range(.67,1.52);
        K kind;
        double rad;
        if (remote)
        {
            kind=(i%5==1) ? K::Needle : (i%2) ? K::Rampart : K::Curtain;
            rad=kind==K::Needle ? 4.1 : kind==K::Rampart ? 8.3 : 12.4;
        }
        else
        {
            kind=(i%6==1) ? K::Needle : K::Bastion;
            rad=kind==K::Needle ? 4.1 : 3.8;
        }
        const double extent=rad*s;
        if (blocked(p,extent*.62) || protectedArea(p,extent,true) || nearTrail(land,p,extent)) continue;
        const double yaw=uphill.bearing()+gen.range(-34,29);
        const double roll=gen.range(-18,17)+fracture*13;
        const double pitch=gen.range(-13,13)-9;
        const double depth=gen.range(.76,1.64);
        const double high=gen.range(.63,1.2);
        put(kind,{p,h-extent*.49,yaw,pitch,roll,s*1.12,s*depth,s*high});
        addWall(p,extent*.84);
    }
    // Clusters break the repeating outline of the surveyed waterline.
    for (int i=0;i<5500;++i)
    {
        const Point p=gen.square(i<2300 ? 126 : 242);
        const double h=land.z(p);
        if (h<-.79 || (land.water(p) && h<-.46)) continue;
        const auto slope=land.slope(p);
        const double band=.48*std::sin(p.x*.081+p.y*.112)+.39*std::cos(p.y*.193-p.x*.085);
        if (h>1.8 && slope.sq()<.18 && band<.24 && i%10) continue;
        const auto kind=K(i%4);
        const double s=gen.range(.49,1.5)*(h>22 ? 1.45 : .94);
        const double rad=std::array<double,4>{.77,.57,1.16,1.27}[i%4]*s;
        if (blocked(p,rad*.48) || protectedArea(p,rad,s>.80) || nearTrail(land,p,rad)) continue;
        const double yaw=gen.range(0,360);
        const auto dir=direction(yaw+90);
        const double pitch=clamp(dot(dir,slope)*36.,-24.,24.)+gen.range(-7,7);
        const double roll=clamp(-dot(dir.right(),slope)*29.,-23.,23.)+gen.range(-7,7);
        const double width=gen.range(.73,1.28);
        const double height=gen.range(.76,1.16);
        put(kind,{p,h-rad*.185,yaw,pitch,roll,s,s*width,s*height});
        if (rad>.45)
        {
            // Height of the authored upper face after burial. A low plate
            // under the boot still occupies space for trees and other stones.
            const double top=kind==K::Knuckle?.425:kind==K::Plate?.549:2.;
            const double rise=top*s*height-rad*.185;
            const bool low=rise<=.34 && std::abs(pitch)+std::abs(roll)<32.;
            addWall(p,rad*.76,low ? std::max(.04,rise) : 0.);
        }
    }
    for (int i=0;i<27000;++i)
    {
        const Point p=gen.square(i<11000 ? 128 : 216);
        const double h=land.z(p);
        if (h<-.35 || h>62 || land.path(p)>.35 || protectedArea(p,.12,false)) continue;
        const double chance=gen.unit();
        if (h>1.35 && chance>.21 && land.slope(p).sq()<.14) continue;
        const auto kind=(i%5==0) ? K::Scree : (i%2 ? K::Shingle : K::Cobble);
        const double s=gen.range(.48,1.54);
        const double yaw=gen.range(-180,180),pitch=gen.range(-11,11),roll=gen.range(-16,16);
        put(kind,{p,h-.034*s,yaw,pitch,roll,s,s*.84,s*.92});
    }
    copse(land);
}
std::size_t Scenery::count() const
{
    std::size_t n=0;
    for (auto& g:groups) n+=g.size();
    return n;
}
}

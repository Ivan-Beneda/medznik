#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

// The survey and motion model use metres and clockwise degrees from north.
// Only the renderer converts to centimetres and Unreal yaw.
namespace basin
{
constexpr double Circle = 6.2831853071795864769;
constexpr double Degree = Circle/360.;
template<class T> constexpr T clamp(T x,T a,T b) { return x<a ? a : x>b ? b : x; }
inline double saturate(double a) { return clamp(a,0.,1.); }
inline double smooth(double edge0,double edge1,double value)
{
    const double t = saturate((value-edge0)/(edge1-edge0));
    return t*t*(3-2*t);
}
inline double wrap(double degrees)
{
    return degrees - 360*std::floor(degrees/360.);
}
inline double delta(double desired, double current) { return wrap(desired-current+180.)-180.; }

struct Point
{
    double x=0, y=0;
    constexpr Point operator+(Point b) const { return {x+b.x,y+b.y}; }
    constexpr Point operator-(Point b) const { return {x-b.x,y-b.y}; }
    constexpr Point operator*(double k) const { return {x*k,y*k}; }
    constexpr Point operator/(double k) const { return {x/k,y/k}; }
    constexpr Point right() const { return {-y,x}; }
    constexpr double sq() const { return x*x+y*y; }
    double length() const { return std::sqrt(sq()); }
    Point unit() const { const double d=length(); return d>1.e-9 ? *this/d : Point{}; }
    double bearing() const { return wrap(std::atan2(x,-y)/Degree); }
};
inline Point direction(double bearing)
{
    const double r=bearing*Degree;
    return {std::sin(r),-std::cos(r)};
}
constexpr double dot(Point a,Point b) { return a.x*b.x+a.y*b.y; }
constexpr double cross(Point a,Point b) { return a.x*b.y-a.y*b.x; }
inline double separation(Point p,Point a,Point b)
{
    const Point u=b-a;
    const double t = u.sq()>1.e-9 ? saturate(dot(p-a,u)/u.sq()) : 0.;
    return (p-a-u*t).length();
}
namespace site
{
#define PLACE(Name, E, S) inline constexpr Point Name{ E, S };
#include "Places.inc"
#undef PLACE
}
inline constexpr std::array<Point,3> stations{site::A,site::B,site::C};
inline constexpr std::array<Point,4> landmarks{site::Signal,site::Drive,site::Trestle,site::Cairn};
inline constexpr std::array<double,4> signals{5.35,10.6,11.4,3.65};
inline constexpr std::array<Point,2> pastures{{{-97.8,-78.12},{-100.2,-125.9}}};
inline constexpr std::array<Point,2> overlooks{{{-85.8,-87.1},{-111.2,-117.9}}};
inline constexpr Point pierEnd{-70,48};
inline constexpr Point westEnd{-41,116},eastEnd{-21,116};

struct Data
{
    const std::uint8_t* first=nullptr;
    std::size_t count=0;
};

class Ground
{
    std::vector<std::int16_t> height, outer;
    std::vector<std::uint8_t> surfaces;
    static double lookup(const std::vector<std::int16_t>& data,Point p,int count,double scale,double units);
    static std::size_t sample(Point p);
public:
    bool load(Data elevation,Data paint,Data shoulder);
    bool ready() const { return !height.empty() && !surfaces.empty() && !outer.empty(); }
    double z(Point p) const;
    double path(Point p) const;
    int water(Point p) const;
    Point slope(Point p,double radius=.51) const;
    double visible(Point a,double eye,Point b,double top) const;
};

struct Random
{
    std::uint32_t state;
    std::uint32_t next()
    {
        state = state*1664525u+1013904223u;
        return state;
    }
    double unit() { return double(next()>>8)/16777216.; }
    double range(double low,double high) { return low+(high-low)*unit(); }
    Point square(double a)
    {
        const double x=range(-a,a);
        return {x,range(-a,a)};
    }
};

enum class Species : std::uint8_t
{
    Talon,Knuckle,Chisel,Plate,Bastion,Rampart,Needle,Curtain,Shingle,Scree,Cobble,
    LarchA,LarchB,SpruceA,SpruceB,LarchSlope,SpruceSlope,MugoA,MugoB,MugoSlope,Sedge,
    Count
};
struct Plant
{
    const char* name;
    int range;
    bool shadows;
};
inline constexpr std::array<Plant,std::size_t(Species::Count)> plants{{
    {"Talon",500,true},{"Knuckle",380,true},{"Chisel",590,true},{"Plate",410,true},
    {"Bastion",1350,true},{"Rampart",1500,true},{"Needle",1500,true},{"Curtain",1660,true},
    {"Shingle",88,false},{"Scree",126,true},{"Cobble",48,false},
    {"LarchA",654,true},{"LarchB",519,true},{"SpruceA",588,true},{"SpruceB",494,true},
    {"LarchSlope",1170,true},{"SpruceSlope",1050,true},
    {"MugoA",276,true},{"MugoB",207,true},{"MugoSlope",590,true},{"Sedge",74,false}
}};
struct Instance
{
    Point p;
    double z, yaw, pitch, roll, sx, sy, sz;
};

struct Barrier
{
    Point p;
    double radius;
    double stepHeight=0; // zero denotes a solid, high obstacle
};

class Scenery
{
    static constexpr int Side=64, Width=8;
    static int cell(double axis);
    std::array<std::vector<Barrier>,Side*Side> walls;
    void addWall(Point p,double r,double low=0);
    bool obstacle(Point p,double radius,bool walking,Point* normal) const;
    void copse(const Ground& land);
public:
    std::array<std::vector<Instance>,std::size_t(Species::Count)> groups;
    bool blocked(Point p,double radius=.31) const { return obstacle(p,radius,false,nullptr); }
    bool contact(Point p,double radius,Point* normal=nullptr) const { return obstacle(p,radius,true,normal); }
    double underfoot(Point p) const;
    bool nearTrail(const Ground& land,Point p,double r) const;
    bool protectedArea(Point p,double r,bool tall) const;
    void populate(const Ground& land);
    std::size_t count() const;
};
}

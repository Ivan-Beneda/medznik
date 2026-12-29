#pragma once
#include "Sight.h"

namespace basin
{
enum class Stop : std::uint8_t
{
    None, Entrance, Case, Phone, Stove, Store, A,B,C, Valve, Motor, East,
    Pump, Stone, Stake, Archive, Blind, Cairn, Lens, Slip, Tracks, Count
};
struct StopInfo
{
    Point at;
    double reach;
    Point approach;
};
inline constexpr std::array<StopInfo,std::size_t(Stop::Count)> places{{
    {{0,0},0,{0,0}},
    {{-126.60,67},2.12,{-125.2,67}},
    {{-132.08,64.04},2.18,{-132.08,65.48}},
    {{-129.14,64.03},1.95,{-129.14,65.22}},
    {{-136.05,64.31},2.07,{-134.88,65.44}},
    {{-149,73.13},2.04,{-149,74.62}},
    {site::A,1.94,site::A},
    {site::B,1.94,site::B},
    {site::C,1.94,site::C},
    {{-37,114.69},2.15,site::Intake},
    {{-73,124.82},2.24,{-73,123.51}},
    {{164,37.24},2.19,{164,35.94}},
    {{127,39},2.73,{125.64,39}},
    {site::Marker,2.25,{139.21,-60.26}},
    {site::Forgery,2.70,{165.74,-59}},
    {{177,-106.50},2.18,{177,-105}},
    {site::Hide,2.22,{-157.18,-29.65}},
    {site::Cairn,2.11,{63,-121.4}},
    {site::Ledge,2.57,{-103.17,-130.91}},
    {{-73.2,48.32},2.01,{-74.23,48}},
    {{-129.34,66.467},1.66,{-130.522,66.97}}
}};
inline constexpr const StopInfo& info(Stop k) { return places[std::size_t(k)]; }
inline constexpr Point cablePoint(double t) { return site::Drive+(site::Trestle-site::Drive)*t; }
inline constexpr double cableLevel(double t) { return 11.34+(37.66-11.34)*t-13.6*t*(1-t); }
inline constexpr int tripod(Stop s)
{
    return s==Stop::A ? 0 : s==Stop::B ? 1 : s==Stop::C ? 2 : -1;
}

struct Waypost { Point at; double yaw; const char* mesh; };
inline constexpr Waypost wayposts[]={
    {{-139.41,83.146},-22.,"TrailHut"},
    {{-120.721,65.615},90.,"TrailA"},
    {{-120.721,69.072},90.,"TrailB"},
    {{-107.526,24.132},-90.,"TrailC"},
    {{-84.28,122.577},171.,"TrailMill"},
    {{124.171,36.064},-90.,"TrailPeak"}
};

struct Passage
{
    bool open=false,spikes=false;
};
enum class Obstruction : std::uint8_t { Free,Boundary,Water,Slope,Door,Obstacle };
struct Motion
{
    Point at{};
    Obstruction reason=Obstruction::Free;
    double distance=0;
};
class Paths
{
    const Ground& field;
    const Scenery& props;
public:
    Paths(const Ground& land,const Scenery& scenery) : field(land),props(scenery) {}
    static bool indoors(Point p);
    static bool decking(Point p);
    static bool bridge(Point p);
    static bool within(Point p);
    double floor(Point p) const;
    double underfoot(Point p) const { return decking(p)?0.:props.underfoot(p); }
    Obstruction canStand(Point p,Passage access) const;
    Obstruction segment(Point a,Point b,Passage access) const;
    Motion move(Point p,Point travel,Passage access) const;
    Stop nearby(Point p,double bearing,Passage access,bool uncover) const;
};
}

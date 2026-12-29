#pragma once
#include "Land.h"

namespace basin
{
constexpr int SightCount=4, StandCount=3;
constexpr double Eye=1.59;
enum class Beacon : std::uint8_t { Signal, Drive, Trestle, Cairn };
inline constexpr std::array<double,SightCount> vaneWidth{1.22,1.08,1.20,.95};
inline constexpr std::array<double,SightCount> vaneHeight{.72,.61,.69,.59};
inline constexpr std::array<double,4> magnification{1,6,12,18};
inline constexpr Point summerOffset{14,14},winterOffset{76,61};

struct Aim
{
    double bearing=0,altitude=0;
};
Aim directionTo(Point from,double eye,Point target,double height);
double fieldOfView(double horizontal,int zoom);

struct Observation
{
    // One division of the stamped field card is a hundredth of a degree.
    int bearing=-1,altitude=0;
    bool valid() const { return bearing>=0 && bearing<36000 && altitude>=-8900 && altitude<=8900; }
    Aim line() const { return {bearing*.01,altitude*.01}; }
    static Observation stamped(Aim sight);
};

struct Crossing
{
    bool valid=false;
    int count=0;
    Point point{};
    double radius=0;
    double residual=0;
};
struct SightHit
{
    int target=-1;
    bool through=false;
    double east=0,up=0;
    double miss=1.e6;
};

// Only the player's recorded directions are used to reconstruct a point.
// No target coordinates enter the least-squares intersection.
Crossing intersection(const std::array<Observation,StandCount>& notes);
struct Survey
{
    std::array<std::array<Observation,StandCount>,SightCount> rows{};
    Crossing fix(Beacon target) const { return intersection(rows[std::size_t(target)]); }
    int total() const;
    bool consistent(const Ground& land) const;
    bool record(int station,int target,Aim sight);
    static SightHit trace(const Ground& land,Point at,double eye,Aim sight);
};
}

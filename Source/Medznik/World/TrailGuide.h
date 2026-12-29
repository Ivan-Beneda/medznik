#pragma once
#include "Route.h"

namespace basin
{
// Supply the optional verbal trail hint and the accessibility rehearsal from
// the same terrain checks as actual steps. This never updates player position.
class TrailGuide
{
    const Paths& route;
    const Ground& field;
    Passage permission{};
    struct Patch { std::int8_t ground=-1; std::uint8_t path=0; };
    std::vector<Patch> samples;
public:
    TrailGuide(const Paths& paths,const Ground& land):route(paths),field(land){}
    std::vector<Point> trace(Point start,Point end,Passage access);
    void reset() { samples.clear(); }
};
}

#include "TrailGuide.h"
#include <queue>

namespace basin
{
namespace
{
constexpr int Cols=573, Rows=425;
constexpr double Interval=.75;
Point cellCenter(int k) { return {(k%Cols-286)*Interval,(k/Cols-212)*Interval}; }
int indexOf(Point p)
{
    const int x=clamp(int(std::lround(p.x/Interval))+286,0,Cols-1);
    const int y=clamp(int(std::lround(p.y/Interval))+212,0,Rows-1);
    return x+y*Cols;
}
struct Record { int parent=-1; double score=1.e7; };
struct Work
{
    int node=0;
    double estimate=0;
    bool operator<(const Work& r) const
    {
        if (estimate==r.estimate) return node>r.node;
        return estimate>r.estimate;
    }
};
}

std::vector<Point> TrailGuide::trace(Point start,Point end,Passage access)
{
    if (!Paths::within(start)||!Paths::within(end)) return {};
    if (route.canStand(end,access)!=Obstruction::Free) return {};
    if (samples.empty() || access.open!=permission.open || access.spikes!=permission.spikes)
    {
        permission=access;
        samples.assign(Cols*Rows,Patch{});
    }
    auto freeAt = [&](int k)
    {
        auto& m=samples[std::size_t(k)];
        if (m.ground<0)
        {
            const Point p=cellCenter(k);
            m.ground=route.canStand(p,access)==Obstruction::Free ? 1 : 0;
            m.path=std::uint8_t((Paths::decking(p) ? 1. : field.path(p))*255);
        }
        return m.ground!=0;
    };
    std::priority_queue<Work> waiting;
    std::vector<Record> records(Cols*Rows);
    std::vector<std::uint8_t> closed(Cols*Rows,0);
    const int origin=indexOf(start);
    for (int y=-1;y<=1;++y) for (int x=-1;x<=1;++x)
    {
        const int node=origin+y*Cols+x;
        if (node<0 || node>=Cols*Rows || !freeAt(node)) continue;
        const Point c=cellCenter(node);
        if ((c-start).length()>1.62 || route.segment(start,c,access)!=Obstruction::Free) continue;
        const double cost=(c-start).length();
        records[std::size_t(node)]={-1,cost};
        waiting.push({node,cost+(c-end).length()});
    }
    int last=-1;
    while (!waiting.empty())
    {
        const int current=waiting.top().node;
        waiting.pop();
        if (closed[std::size_t(current)]) continue;
        closed[std::size_t(current)]=1;
        const Point p=cellCenter(current);
        if ((p-end).sq()<1.92 && route.segment(p,end,access)==Obstruction::Free) { last=current; break; }
        for (int offset:{-Cols,-1,1,Cols,-Cols-1,-Cols+1,Cols-1,Cols+1})
        {
            const int next=current+offset;
            if (next<0 || next>=Cols*Rows || closed[std::size_t(next)] || !freeAt(next)) continue;
            const Point q=cellCenter(next);
            const double length=(q-p).length();
            if (length>1.3) continue;
            const double uphill=std::abs(route.floor(p)-route.floor(q))/length;
            const double unmarked=1.-samples[std::size_t(next)].path/255.;
            const double cost=records[std::size_t(current)].score+length*(1+.73*unmarked+.57*uphill);
            auto& target=records[std::size_t(next)];
            if (cost>=target.score) continue;
            if (route.segment(p,q,access)!=Obstruction::Free) continue;
            target={current,cost};
            waiting.push({next,cost+(q-end).length()});
        }
    }
    if (last<0) return {};
    std::vector<Point> backward{end};
    for (int k=last;k>=0;k=records[std::size_t(k)].parent) backward.push_back(cellCenter(k));
    std::vector<Point> result;
    Point head=start;
    while (!backward.empty())
    {
        auto index=backward.size()-1;
        while (index>0 && (backward[index-1]-head).sq()<7.5*7.5
               && route.segment(head,backward[index-1],access)==Obstruction::Free)
            --index;
        head=backward[index];
        result.push_back(head);
        backward.resize(index);
    }
    return result;
}
}

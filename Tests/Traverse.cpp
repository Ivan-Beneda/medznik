#include "TrailGuide.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
using namespace basin;
namespace
{
void expect(bool pass,const std::string& message)
{
    if (!pass) throw std::runtime_error(message);
}
struct Resource
{
    std::vector<std::uint8_t> raw;
    Data load(const std::filesystem::path& file)
    {
        raw.resize(std::filesystem::file_size(file));
        std::ifstream input(file,std::ios::binary);
        input.read(reinterpret_cast<char*>(raw.data()),std::streamsize(raw.size()));
        expect(bool(input),"Field read");
        return {raw.data(),raw.size()};
    }
};
}
int main(int argc,char** argv)
{
    try
    {
        expect(argc==2,"Usage: Traverse <field>");
        const auto dir=std::filesystem::path(argv[1]);
        Ground ground; Scenery scenery;
        Resource h,s,r;
        expect(ground.load(h.load(dir/"Height.raw"),s.load(dir/"Surface.raw"),r.load(dir/"Shoulder.raw")),"Field contents");
        scenery.populate(ground);
        Paths walking(ground,scenery);
        TrailGuide guide(walking,ground);
        expect(walking.canStand({-126.69,67},{})==Obstruction::Door,"Door has no latch");
        expect(walking.canStand({-126.69,67},{true,false})==Obstruction::Free,"Open door still blocked");
        expect(walking.canStand({0,0},{})==Obstruction::Water,"Dry lake");
        double clearance=1.e5;
        for (int k=0;k<=512;++k)
        {
            const double t=k/512.;
            clearance=std::min(clearance,cableLevel(t)-ground.z(cablePoint(t)));
        }
        std::cout << "Freight rope lowest clearance " << clearance << " m\n";
        expect(clearance>5.5,"Carrier touches slope");
        Point p=site::FirstView;
        double total=0;
        for (std::size_t i=1;i<places.size();++i)
        {
            const auto part=places[i];
            Passage access{i>1,false};
            const std::string label=std::to_string(i);
            expect(walking.canStand(part.approach,access)==Obstruction::Free,
                   "Blocked stop "+label+" code "+std::to_string(int(walking.canStand(part.approach,access))));
            expect(walking.nearby(part.approach,(part.at-part.approach).bearing(),access,true)==Stop(i),
                   "Unreachable prompt "+label);
            auto route=guide.trace(p,part.approach,access);
            expect(!route.empty(),"No path to "+label);
            double distance=0;
            for (auto q:route)
            {
                const auto movement=walking.move(p,q-p,access);
                expect((movement.at-q).length()<.001,"Path does not replay at "+label);
                p=q;
                distance+=movement.distance;
            }
            total+=distance;
            std::cout << "Stop " << label << " " << distance << " m " << route.size() << " turns\n";
        }
        std::cout << "Full traverse " << total << " m\n";
        int fanCount=0;
        for (int target=0;target<SightCount;++target)
        {
            for (int mask=3;mask<=7;++mask)
            {
                if (mask==4) continue;
                Survey book;
                for (int i=0;i<StandCount;++i)
                {
                    if (!(mask & (1<<i))) continue;
                    const auto o=stations[i],t=landmarks[target];
                    const double eye=ground.z(o)+Eye;
                    const auto aim=directionTo(o,eye,t,ground.z(t)+signals[target]);
                    for (auto& marker:wayposts)
                    {
                        const auto v=(t-o).unit();
                        const double m=dot(marker.at-o,v);
                        const auto elevation=eye+m*std::tan(aim.altitude*Degree);
                        expect(m<0 || m>(t-o).length() || std::abs(cross(v,marker.at-o))>1.41 ||
                               elevation>ground.z(marker.at)+2.21,"Sign in line of sight");
                    }
                    const auto hit=Survey::trace(ground,o,eye,aim);
                    expect(hit.through && hit.target==target,"Vanishing marker");
                    expect(book.record(i,target,aim),"First reading rejected");
                    expect(!book.record(i,target,aim),"Duplicate reading counted");
                    auto missed=Survey::trace(ground,o,eye,{aim.bearing+.91,aim.altitude+1.6});
                    expect(!missed.through,"False positive sight");
                }
                const auto fix=book.fix(Beacon(target));
                expect(book.consistent(ground),"Stamp rejected");
                expect(fix.valid && (fix.point-landmarks[target]).length()<.08,"Bad centreline intersection");
                ++fanCount;
            }
        }
        std::array<Observation,StandCount> parallel{{{1221,0},{1221,0},{1221,0}}};
        expect(!intersection(parallel).valid,"Degenerate rays");
        std::cout << "Verified " << fanCount << " independent survey fans\n";
        return 0;
    }
    catch (const std::exception& e) { std::cerr << "FAILED " << e.what() << '\n'; return 1; }
}

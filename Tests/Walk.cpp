#include "Route.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace basin;

namespace
{
void check(bool pass,const char* why)
{
    if (!pass) throw std::runtime_error(why);
}
struct Blob
{
    std::vector<std::uint8_t> bytes;
    Data open(const std::filesystem::path& file)
    {
        bytes.resize(std::filesystem::file_size(file));
        std::ifstream in(file,std::ios::binary);
        in.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()));
        check(bool(in),"Missing map");
        return {bytes.data(),bytes.size()};
    }
};
}

int main(int argc,char** argv)
{
    try
    {
        check(argc==2,"Usage: Walk <field>");
        const auto root=std::filesystem::path(argv[1]);
        Blob h,c,r;
        Ground ground; Scenery props;
        check(ground.load(h.open(root/"Height.raw"),c.open(root/"Surface.raw"),r.open(root/"Shoulder.raw")),"Field data");
        props.populate(ground);
        Paths path(ground,props);
        // A straight run into the closed door must stay outside the interior.
        const auto entry=site::Forecourt;
        auto closed=path.move(entry,{-8,0},{});
        check(closed.reason==Obstruction::Door && !Paths::indoors(closed.at),"Went through latched door");
        auto open=path.move(entry,{-8,0},{true,false});
        check(Paths::indoors(open.at) && open.distance>7.99,"Door not traversable");
        for (auto k:{-1,1})
        {
            auto from=Point{-31.+12.*k,116.};
            auto across=path.move(from,{-24.*k,0},{});
            check(across.distance>23.99,"Bridge interrupted");
        }
        // Low stones are stepped over. High faces continue to block the torso.
        int low=0,solid=0,deflected=0;
        for (std::size_t k=0;k<4;++k)
        {
            for (const auto& a:props.groups[k])
            {
                if (!Paths::within(a.p)) continue;
                if (path.underfoot(a.p)>0 && path.canStand(a.p,{})==Obstruction::Free)
                {
                    check(path.underfoot(a.p)<=.34,"Step too tall");
                    ++low;
                }
                else if (props.contact(a.p,.275))
                {
                    ++solid;
                    const Point from=a.p+Point{2.1,0};
                    if (path.canStand(from,{})!=Obstruction::Free) continue;
                    const auto m=path.move(from,{-4.2,0},{});
                    if (m.at.x<a.p.x-.2 && std::abs(m.at.y-from.y)>.2) ++deflected;
                }
            }
        }
        check(low>45 && solid>450 && deflected>53,"Insufficient contact samples");
        Random random{19781024};
        int walks=0;
        for (int k=0;k<14000;++k)
        {
            const Point from=random.square(201.);
            const Passage boots{true,(k%3)==0};
            if (path.canStand(from,boots)!=Obstruction::Free) continue;
            const double seconds=1./std::array<double,5>{24,30,60,90,120}[k%5];
            const Point request=direction(random.range(0.,360.))*(seconds*(k%2?3.14:5.85));
            const auto m=path.move(from,request,boots);
            check(path.canStand(m.at,boots)==Obstruction::Free,"Step left traversable ground");
            check(m.distance<=request.length()+1.e-7,"Slide accelerated");
            check(dot(m.at-from,request)>-1.e-7,"Slide reversed direction");
            ++walks;
        }
        std::cout << "Low rocks " << low << " solids " << solid << " deflections " << deflected
                  << " variable-frame steps " << walks << '\n';
        check(walks>7000,"Insufficient dry walkers");
        return 0;
    }
    catch (const std::exception& e) { std::cerr << "FAIL " << e.what() << '\n'; return 1; }
}

#include "Land.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <string>
#include <stdexcept>
using namespace basin;

namespace
{
void require(bool ok,const char* why)
{
    if (!ok) throw std::runtime_error(why);
}
struct File
{
    std::vector<std::uint8_t> bytes;
    Data read(const std::filesystem::path& path)
    {
        std::ifstream src(path,std::ios::binary);
        if (!src) throw std::runtime_error("Missing field data");
        const auto n=std::filesystem::file_size(path);
        bytes.resize(std::size_t(n));
        src.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(n));
        if (!src) throw std::runtime_error("Truncated field data");
        return {bytes.data(),bytes.size()};
    }
};
}
int main(int argc,char** argv)
{
    try
    {
        require(argc==2 || argc==3,"Usage: Footing <Content/Survey/Land> [--contacts]");
        const auto dir=std::filesystem::path(argv[1]);
        Ground ground;
        File h,s,r;
        require(!ground.load({},{},{}),"Bad data accepted");
        require(ground.load(h.read(dir/"Height.raw"),s.read(dir/"Surface.raw"),r.read(dir/"Shoulder.raw")),"Grid dimensions");
        Scenery flora;
        flora.populate(ground);
        require(flora.count()>500,"Distribution empty");
        std::cout << "Scattered " << flora.count() << '\n';
        for (std::size_t i=0;i<plants.size();++i)
            std::cout << plants[i].name << " " << flora.groups[i].size() << '\n';
        if (argc==3 && std::string(argv[2])=="--contacts")
        {
            require(!std::filesystem::exists("Contacts.csv"),"Contact report already exists");
            std::ofstream out("Contacts.csv",std::ios::binary);
            out << std::setprecision(12);
            for (std::size_t k=0;k<=std::size_t(Species::Cobble);++k)
            {
                for (const auto& a:flora.groups[k])
                    out << plants[k].name << ',' << a.p.x << ',' << a.p.y << ',' << a.z << ','
                        << a.yaw << ',' << a.pitch << ',' << a.roll << ',' << a.sx << ',' << a.sy << ',' << a.sz << '\n';
            }
            out.flush();
            require(out.good(),"Contact report write");
        }
        double seam=0;
        for (int i=-256;i<=256;i+=2)
        {
            for (double d:{-1.,1.})
            {
                seam=std::max(seam,std::abs(ground.z({i*1.,d*256})-ground.z({i*1.,d*256.000001})));
                seam=std::max(seam,std::abs(ground.z({d*256,i*1.})-ground.z({d*256.000001,i*1.})));
            }
        }
        require(seam<.051,"First ring mismatch");
        std::cout << "Outer scatter seam " << seam << " m\n";
        for (std::size_t i=0;i<stations.size();++i)
        {
            const auto o=stations[i];
            require(ground.water(o)==0 && !flora.blocked(o,1.),"Station not free");
            for (std::size_t j=0;j<landmarks.size();++j)
            {
                const auto t=landmarks[j];
                const double margin=ground.visible(o,ground.z(o)+1.59,t,ground.z(t)+signals[j]);
                std::cout << "Station " << char('A'+i) << " target " << j << " bearing "
                          << (t-o).bearing() << " clearance " << margin << '\n';
                require(margin>.90,"Lost sightline");
            }
        }
        std::size_t path=0;
        for (int y=-320;y<=320;++y)
        {
            for (int x=-426;x<=426;++x)
            {
                Point p{x*.5,y*.5};
                if (ground.path(p)>.78)
                {
                    ++path;
                    require(!flora.blocked(p,.30),"Obstructed trail");
                }
            }
        }
        std::cout << "Unobstructed trail samples " << path << '\n';
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "FAILED " << e.what() << '\n';
        return 1;
    }
}

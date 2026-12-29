#include "Chart.h"
#include "Expedition.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
using namespace basin;
namespace
{
void check(bool pass,const char* message)
{
    if (!pass) throw std::runtime_error(message);
}
struct Resource
{
    std::vector<std::uint8_t> bytes;
    Data read(const std::filesystem::path& file)
    {
        bytes.resize(std::filesystem::file_size(file));
        std::ifstream input(file,std::ios::binary);
        input.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()));
        check(bool(input),"Terrain read");
        return {bytes.data(),bytes.size()};
    }
};
void chartTest(const Ground& land)
{
    Scenery none;
    Expedition game(land,none);
    game.options.guide=2;
    game.press(Act::Down);
    game.press(Act::Use);
    game.press(Act::Use);
    check(game.page==Page::Walk,"New expedition");
    check(game.help,"Default guidance missing");
    game.press(Act::Hint);
    check(!game.help,"Temporary field hint cannot be hidden");
    game.press(Act::Hint);
    game.press(Act::Map);
    check(game.page==Page::Map && game.mapLayer==0,"Field sheet");
    game.press(Act::Focus);
    check(game.mapLayer==1,"Archive sketch");
    game.press(Act::Focus);
    check(game.mapLayer==2,"Red permit");
    game.press(Act::Focus);
    game.markMap(site::A);
    check(game.pinned && (game.pin-site::A).sq()<1.e-9,"Map pin");
    game.press(Act::Mark);
    check(!game.pinned,"Remove pencil annotation");
    game.press(Act::ZoomIn);
    game.press(Act::Focus);
    game.press(Act::Next);
    const auto crop=game.mapCenter;
    game.press(Act::Book);
    game.press(Act::Map);
    check((crop-game.mapCenter).sq()<1.e-10 && game.mapLayer==1 && game.mapZoom==1.35,
          "Map reset during journal consultation");
    check(game.mapVane==Beacon::Drive,"Lost selected target");
    game.press(Act::Back);
    game.field.at=site::A;
    game.field.set(Fact::Case);
    game.field.set(Fact::Orient);
    game.press(Act::Use);
    check(game.page==Page::Scope && game.mapVane==Beacon::Drive,"Opening instrument");
    game.press(Act::Next);
    check(game.mapVane==Beacon::Trestle,"Target cannot advance in scope");
    game.press(Act::ZoomIn);
    game.field.aim=directionTo(site::A,game.camera().z,landmarks[0],land.z(landmarks[0])+signals[0]);
    game.press(Act::Use);
    check(game.mapVane==Beacon::Signal && game.field.book.total()==1,"Recorded sight hidden behind previous selection");
    game.press(Act::Next);
    check(game.mapVane==Beacon::Drive && game.notice==Alert::None,"Advance from the actual sight");
    game.press(Act::Next);
    game.press(Act::Map);
    check(game.mapVane==Beacon::Trestle,"Target changed when opening map");
    game.press(Act::Home);
    game.press(Act::ZoomIn);
    game.press(Act::ZoomIn);
    game.press(Act::ZoomIn);
    game.press(Act::Pack);
    game.hover(7);
    game.press(Act::Mark);
    check(game.page==Page::Map && game.pinned && game.mapZoom==1. &&
          (game.pin-info(Stop::Pump).approach).sq()<1.e-9,"Remote pin outside chart");
    game.press(Act::Mark);
    std::mt19937 engine(24);
    std::uniform_real_distribution<double> sample(-669,669);
    std::size_t visible=0;
    for (int i=0;i<100000;++i)
    {
        game.press(i%11>5?Act::ZoomIn:Act::ZoomOut);
        game.dragMap(sample(engine),sample(engine));
        Chart c{game.mapCenter,{671,429},game.mapZoom,1.919*game.mapZoom};
        const auto corner=c.extent();
        const auto a=c.texture(c.centre-corner),b=c.texture(c.centre+corner);
        check(a.x>-.000001 && a.y>-.000001 && b.x<1.000001 && b.y<1.000001,"Outside print");
        Point x{sample(engine),sample(engine)},y{sample(engine),sample(engine)};
        const auto where=c.plot(x);
        check((c.field(where)-x).sq()<1.e-12,"Sheet inversion");
        const auto before=c.plot(x),after=c.plot(y);
        auto p=before,q=after;
        if (c.clip(p,q))
        {
            check(c.inside(p,-.00001)&&c.inside(q,-.00001),"Clip failed");
            check(separation(p,before,after)<.00001&&separation(q,before,after)<.00001,"Ray shifted");
            ++visible;
        }
        else check(!c.inside(before)&&!c.inside(after),"Lost visible segment");
    }
    check(visible>1000,"Insufficient coverage");
    std::cout << "100000 chart transforms, " << visible << " clipped rays\n";
    for (int fov=71;fov<=99;fov+=2)
    {
        double previous=180;
        for (int zoom=0;zoom<4;++zoom)
        {
            const double degrees=fieldOfView(fov,zoom);
            check(degrees>0&&degrees<previous,"Zoom direction");
            const double ratio=std::tan(fov*Degree*.5)/std::tan(degrees*Degree*.5);
            check(std::abs(ratio-magnification[std::size_t(zoom)])<1.e-9,"Magnification");
            previous=degrees;
        }
    }
    std::cout << "60 optical fields matched\n";
}

void testEdges(const Ground& land)
{
    int accepted=0,fans=0;
    for (int target=0;target<SightCount;++target)
    {
        const auto goal=landmarks[target];
        std::array<std::vector<Observation>,StandCount> bounds;
        for (int n=0;n<StandCount;++n)
        {
            const auto o=stations[n];
            const double eye=land.z(o)+Eye;
            const auto aim=directionTo(o,eye,goal,land.z(goal)+signals[target]);
            for (int i=-48;i<=48;++i)
            {
                const double offset=std::atan2(i*vaneWidth[target]/48.,(goal-o).length())/Degree;
                Aim sight{aim.bearing+offset,aim.altitude};
                const auto hit=Survey::trace(land,o,eye,sight);
                if (!hit.through || hit.target!=target) continue;
                bounds[n].push_back(Observation::stamped(sight));
                ++accepted;
            }
            check(bounds[n].size()>34,"Insufficient visible vane");
        }
        double maximum=0;
        for (int mask=3;mask<=7;++mask)
        {
            if (mask==4) continue;
            for (int combination=0;combination<27;++combination)
            {
                auto k=combination;
                Survey book;
                for (int i=0;i<StandCount;++i)
                {
                    if (mask&(1<<i))
                    {
                        const auto& row=bounds[i];
                        const std::size_t index=(row.size()-1)*(k%3)/2;
                        book.rows[target][i]=row[index];
                    }
                    k/=3;
                }
                check(book.consistent(land),"Edge observation lost on save");
                const auto result=book.fix(Beacon(target));
                check(result.valid,"Edge fit invalid");
                maximum=std::max(maximum,(result.point-goal).length());
                ++fans;
            }
        }
        std::cout << "Target " << target << " extreme intersection error " << maximum << " m\n";
    }
    std::cout << "Edge observations " << accepted << " fans " << fans << '\n';
}
}
int main(int argc,char** argv)
{
    try
    {
        check(argc==2,"Usage: Plot <field>");
        const auto dir=std::filesystem::path(argv[1]);
        Ground ground;Resource h,s,r;
        check(ground.load(h.read(dir/"Height.raw"),s.read(dir/"Surface.raw"),r.read(dir/"Shoulder.raw")),"Invalid relief");
        chartTest(ground);
        testEdges(ground);
        return 0;
    }
    catch (const std::exception& e){ std::cerr << "FAILED " << e.what() << '\n'; return 1; }
}

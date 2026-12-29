#include "Diary.h"
#include "Rehearsal.h"
#include "Flurry.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace basin;
namespace
{
void expect(bool pass,const std::string& note)
{
    if (!pass) throw std::runtime_error(note);
}
struct Resource
{
    std::vector<std::uint8_t> bytes;
    Data read(const std::filesystem::path& path)
    {
        bytes.resize(std::filesystem::file_size(path));
        std::ifstream in(path,std::ios::binary);
        in.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()));
        expect(bool(in),"Missing resource");
        return {bytes.data(),bytes.size()};
    }
};
void verifyWeather(const Ground& ground,const Scenery& scenery)
{
    Expedition game(ground,scenery);
    game.page=Page::Walk;
    game.field.active=true;
    Flurry shower;
    std::size_t visible=0,advected=0;
    for (bool winter:{false,true})
    {
        game.field.winter=winter;
        game.field.seconds=0;
        const double first=Flurry::strength(game.weather(),winter);
        expect(winter?first>.29:first==0.,"Arrival weather");
        game.field.seconds=607;
        const double peak=Flurry::strength(game.weather(),winter);
        expect(peak>.72,"Missing front");
        game.field.rest=180;
        expect(Flurry::strength(game.weather(),winter)<peak-.4,"Stove fails to wait out a shower");
        game.field.rest=0;
        const auto lift=game.hoist();
        expect(Flurry::covered({-132,67},12.4,lift),"Precipitation inside the lodge");
        expect(Flurry::covered(lift.at,lift.floor+1.6,lift),"Precipitation in cabin");
        for (int step=0;step<72;++step)
        {
            const double t=41.71+step*8.755;
            Camera view;
            view.at={std::sin(t)*83.,std::cos(t)*129.};
            view.z=ground.z(view.at)+1.62;
            Camera sidestep=view;
            sidestep.at.x+=.3;
            sidestep.z+=.12;
            for (const auto& seed:shower.seeds)
            {
                const auto f=Flurry::trace(seed,view,t,winter);
                if (f.width<.0004) continue;
                expect(f.z>=view.z-9 && f.z<=view.z+9,"Outside visibility cell");
                expect(f.length>f.width && f.length<.28,"Excessive streak");
                const auto side=Flurry::trace(seed,sidestep,t,winter);
                expect((f.at-side.at).sq()<1.e-10 && std::abs(f.z-side.z)<1.e-8,"Flakes tied to the camera");
                ++visible;
                const auto later=Flurry::trace(seed,view,t+1./120.,winter);
                if (later.width<.0004) continue;
                expect(later.z<f.z && later.z>f.z-.068,"Falling discontinuity");
                expect((later.at-f.at-f.velocity/120.).sq()<1.e-8,"Gust discontinuity");
                ++advected;
            }
        }
    }
    expect(visible>90000 && advected*100>visible*98,"Too few continuous paths");
    std::cout << "Weather " << visible << " visible samples, " << advected << " continuous paths\n";
}
void verifyGait(const Ground& ground,const Scenery& scenery)
{
    Expedition game(ground,scenery);
    game.page=Page::Walk;
    game.field.active=true;
    double longest=0;
    int samples=0;
    for (int k=0;k<4500;++k)
    {
        game.advance(1./60.,{});
        for (int i=0;i<2;++i)
        {
            const auto animal=game.animal(i);
            const auto station=overlooks[std::size_t(i)];
            expect(ground.visible(station,ground.z(station)+Eye,animal.at,animal.shoulder())>.03,
                   "Animal out of frame");
            for (int j=0;j<4;++j)
            {
                const auto leg=game.stance(animal,j);
                const double space=(leg.height[3]-ground.z(leg.at[3]))/animal.size-.071;
                expect(space>-.0002 && space<.089,"Hoof left the pasture");
                for (int n=1;n<4;++n)
                {
                    const auto h=leg.height[n]-leg.height[n-1];
                    const double length=std::sqrt((leg.at[n]-leg.at[n-1]).sq()+h*h)/animal.size;
                    longest=std::max(longest,length);
                    expect(length<.305 && length>.161,"Invalid limb length");
                }
                ++samples;
            }
        }
        game.sounds.clear();
    }
    std::cout << "Wildlife " << samples << " measured stances, longest segment " << longest << " m\n";
}
void verifyFreight(const Ground& ground,const Scenery& scenery)
{
    Expedition game(ground,scenery);
    game.field.active=true;
    for (auto f:{Fact::Case,Fact::Workshop,Fact::Valve,Fact::Motor,Fact::InspectedEast})
        game.field.set(f);
    std::size_t steps=0;
    for (auto origin:{Stop::Motor,Stop::East,Stop::East})
    {
        const auto stand=info(origin);
        const bool eastbound=origin==Stop::Motor;
        const auto to=info(eastbound ? Stop::East : Stop::Motor).approach;
        game.field.at=stand.approach;
        game.field.aim={(stand.at-stand.approach).bearing(),-4.};
        game.page=Page::Walk;
        game.press(Act::Use);
        expect(game.page==Page::Drive,"Terminal obstructed");
        game.hover(2);
        game.press(Act::Use);
        expect(game.page==Page::Ride,"Cage unavailable");
        if (steps>5000) expect(game.transit()<0,"Remote cage did not return");
        auto last=game.camera();
        double lastPole=game.hoist().progress;
        while (game.page==Page::Ride)
        {
            game.advance(1./90.,{});
            const auto eye=game.camera();
            const auto lift=game.hoist();
            expect((eye.at-last.at).length()<.191 && std::abs(eye.z-last.z)<.057,"Discontinuous boarding");
            expect(lift.progress>=0 && lift.progress<=1,"Cage off rope");
            expect(std::abs(delta(eye.aim.bearing,last.aim.bearing))<.8 &&
                   std::abs(eye.aim.altitude-last.aim.altitude)<.35,"Discontinuous camera");
            if (game.page==Page::Ride && game.transit()>9.)
            {
                const auto line=(site::Trestle-site::Drive).bearing()+(eastbound?0.:180.);
                expect(std::abs(delta(line,eye.aim.bearing))<.001,"Traveller faces wrong end");
            }
            expect(std::abs(lastPole-lift.progress)<.00075,"Blown stop");
            expect(lift.pole-lift.floor>3.54 && lift.floor>ground.z(lift.at)+.062,"Rope clearance");
            if (game.page==Page::Ride && game.transit()>5. && game.transit()<29.)
            {
                expect((lift.at-eye.at).length()<.0001 && std::abs(eye.z-lift.floor-Eye)<.0001,
                       "Eye outside car");
            }
            last=eye;
            lastPole=lift.progress;
            ++steps;
            expect(steps<16000,"Endless ride");
        }
        expect((game.field.at-to).sq()<1.e-6,"Released on wrong platform");
        expect(game.field.has(Fact::CarEast)==eastbound,"Lost trolley location");
        for (int k=0;k<320;++k) game.advance(.012,{});
    }
    for (bool steady:{false,true})
    {
        game.options.reduced=steady;
        const auto stand=info(Stop::Motor);
        game.field.at=stand.approach;
        game.field.aim={180.,-8.};
        game.press(Act::Use);
        game.hover(2);
        game.press(Act::Use);
        expect(game.page==Page::Ride,"Camera freedom not testable");
        for (int i=0;i<60;++i) game.advance(1./30.,{});
        const auto from=game.camera().aim;
        if (steady) expect(std::abs(from.altitude+8.)<.0001,"Reduced motion");
        game.look(-37.,9.);
        for (int i=0;i<600;++i) game.advance(1./30.,{});
        game.press(Act::Use);
        const auto to=game.camera().aim;
        expect(game.page==Page::Walk && std::abs(delta(from.bearing-37.,to.bearing))<.0001 &&
               std::abs(from.altitude+9.-to.altitude)<.0001,"Camera seized on skip");
        game.field.set(Fact::CarEast,false);
    }
    std::cout << "Freight travel and empty recall verified " << steps << " frames\n";
}
void rehearse(Trial trial,const Ground& ground,const Scenery& scenery,Diary& saved)
{
    Expedition game(ground,scenery);
    game.options=saved.preferences;
    game.field=saved.record;
    game.title();
    const auto statements=game.field.answers;
    const auto signedOff=game.field.verdict;
    Rehearsal walker(game,ground,trial);
    int input=0,photos=0,frames=0,takes=0;
    bool active=false;
    std::uint32_t previous=0;
    bool complete=false;
    for (;input<200000;++input)
    {
        auto command=walker.command();
        if (command.type==Instruction::Finish) { complete=true; break; }
        if (command.type==Instruction::Error)
        {
            std::cerr << "Trial " << int(trial) << " step " << walker.index() << " page " << int(game.page)
                      << " at " << game.field.at.x << " " << game.field.at.y
                      << " station " << game.stand << " stop " << int(game.stop()) << '\n';
            throw std::runtime_error(command.label);
        }
        if (command.type==Instruction::Splice)
        {
            expect(active!=(command.label!=nullptr),"Nested or missing recording mark");
            active=!active;
            if (active) ++takes;
            continue;
        }
        if (active)
        {
            expect(command.type!=Instruction::Picture,"Simultaneous still and movie");
            const auto eye=game.camera();
            expect(std::isfinite(eye.z) && eye.fov>1 && eye.fov<110,"Bad camera in recording");
            ++frames;
            command.dt=1./30.;
        }
        Control control;
        if (command.type==Instruction::Press) game.press(command.key);
        if (command.type==Instruction::Mouse) game.look(command.x,command.y);
        if (command.type==Instruction::Forward)
        {
            control.forward=1;
            control.fast=command.sprint;
        }
        if (command.type==Instruction::Picture)
        {
            ++photos;
            const auto eye=game.camera();
            expect(std::isfinite(eye.z) && eye.fov>1 && eye.fov<110,"Bad camera");
        }
        if (command.dt>0) game.advance(command.dt,control);
        game.sounds.clear();
        if (previous!=game.changes())
        {
            previous=game.changes();
            Diary newest{game.options,game.field,saved.generation+1};
            const auto encoded=newest.encode();
            expect(saved.read({encoded.data(),encoded.size()},ground,game.paths()),"Fresh checkpoint failed to reopen");
            expect(!saved.read({encoded.data(),encoded.size()},ground,game.paths()),"Duplicate checkpoint accepted");
            auto damaged=encoded;
            damaged[142]^=1;
            Diary torn;
            expect(!torn.read({damaged.data(),damaged.size()},ground,game.paths()),"Changed data accepted");
            expect(!torn.read({encoded.data(),encoded.size()-1},ground,game.paths()),"Truncated data accepted");
        }
    }
    expect(complete && !active,"Excessive actions or open take");
    if (takes) std::cout << "Input footage " << takes << " takes, " << frames << " frames\n";
    switch(trial)
    {
        case Trial::Rushes:
            expect(takes==16 && frames>1400 && game.field.has(Fact::Amber) && game.field.has(Fact::LoadTest)
                   && game.field.crossing().valid && game.field.current() && game.page==Page::Walk,
                   "Autumn shots incomplete");
            break;
        case Trial::Flurries:
            expect(takes==3 && frames>250 && game.field.winter && game.field.book.total()==1
                   && game.field.current() && game.page==Page::Walk,"Winter shots incomplete");
            break;
        case Trial::Afterword:
            expect(!game.field.current() && game.field.verdict==signedOff && game.page==Page::Walk,
                   "Lost the signed verdict");
            expect(game.field.answers==statements && game.field.eligible(signedOff) && photos>=5,
                   "Changed a filed witness statement");
            break;
        case Trial::Basic:case Trial::ContinueA:expect(game.field.verdict==Ending::Freeze,"Stop conclusion missing");break;
        case Trial::Rescue:expect(game.field.verdict==Ending::Relief,"Freight ending missing");break;
        case Trial::Alternative:expect(game.field.verdict==Ending::Spur,"New route ending missing");break;
        case Trial::Winter:
            expect(game.field.verdict==Ending::Spur && game.field.winter && game.field.crossing().count==3,
                   "Winter survey missing");
            break;
        case Trial::Full:
            expect(game.field.verdict==Ending::Inquiry,"Hearing ending missing");
            expect(game.field.book.total()==12,"Missing survey mark");
            expect(game.field.has(Fact::LoadTest),"Route ride missing");
            expect(game.field.has(Fact::Amber),"Wildlife observation missing");
            expect(game.extraProof()==16 && game.field.matchingHeel(),"Incomplete inventory");
            {
                auto alternate=game.field;
                alternate.verdict=Ending::None;
                alternate.book.rows[std::size_t(Beacon::Trestle)]={};
                expect(alternate.eligible(Ending::Inquiry),"Trace and dated slip not considered");
                alternate.set(Fact::Heel,false);
                expect(!alternate.eligible(Ending::Inquiry),"An isolated slip is not enough");
                alternate.set(Fact::Heel);
                alternate.set(Fact::Slip,false);
                expect(!alternate.eligible(Ending::Inquiry),"A boot mark alone proves no identity");
            }
            break;
        case Trial::SaveAtA:expect(game.field.goal()==Goal::SecondSight,"Saved wrong station");break;
        case Trial::Menus:expect(game.options.reduced && game.options.contrast,"Settings not applied");break;
        default:break;
    }
    std::cout << "Trial " << int(trial) << " passed, " << input << " inputs, " << photos << " framing checks, "
              << game.field.steps << " m, " << game.field.seconds << " s, " << game.field.book.total()
              << " readings, ending " << int(game.field.verdict) << ", revision " << saved.generation << '\n';
}
}
int main(int argc,char** argv)
{
    try
    {
        expect(argc==2,"Usage: Expedition <field>");
        const auto dir=std::filesystem::path(argv[1]);
        Ground ground; Scenery scenery;
        Resource h,s,r;
        expect(ground.load(h.read(dir/"Height.raw"),s.read(dir/"Surface.raw"),r.read(dir/"Shoulder.raw")),"Invalid relief");
        scenery.populate(ground);
        verifyWeather(ground,scenery);
        verifyGait(ground,scenery);
        verifyFreight(ground,scenery);
        for (auto trial:{Trial::Rushes,Trial::Basic,Trial::Rescue,Trial::Alternative,Trial::Full,Trial::SaveAtA,Trial::Menus})
        {
            Diary saved;
            rehearse(trial,ground,scenery,saved);
            if (!saved.record.current()) rehearse(Trial::Afterword,ground,scenery,saved);
            if (trial==Trial::Full)
            {
                auto winter=saved;
                rehearse(Trial::Flurries,ground,scenery,winter);
                rehearse(Trial::Winter,ground,scenery,saved);
            }
            if (trial==Trial::SaveAtA) rehearse(Trial::ContinueA,ground,scenery,saved);
        }
        return 0;
    }
    catch (const std::exception& e){ std::cerr << "FAILED " << e.what() << '\n'; return 1; }
}

// Exercise the exact autumn input generator at the shipping movie step.
// This companion has no Unreal dependencies and does not create profiles.
// It records the action requested by Rehearsal, not the time taken on disk.
#include "Rehearsal.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace basin;
namespace
{
struct Grid
{
    std::vector<std::uint8_t> bytes;
    Data open(const std::filesystem::path& path)
    {
        bytes.resize(std::filesystem::file_size(path));
        std::ifstream in(path,std::ios::binary);
        in.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()));
        if (!in) throw std::runtime_error("Incomplete survey grid");
        return {bytes.data(),bytes.size()};
    }
};

struct Cue
{
    int take;
    int frame;
    bool checkpoint;
    bool operator==(const Cue&) const = default;
};

void run(Ground& ground)
{
    Scenery scenery;
    scenery.populate(ground);
    Expedition game(ground,scenery);
    game.title();
    Rehearsal input(game,ground,Trial::Rushes);
    std::vector<Cue> events;
    std::vector<int> lengths;
    std::string label;
    int take=0,frame=0,frames=0;
    bool complete=false;
    for (int n=0;n<200000;++n)
    {
        const auto cmd=input.command();
        if (cmd.type==Instruction::Finish) { complete=true; break; }
        if (cmd.type==Instruction::Error) throw std::runtime_error(cmd.label);
        if (cmd.type==Instruction::Splice)
        {
            if (cmd.label)
            {
                if (!label.empty()) throw std::runtime_error("Nested shot");
                label=cmd.label;
                frame=0;
                ++take;
            }
            else
            {
                if (label.empty()) throw std::runtime_error("Unexpected cut");
                lengths.push_back(frame);
                label.clear();
            }
            continue;
        }
        const bool rolling=!label.empty();
        const auto before=game.changes();
        const bool use=cmd.type==Instruction::Press && cmd.key==Act::Use;
        Control axes;
        if (cmd.type==Instruction::Press) game.press(cmd.key);
        if (cmd.type==Instruction::Mouse) game.look(cmd.x,cmd.y);
        if (cmd.type==Instruction::Forward)
        {
            axes.forward=1.;
            axes.fast=cmd.sprint;
        }
        game.advance(double(float(rolling?1./30.:cmd.dt)),axes);
        game.sounds.clear();
        if (!rolling) continue;
        const bool change=game.changes()!=before;
        if (change && !use) throw std::runtime_error("Unmapped state change");
        if (use)
        {
            std::cout << take << ' ' << label << ' ' << frame << " Use " << (change?"changed":"unchanged") << '\n';
            events.push_back({take,frame,change});
        }
        ++frame;
        ++frames;
    }
    const std::vector<Cue> scripted{
        {3,10,true},{4,33,true},{5,32,true},{6,35,false},{7,82,true},{9,158,true},{11,44,true},{14,10,false}
    };
    const std::vector<int> expected{99,99,91,96,93,123,99,87,185,95,209,116,128,67,100,56};
    if (!complete || !label.empty() || take!=16 || frames!=1743 || lengths!=expected || events!=scripted)
        throw std::runtime_error("Input sequence has changed");
    if (game.field.book.total()!=2 || game.extraProof()!=13 || !game.field.crossing().valid)
        throw std::runtime_error("End state differs");
    std::cout << "16 shots, 1743 frames, 8 Use actions, 6 changed revisions\n";
}
}
int main(int argc,char** argv)
{
    try
    {
        if (argc!=2) throw std::runtime_error("Specify the survey grid folder");
        const auto dir=std::filesystem::path(argv[1]);
        Ground ground;
        Grid height,surface,shoulder;
        if (!ground.load(height.open(dir/"Height.raw"),surface.open(dir/"Surface.raw"),shoulder.open(dir/"Shoulder.raw")))
            throw std::runtime_error("Unrecognised field");
        run(ground);
        return 0;
    }
    catch (const std::exception& e){ std::cerr << e.what() << '\n'; return 1; }
}

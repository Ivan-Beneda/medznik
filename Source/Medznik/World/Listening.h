#pragma once
#include "Expedition.h"
#include <atomic>

namespace basin
{
// One producer (game) and one consumer (audio mixer). No allocations, locks
// or references to actors are needed in the render callback.
struct Soundscape
{
    static constexpr int Weather=4,Beds=8;
    std::array<float,Beds> beds{};
    float master=0,wet=0,pan=0;
    bool indoor=false;
    static Soundscape listen(const Expedition& game);
};

struct Struck
{
    Effect sound{};
    float pan=0,gain=1;
};

class FieldSound
{
public:
    using Sample=std::int16_t;
    static constexpr int Rate=32000,Variations=4,Channels=2;
    static constexpr int EffectCount=int(Effect::Drain)+1;
    struct Pressure
    {
        float l=0,r=0;
    };
private:
    struct Phrase
    {
        Soundscape world;
        std::array<Struck,30> impacts{};
        int count=0;
        bool stopping=false;
    };
    static constexpr unsigned Slots=128;
    std::array<Phrase,Slots> mail{};
    std::atomic_uint write{0},read{0};
    std::atomic_uint full{0};
    std::atomic_bool playing{false};
    std::array<std::vector<Sample>,Soundscape::Beds> loops;
    std::array<std::size_t,Soundscape::Beds> heads{};
    std::array<std::array<std::vector<float>,Variations>,EffectCount> bank;
    struct Channel
    {
        const std::vector<float>* sound=nullptr;
        double cursor=0,speed=1;
        Pressure amplitude{};
    };
    Random seed{77691};
    std::array<Channel,24> tracks{};
    std::array<Pressure,4169> air{};
    int echo=0,alternate=0;
    std::array<int,EffectCount> issue{};
    Soundscape now,want;
    float gate=0,duck=1;
    bool closing=false;
    void play(Struck event);
    void dispatch();
    bool submit(const Phrase& phrase);
    static Sample convert(float signal);
    void design();
public:
    bool load(int stream,Data wav);
    bool prepare();
    bool send(const Expedition& game);
    bool cue(Soundscape place,Struck impulse);
    bool shutdown();
    void render(Sample* pcm,int frames);
    unsigned dropped() const { return full.load(); }
    bool alive() const { return playing.load(); }
};
}

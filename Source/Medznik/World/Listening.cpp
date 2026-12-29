#include "Listening.h"
#include <cstring>

namespace basin
{
Soundscape Soundscape::listen(const Expedition& game)
{
    Soundscape out;
    const auto& r=game.field;
    const auto& settings=game.options;
    const auto air=game.weather();
    const auto eye=game.camera();
    const bool title=game.page==Page::Title || !r.active;
    const bool indoor=!title && !game.outdoors();
    const bool ride=game.page==Page::Ride && game.transit()>=0;
    const bool moving=ride && game.transit()>6.2 && game.transit()<27.8;
    const double cabin=indoor?.13:1.;
    const double wind=air.rain;
    auto near=[&](Point site,double from,double to)
    {
        return 1.-smooth(from,to,(site-eye.at).length());
    };
    const double shore=std::max({near(site::Intake,8,36),near(site::Pier,18,61),
        near(site::Spring,3,44)*.77,near({},88,143)});
    const double mill=std::max(near(site::Drive,5,39),near(site::Trestle,1,29)*.56);
    const double lens=game.inLens()?.72:1.;
    const double pause=game.page==Page::Pause || game.page==Page::Options?.67:1.;
    const double bed=settings.ambient*.01*lens*pause;
    out.master=float(settings.volume*.01);
    out.beds[0]=float(bed*cabin*(1.85-.92*shore)*(.99-.55*wind));
    out.beds[1]=float(bed*cabin*shore*1.72*(1.-wind*.49));
    out.beds[2]=float(bed*(cabin+.07)*wind*1.56);
    out.beds[3]=indoor?float(bed*(r.rest>0?1.98:1.55)):0.f;
    out.beds[4]=moving?.80f:ride?.19f:0.f;
    out.beds[5]=r.power() ? float(std::min(1.,mill*.85+(moving?.44:0.))) : .0f;
    out.beds[6]=game.page==Page::Lab && game.lab.open()?1.10f:0.f;
    out.beds[7]=game.page==Page::Talk?.47f:game.page==Page::Switchboard?.21f:0.f;
    out.wet=indoor?.19f:.11f;
    out.indoor=indoor;
    out.pan=float(std::sin(delta((site::Drive-eye.at).bearing(),eye.aim.bearing)*Degree)*.71);
    return out;
}

bool FieldSound::load(int stream,Data wav)
{
    if (stream<0 || stream>=Soundscape::Weather || playing.load() || !wav.first ||
        wav.count<44+Rate*4 || wav.count>44+Rate*4*59 || (wav.count-44)%4) return false;
    const auto* p=wav.first;
    auto word=[&](int i){ return std::uint32_t(p[i])|std::uint32_t(p[i+1])<<8; };
    auto wide=[&](int i){ return word(i)|(word(i+2)<<16); };
    if (std::memcmp(p,"RIFF",4) || std::memcmp(p+8,"WAVEfmt ",8) ||
        wide(4)!=wav.count-8 || wide(16)!=16 || word(20)!=1 || word(22)!=2 ||
        wide(24)!=Rate || wide(28)!=Rate*4 || word(32)!=4 || word(34)!=16 ||
        std::memcmp(p+36,"data",4) || wide(40)!=wav.count-44) return false;
    auto& data=loops[std::size_t(stream)];
    data.resize((wav.count-44)/2);
    for (std::size_t i=0;i<data.size();++i)
    {
        const int bits=int(word(int(44+2*i)));
        data[i]=Sample(bits>32767?bits-65536:bits);
    }
    return true;
}
bool FieldSound::prepare()
{
    if (playing.load()) return false;
    for (int i=0;i<Soundscape::Weather;++i)
        if (loops[std::size_t(i)].empty()) return false;
    design();
    for (const auto& variations:bank)
        for (const auto& sound:variations)
            if (sound.empty()) return false;
    playing.store(true);
    return true;
}

bool FieldSound::submit(const Phrase& phrase)
{
    if (!playing.load()) return false;
    const auto index=write.load(std::memory_order_relaxed);
    const auto next=(index+1)%Slots;
    if (next==read.load(std::memory_order_acquire))
    {
        ++full;
        return false;
    }
    mail[index]=phrase;
    write.store(next,std::memory_order_release);
    return true;
}
bool FieldSound::send(const Expedition& game)
{
    Phrase p;
    p.world=Soundscape::listen(game);
    for (auto fx:game.sounds)
    {
        if (p.count==int(p.impacts.size())) break;
        Struck event{fx};
        if (fx==Effect::Bird || fx==Effect::Chamois)
        {
            const auto eye=game.camera();
            const auto place=fx==Effect::Bird?site::Hide:game.animal(0).at;
            event.pan=float(std::sin(delta((place-eye.at).bearing(),eye.aim.bearing)*Degree)*.78);
            event.gain=.64f*float(game.options.ambient)*.01f;
        }
        else if (fx==Effect::FootBoard || fx==Effect::FootEarth || fx==Effect::FootStone)
        {
            alternate=1-alternate;
            event.pan=alternate?.19f:-.19f;
            const auto gait=.97+.10*std::sin(game.field.steps*1.832);
            event.gain=float(gait*(.316+.095*game.walkBlend));
        }
        else if (fx==Effect::Glass || fx==Effect::Pour)
            event.pan=float(game.lab.tap-1)*.52f;
        p.impacts[std::size_t(p.count++)]=event;
    }
    return submit(p);
}
bool FieldSound::cue(Soundscape place,Struck impulse)
{
    Phrase p;
    p.world=place;
    p.impacts[0]=impulse;
    p.count=1;
    return submit(p);
}
bool FieldSound::shutdown()
{
    Phrase p;
    p.stopping=true;
    return submit(p);
}

void FieldSound::play(Struck event)
{
    if (int(event.sound)>=EffectCount) return;
    auto k=std::size_t(event.sound);
    const auto n=std::size_t(issue[k]++%Variations);
    const auto& wave=bank[k][n];
    Channel* chosen=nullptr;
    double longest=1.e10;
    for (auto& track:tracks)
    {
        if (!track.sound) { chosen=&track; break; }
        const double left=double(track.sound->size())-track.cursor;
        if (left<longest) { chosen=&track; longest=left; }
    }
    if (!chosen) return;
    const float pan=clamp(event.pan,-1.f,1.f);
    const float gain=event.gain*float(seed.range(.89,1.05));
    *chosen={&wave,0.,seed.range(.92,1.08),{gain*std::sqrt(.5f-.5f*pan),gain*std::sqrt(.5f+.5f*pan)}};
    if (event.sound==Effect::Ring || event.sound==Effect::Success || event.sound==Effect::Motor) duck=.61f;
}

void FieldSound::dispatch()
{
    auto index=read.load(std::memory_order_relaxed);
    const auto end=write.load(std::memory_order_acquire);
    while (index!=end)
    {
        const auto& p=mail[index];
        if (p.stopping) closing=true;
        if (!closing)
        {
            want=p.world;
            for (int i=0;i<p.count;++i) play(p.impacts[std::size_t(i)]);
        }
        index=(index+1)%Slots;
        read.store(index,std::memory_order_release);
    }
}

FieldSound::Sample FieldSound::convert(float input)
{
    const float x=std::abs(input);
    // Gentle saturation above -5.7 dBFS leaves the quiet field layers intact.
    const float output=x<.52f?input:std::copysign(.52f+.396f*(x-.52f)/(.396f+x-.52f),input);
    return Sample(output*32767.f);
}
void FieldSound::render(Sample* pcm,int frames)
{
    if (!pcm || frames<=0) return;
    if (!playing.load())
    {
        std::fill(pcm,pcm+2*frames,Sample(0));
        return;
    }
    dispatch();
    for (int i=0;i<frames;++i)
    {
        gate=clamp(gate+(closing?-.000135f:.000086f),0.f,1.f);
        duck+=(1.f-duck)*.00014f;
        now.master+=(want.master-now.master)*.0023f;
        now.wet+=(want.wet-now.wet)*.0008f;
        now.pan+=(want.pan-now.pan)*.0009f;
        Pressure beds,local;
        for (std::size_t k=0;k<loops.size();++k)
        {
            const auto& layer=loops[k];
            auto& at=heads[k];
            auto& gain=now.beds[k];
            gain+=(want.beds[k]-gain)*(k<Soundscape::Weather?.000087f:k==6?.0022f:.00078f);
            const float scalar=gain*(k<Soundscape::Weather?duck:1.f)/32768.f;
            const float pan=k==5?now.pan:.0f;
            beds.l+=scalar*layer[at]*(1.f-.42f*pan);
            beds.r+=scalar*layer[at+1]*(1.f+.42f*pan);
            at=(at+2==layer.size()?0:at+2);
        }
        for (auto& track:tracks)
        {
            if (!track.sound) continue;
            const auto& wave=*track.sound;
            const auto a=std::size_t(track.cursor);
            const auto t=float(track.cursor-double(a));
            const float signal=wave[a]+(wave[a+1]-wave[a])*t;
            local.l+=signal*track.amplitude.l;
            local.r+=signal*track.amplitude.r;
            track.cursor+=track.speed;
            if (std::size_t(track.cursor)+1>=wave.size()) track.sound=nullptr;
        }
        const auto early=air[std::size_t((echo+4169-569)%4169)];
        const auto late=air[std::size_t(echo)];
        air[std::size_t(echo)]={local.l+late.r*.23f,local.r+late.l*.23f};
        echo=(echo+1)%4169;
        const float master=now.master*gate;
        pcm[i*2]=convert(master*(beds.l+local.l+now.wet*(early.r+.72f*late.l)));
        pcm[i*2+1]=convert(master*(beds.r+local.r+now.wet*(early.l+.72f*late.r)));
    }
    if (closing && gate==0) playing.store(false);
}
}

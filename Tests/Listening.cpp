#include "Listening.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <string>

using namespace basin;
using Sample=FieldSound::Sample;

int main(int argc,char** argv)
{
    assert(argc==2);
    auto dir=std::filesystem::path(argv[1]).parent_path()/"Ambience";
    auto mixer=std::make_unique<FieldSound>();
    assert(!mixer->load(0,{}));
    assert(!mixer->prepare());
    int index=0;
    for (auto name:{"Larch.wav","Shore.wav","Squall.wav","Stove.wav"})
    {
        std::ifstream src(dir/name,std::ios::binary);
        assert(src);
        std::vector<std::uint8_t> bytes(std::filesystem::file_size(dir/name));
        src.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()));
        assert(src.gcount()==std::streamsize(bytes.size()));
        assert(!mixer->load(index,{bytes.data(),bytes.size()-4}));
        assert(mixer->load(index,{bytes.data(),bytes.size()}));
        ++index;
    }
    assert(mixer->prepare() && mixer->alive());
    Soundscape field;
    field.master=.8f;
    field.wet=.18f;
    std::vector<Sample> out;
    auto play=[&](int count)
    {
        for (int i=0;i<count;++i)
        {
            const auto before=out.size();
            out.resize(before+2*320,Sample(-32768));
            mixer->render(out.data()+before,320);
        }
    };
    assert(mixer->cue(field,{Effect::Tick,0,0}));
    play(47);
    int peak=0,loudest=0;
    for (int k=0;k<FieldSound::EffectCount;++k)
    {
        assert(mixer->cue(field,{Effect(k),k%2?.46f:-.46f,1.f}));
        const auto start=out.size();
        play(k==int(Effect::Motor)?168:79);
        double square=0;
        int maximum=0;
        for (std::size_t i=start;i<out.size();++i)
        {
            const auto s=int(out[i]);
            maximum=std::max(maximum,std::abs(s));
            square+=s*s;
        }
        assert(maximum>=180 && maximum<30100);
        peak=std::max(peak,maximum);
        std::cout << "Impulse " << k << " peak " << maximum << " RMS dBFS "
                  << 20.*std::log10(std::sqrt(square/double(out.size()-start))/32768.) << '\n';
    }
    const auto first=out.size();
    double energy=0;
    for (int i=0;i<620;++i)
    {
        const double s=i*.1;
        const double wind=.5+.5*std::sin(s*.42);
        field.beds[0]=float(.92-.46*wind);
        field.beds[1]=float(1.17-.48*wind);
        field.beds[2]=float(1.14*wind);
        field.beds[3]=i>530?1.52f:0.f;
        for (int n=4;n<8;++n) field.beds[std::size_t(n)]=i/32==n?.78f:0.f;
        if (i%5==1) assert(mixer->cue(field,{Effect::FootStone,i%2?.2f:-.2f,.74f}));
        if (i%37==0) assert(mixer->cue(field,{Effect::Snap,0,.61f}));
        const auto start=out.size();
        play(10);
        double rms=0;
        for (std::size_t n=start;n<out.size();++n)
        {
            const auto v=int(out[n]);
            loudest=std::max(loudest,std::abs(v));
            rms+=v*v;
        }
        energy+=rms;
        if (i>9) assert(std::sqrt(rms/6400)>6);
    }
    assert(loudest>820 && loudest<30100);
    std::cout << "Field RMS dBFS " << 20.*std::log10(std::sqrt(energy/double(out.size()-first))/32768.)
              << ", peak " << loudest << ", all " << FieldSound::EffectCount
              << " impulses tested up to " << peak << '\n';
    assert(mixer->shutdown());
    play(40);
    assert(!mixer->alive());
    for (auto i=out.size()-400;i<out.size();++i) assert(!out[i]);
    assert(!out.front() && !mixer->dropped());
    const std::string file="Listening.s16le";
    assert(!std::filesystem::exists(file));
    {
        std::ofstream dst(file,std::ios::binary);
        dst.write(reinterpret_cast<const char*>(out.data()),std::streamsize(2*out.size()));
        dst.flush();
        assert(dst.good());
    }
    std::ifstream stream(file,std::ios::binary);
    std::vector<Sample> copy(out.size());
    stream.read(reinterpret_cast<char*>(copy.data()),std::streamsize(copy.size()*2));
    assert(stream.good() && copy==out);
    std::cout << out.size()/2 << " stereo PCM frames, zero queue overruns. Output matched.\n";
}

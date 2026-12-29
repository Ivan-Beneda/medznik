#include "Diary.h"
#include <cstring>

namespace basin
{
namespace
{
struct Output
{
    std::vector<std::uint8_t> bytes;
    void put(std::uint64_t value,int count)
    {
        for (int i=0;i<count;++i)
        {
            bytes.push_back(std::uint8_t(value & 255));
            value>>=8;
        }
    }
    void number(double value)
    {
        std::uint64_t bits=0;
        static_assert(sizeof(value)==sizeof(bits));
        std::memcpy(&bits,&value,sizeof(value));
        put(bits,8);
    }
};
struct Input
{
    Data block;
    std::size_t next=0;
    bool clean=true;
    std::uint64_t get(int count)
    {
        if (next+std::size_t(count)>block.count) { clean=false; return 0; }
        std::uint64_t v=0;
        for (int i=0;i<count;++i) v|=std::uint64_t(block.first[next++])<<(8*i);
        return v;
    }
    int byte() { return int(get(1)); }
    bool flag()
    {
        const int c=byte();
        if (c>1) clean=false;
        return c==1;
    }
    double number()
    {
        const auto bits=get(8);
        double value=0;
        std::memcpy(&value,&bits,sizeof(bits));
        return value;
    }
};
// Non-security checksum used only to detect interrupted local writes.
std::uint32_t checkBytes(const std::uint8_t* bytes,std::size_t count)
{
    std::uint32_t v=2166136261u;
    for (std::size_t i=0;i<count;++i) v=(v^bytes[i])*16777619u;
    return v;
}
}
std::vector<std::uint8_t> Diary::encode() const
{
    Output out;
    out.bytes.reserve(256);
    for (auto c:"MEDZNIK") out.put(std::uint8_t(c),1);
    out.put(1,2);
    out.put(generation,8);
    auto& p=preferences;
    for (auto n:{int(p.english),p.guide,p.sensitivity,p.fov,p.quality,p.scale,p.volume,p.ambient,
                 p.text,p.window,p.limit,int(p.invert),int(p.subtitles),int(p.reduced),
                 int(p.contrast),int(p.walkToggle),int(p.toolToggle),int(p.verticalSync),p.unlocks})
        out.put(std::uint64_t(n),1);
    auto& r=record;
    out.put(r.active,1);
    out.put(r.winter,1);
    out.put(r.facts,8);
    out.put(std::uint8_t(r.verdict),1);
    for (auto i:r.answers) out.put(std::uint64_t(i),1);
    for (auto d:{r.at.x,r.at.y,r.aim.bearing,r.aim.altitude,r.seconds,r.steps,r.rest}) out.number(d);
    out.put(std::uint64_t(r.valve),1);
    out.put(std::uint64_t(r.sample),1);
    for (auto& row:r.book.rows)
    {
        for (auto& value:row)
        {
            out.put(std::uint64_t(value.bearing+1),2);
            out.put(std::uint64_t(value.altitude+9000),2);
        }
    }
    out.put(checkBytes(out.bytes.data(),out.bytes.size()),4);
    return out.bytes;
}
bool Diary::read(Data block,const Ground& land,const Paths& paths)
{
    if (!block.first || block.count<128 || block.count>256) return false;
    Input in{block};
    for (auto c:"MEDZNIK") if (in.get(1)!=std::uint8_t(c)) return false;
    if (in.get(2)!=1) return false;
    Diary candidate;
    candidate.generation=in.get(8);
    if (!candidate.generation || candidate.generation<=generation || candidate.generation>1000000000000ULL) return false;
    auto& p=candidate.preferences;
    p.english=in.flag();
    p.guide=in.byte();
    p.sensitivity=in.byte();
    p.fov=in.byte();
    p.quality=in.byte();
    p.scale=in.byte();
    p.volume=in.byte();
    p.ambient=in.byte();
    p.text=in.byte();
    p.window=in.byte();
    p.limit=in.byte();
    p.invert=in.flag();
    p.subtitles=in.flag();
    p.reduced=in.flag();
    p.contrast=in.flag();
    p.walkToggle=in.flag();
    p.toolToggle=in.flag();
    p.verticalSync=in.flag();
    p.unlocks=in.byte();
    if (!p.legal()) return false;
    auto& r=candidate.record;
    r.active=in.flag();
    r.winter=in.flag();
    r.facts=in.get(8);
    r.verdict=Ending(in.byte());
    for (auto& a:r.answers) a=in.byte();
    r.at.x=in.number();
    r.at.y=in.number();
    r.aim.bearing=in.number();
    r.aim.altitude=in.number();
    r.seconds=in.number();
    r.steps=in.number();
    r.rest=in.number();
    r.valve=in.byte();
    r.sample=in.byte();
    for (auto& row:r.book.rows)
    {
        for (auto& value:row)
        {
            value.bearing=int(in.get(2))-1;
            value.altitude=int(in.get(2))-9000;
        }
    }
    const auto sum=checkBytes(block.first,in.next);
    if (in.get(4)!=sum || !in.clean || in.next!=block.count) return false;
    if (!r.legal(land,paths)) return false;
    *this=candidate;
    return true;
}
}

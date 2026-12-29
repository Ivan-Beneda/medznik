#pragma once
#include "World/Diary.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

namespace basin::book
{
// Pages keep their original v1 wire representation. A missing file and a
// present, empty one are different observations during optimistic validation.
enum class Issue : std::uint8_t { Clear, InUse, Changed, Storage, Unknown, Invalid };
struct PageBytes
{
    static constexpr int Length=162;
    std::array<std::uint8_t,Length> bytes{};
    int size=-1;
    bool operator==(const PageBytes&) const = default;
    bool absent() const { return size<0; }
    std::uint64_t edition() const
    {
        if (size!=Length || !recognised()) return 0;
        std::uint64_t value=0;
        for (int i=0;i<8;++i) value|=std::uint64_t(bytes[10+i])<<(8*i);
        return value;
    }
    bool recognised() const
    {
        if (size==0) return true;
        if (size<0 || size>Length) return false;
        if (size==Length && std::all_of(bytes.begin(),bytes.end(),[](auto n){return !n;})) return true;
        // A truncated v1 header or an incomplete v1 record may be replaced
        // only if the other page has already been checked and decoded.
        constexpr std::array<std::uint8_t,10> prefix{'M','E','D','Z','N','I','K',0,1,0};
        const auto count=std::min(prefix.size(),std::size_t(size));
        return std::equal(prefix.begin(),prefix.begin()+count,bytes.begin());
    }
};
using Pair=std::array<PageBytes,2>;
using Names=std::array<std::wstring,2>;

struct Ticket
{
    Names names;
    Pair expected;
    PageBytes payload;
    std::uint64_t next=0;
    bool repair=false;
};
struct Answer
{
    Issue issue=Issue::Clear;
    // The writer may update its retry expectation only from its own still
    // locked handle. A third party's bytes are never adopted on retry.
    PageBytes own;
    bool observed=false;
};

inline Issue restore(const Pair& pages,const Ground& land,const Paths& paths,Diary& current)
{
    std::array<Diary,2> records{};
    for (std::size_t i=0;i<pages.size();++i)
    {
        const auto& row=pages[i];
        if (row.absent()) continue;
        auto& decoded=records[i];
        if (row.size==PageBytes::Length &&
            decoded.read({row.bytes.data(),row.bytes.size()},land,paths))
        {
            if ((decoded.generation&1)!=i) return Issue::Changed;
        }
        else if (!row.recognised()) return Issue::Unknown;
    }
    const auto a=records[0].generation,b=records[1].generation;
    if (a && b && (a>b?a-b:b-a)!=1) return Issue::Changed;
    if (!a && !b && (!pages[0].absent() || !pages[1].absent())) return Issue::Unknown;
    current=records[a>b?0:1];
    return Issue::Clear;
}

inline bool boundary(Page page,int pick,Act action)
{
    if (action!=Act::Use && action!=Act::Primary) return false;
    switch (page)
    {
        case Page::Confirm:case Page::Reset:return pick==0;
        case Page::Title:return pick==1 || pick==2 || pick==6;
        case Page::Pause:return pick==6;
        case Page::End:return pick==2;
        default:return false;
    }
}

// Single owner on the game thread. Dispatch receives only a value copy of
// the two expected pages, a validated payload, its generation and filenames.
// It has no reference to this queue, a world, a future callback or UObject.
template<class Dispatch>
class Journal
{
    struct Entry
    {
        Diary snapshot;
        PageBytes payload;
        std::uint32_t revision=0;
    };
    Names files;
    Pair expected;
    Entry item;
    Dispatch worker;
    bool staged=false,active=false,opened=false,repair=false;
    std::uint32_t requested=0,committed=0;
    Issue problem=Issue::Clear;
    Diary latest;

    Ticket job() const { return {files,expected,item.payload,item.snapshot.generation,repair}; }
    bool accept(const Answer& result)
    {
        const auto dest=std::size_t(item.snapshot.generation&1);
        if (result.issue!=Issue::Clear)
        {
            problem=result.issue;
            if (problem==Issue::Storage && result.observed)
            {
                expected[dest]=result.own;
                repair=true;
            }
            return false;
        }
        expected[dest]=item.payload;
        latest=item.snapshot;
        repair=false;
        committed=item.revision;
        staged=false;
        return true;
    }
    bool invalid()
    {
        problem=Issue::Invalid;
        return false;
    }
public:
    Journal()=default;
    Journal(const Journal&)=delete;
    Journal& operator=(const Journal&)=delete;
    ~Journal() { if (opened) pump(true); }

    Issue open(const Names& names,const Pair& pages,const Ground& land,const Paths& paths)
    {
        if (opened) return Issue::Changed;
        problem=restore(pages,land,paths,latest);
        if (problem==Issue::Clear)
        {
            files=names;
            expected=pages;
            // A damaged record that advertises a later generation is safe
            // to repair only because restore() found it invalid next to an
            // independently validated survivor. Retain the exact old bytes.
            repair=expected[(latest.generation+1)&1].edition()>latest.generation;
            opened=true;
        }
        return problem;
    }
    const Diary& confirmed() const { return latest; }
    std::uint32_t revision() const { return committed; }
    std::size_t pending() const { return staged?1:0; }
    Issue issue() const { return problem; }

    bool pump(bool drain)
    {
        if (!opened || problem!=Issue::Clear) return false;
        if (!staged) return true;
        if (!active)
        {
            // A boundary or a retry has no dependency on another game tick.
            if (drain) return accept(worker.run(job()));
            worker.start(job());
            active=true;
        }
        if (!drain && !worker.ready()) return true;
        const auto response=worker.finish();
        active=false;
        return accept(response);
    }
    bool retry()
    {
        if (!opened || !staged || active ||
            (problem!=Issue::Storage && problem!=Issue::Changed && problem!=Issue::Unknown))
            return false;
        problem=Issue::Clear;
        return pump(true);
    }
    bool submit(const Expedition& game,const Ground& land,bool force=false,bool barrier=false)
    {
        const bool wait=force || barrier;
        if (!pump(wait)) return false;
        const auto revisionNow=game.changes();
        if (revisionNow==requested && !force) return true;
        // At most one accepted snapshot can still be waiting for storage.
        // Another revision must observe the previous readback before replacing
        // the in-flight value. Ordinary movement never waits for a new job.
        if (staged && !pump(true)) return false;
        const Diary candidate{game.options,game.field,latest.generation+1};
        const auto raw=candidate.encode();
        Diary checked;
        if (raw.size()!=PageBytes::Length || !checked.read({raw.data(),raw.size()},land,game.paths()) ||
            checked.generation!=candidate.generation) return invalid();
        item.snapshot=checked;
        item.payload.size=PageBytes::Length;
        std::copy(raw.begin(),raw.end(),item.payload.bytes.begin());
        item.revision=revisionNow;
        requested=revisionNow;
        staged=true;
        return pump(wait);
    }
};
}

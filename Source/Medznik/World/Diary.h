#pragma once
#include "Expedition.h"

namespace basin
{
// Two alternating files. A write is committed only after the new generation
// round-trips. The reader can always fall back to the last complete record.
struct Diary
{
    Preferences preferences;
    Record record;
    std::uint64_t generation=0;
    std::vector<std::uint8_t> encode() const;
    bool read(Data block,const Ground& land,const Paths& paths);
};
}

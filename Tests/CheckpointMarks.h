#pragma once
// Private diagnostic build only. A single game-thread writer, no worker
// hooks and no disk output until the original replay has ended. The normal
// save path still runs while we observe it, including Write and Flush(true).
#include "CoreMinimal.h"

namespace MedznikProbe
{
struct FObservation
{
    int32 Shot=0, Frame=0;
    int32 Down=0, Up=0, Use=0, Checks=0, Files=0;
    double Prior=0, Begin=0, Input=0, Update=0, Audio=0, End=0;
    double Check=0, Opening=0, Opened=0, Written=0, Flushed=0, Closed=0;
    double Verified=0, Returned=0;
};

inline FObservation* Current=nullptr;

inline void Stamp(double FObservation::*Field)
{
    if (Current) Current->*Field=FPlatformTime::Seconds();
}

#if defined(MEDZNIK_PROBE_DRIVER)
inline FObservation Frames[1743]{};
inline int32 Used=0;
inline bool Invalid=false;

inline void Start(int32 Shot,int32 Frame)
{
    if (Current || Used>=1743) { Invalid=true; return; }
    Current=&Frames[Used++];
    Current->Shot=Shot;
    Current->Frame=Frame;
    Current->Begin=FPlatformTime::Seconds();
}

inline void Finish(int32 Frame,double Previous,double Now)
{
    if (!Current || Current->Frame!=Frame) { Invalid=true; return; }
    Current->Prior=Previous;
    Current->End=Now;
    Current=nullptr;
}

inline bool Print(FString& Out)
{
    if (Used!=1743 || Invalid || Current) return false;
    Out=TEXT("take_id,frame,e_down,e_up,use,checks,saved,interval_ms,gap_ms,input_ms,update_ms,")
        TEXT("save_ms,preflight_ms,open_ms,write_ms,flush_ms,close_ms,verify_ms,return_ms,audio_ms,tail_ms\n");
    int32 WrittenRows=0;
    for (const auto& O:Frames)
    {
        if (O.Frame<4) continue;
        if (!(O.Prior<=O.Begin && O.Begin<=O.Input && O.Input<=O.Check &&
              O.Check<=O.Returned && O.Returned<=O.Update && O.Update<=O.Audio && O.Audio<=O.End))
            return false;
        if (O.Checks!=1 || O.Files>1 || O.Down!=O.Up || O.Down!=O.Use || O.Down>1) return false;
        if (O.Files && !(O.Check<=O.Opening && O.Opening<=O.Opened && O.Opened<=O.Written &&
                         O.Written<=O.Flushed && O.Flushed<=O.Closed && O.Closed<=O.Verified &&
                         O.Verified<=O.Returned)) return false;
        Out+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d"),O.Shot,O.Frame,O.Down,O.Up,O.Use,O.Checks,O.Files);
        auto Ms=[&Out](double From,double To){ Out+=FString::Printf(TEXT(",%.5f"),1000.*(To-From)); };
        Ms(O.Prior,O.End);
        Ms(O.Prior,O.Begin);
        Ms(O.Begin,O.Input);
        Ms(O.Input,O.Update);
        Ms(O.Check,O.Returned);
        if (O.Files)
        {
            Ms(O.Check,O.Opening);
            Ms(O.Opening,O.Opened);
            Ms(O.Opened,O.Written);
            Ms(O.Written,O.Flushed);
            Ms(O.Flushed,O.Closed);
            Ms(O.Closed,O.Verified);
            Ms(O.Verified,O.Returned);
        }
        else
        {
            Out+=TEXT(",0,0,0,0,0,0,0");
        }
        Ms(O.Update,O.Audio);
        Ms(O.Audio,O.End);
        Out+=TEXT("\n");
        ++WrittenRows;
    }
    return WrittenRows==1679;
}
#endif
}

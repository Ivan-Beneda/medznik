#include "Fieldwork.h"
#include "AlpineMode.h"
#include "HAL/FileManager.h"
#include "Engine/Engine.h"
#include "Scalability.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace
{
FKey PhysicalKey(basin::Act Action)
{
    using A=basin::Act;
    switch (Action)
    {
        case A::Use:return EKeys::E;
        case A::Right:return EKeys::Right;
        case A::Left:return EKeys::Left;
        case A::Up:return EKeys::Up;
        case A::Down:return EKeys::Down;
        case A::Back:return EKeys::Escape;
        case A::Survey:return EKeys::T;
        case A::Map:return EKeys::M;
        case A::Book:return EKeys::J;
        case A::Pack:return EKeys::I;
        case A::Hint:return EKeys::H;
        case A::Light:return EKeys::L;
        case A::Home:return EKeys::Home;
        case A::Focus:return EKeys::F;
        case A::ZoomIn:return EKeys::MouseScrollUp;
        case A::ZoomOut:return EKeys::MouseScrollDown;
        case A::Primary:return EKeys::LeftMouseButton;
        case A::Auxiliary:return EKeys::RightMouseButton;
        case A::Language:return EKeys::F2;
        case A::Next:return EKeys::Q;
        case A::Mark:return EKeys::N;
        default:return EKeys::Invalid;
    }
}
}
void FFieldwork::TrialSetup()
{
    const TCHAR* Args=FCommandLine::Get();
    FString User,Requested;
    if (!bOffscreen || !FParse::Param(Args,TEXT("Unattended")) ||
        !FParse::Value(Args,TEXT("UserDir="),User) || User.IsEmpty() ||
        !FParse::Value(Args,TEXT("FieldRehearsal="),Requested)) return;
    static const TCHAR* Names[]={TEXT("Basic"),TEXT("Rescue"),TEXT("Alternative"),TEXT("Full"),
        TEXT("SaveAtA"),TEXT("ContinueA"),TEXT("Winter"),TEXT("Menus"),TEXT("Arrive"),TEXT("Reader"),TEXT("Afterword"),
        TEXT("Rushes"),TEXT("Flurries")};
    static_assert(UE_ARRAY_COUNT(Names)==int32(basin::Trial::None));
    for (int32 I=0;I<int32(UE_ARRAY_COUNT(Names));++I)
        if (Requested==Names[I]) TrialName=basin::Trial(I);
    if (TrialName==basin::Trial::None) { FPlatformMisc::RequestExit(false); return; }
    TrialFolder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("SurveyProof")/Requested);
    if (FPaths::DirectoryExists(TrialFolder) || !IFileManager::Get().MakeDirectory(*TrialFolder,true))
    {
        UE_LOG(LogTemp,Error,TEXT("MEDZNIK proof requires a fresh trial directory"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    Game.options.english=FParse::Param(Args,TEXT("FieldEnglish"));
    int32 Quality=-1;
    if (FParse::Value(Args,TEXT("FieldQuality="),Quality) && Quality>=0 && Quality<=3)
        Game.options.quality=Quality;
    if (FParse::Param(Args,TEXT("FieldLargeText"))) Game.options.text=2;
    bMovie=TrialName==basin::Trial::Rushes || TrialName==basin::Trial::Flurries;
    bTiming=bMovie && FParse::Param(Args,TEXT("FieldTiming"));
    bContacts=bMovie && !bTiming && FParse::Param(Args,TEXT("FieldContacts"));
    if (bTiming) Durations=TEXT("take,frame,milliseconds\n");
    if (GEngine) GEngine->SetMaxFPS(30.f);
    Exercise=MakeUnique<basin::Rehearsal>(Game,Terrain,TrialName);
    UE_LOG(LogTemp,Display,TEXT("MEDZNIK proof start %s restored %d"),*Requested,bRecovered);
}

void FFieldwork::Simulate(const FKey& Key,EInputEvent Type,float Amount)
{
    TGuardValue<bool> Input(bScriptEvent,true);
    auto Event=FInputKeyEventArgs::CreateSimulated(Key,Type,Amount,1);
    Controller.InputKey(Event);
    ++TrialPresses;
}

void FFieldwork::TrialEnd(bool bSuccess,const TCHAR* Reason)
{
    if (bProofDone) return;
    if (!SealSound()) bSuccess=false;
    bProofDone=true;
    using T=basin::Trial;
    using E=basin::Ending;
    if (!SaveBook(true)) bSuccess=false;
    const auto& R=Game.field;
    switch (TrialName)
    {
        case T::Full:
            bSuccess &= R.verdict==E::Inquiry && R.book.total()==12 && Game.extraProof()==16 && R.matchingHeel()
                && R.has(basin::Fact::LoadTest) && R.has(basin::Fact::Amber);
            break;
        case T::ContinueA:bSuccess &= bRecovered && R.verdict==E::Freeze;break;
        case T::SaveAtA:bSuccess &= R.goal()==basin::Goal::SecondSight;break;
        case T::Basic:bSuccess &= R.verdict==E::Freeze;break;
        case T::Alternative:bSuccess &= R.verdict==E::Spur;break;
        case T::Rescue:bSuccess &= R.verdict==E::Relief;break;
        case T::Winter:bSuccess &= bRecovered && R.winter && R.verdict==E::Spur && R.crossing().count==3;break;
        case T::Menus:bSuccess &= Game.options.reduced && Game.options.contrast;break;
        case T::Arrive:bSuccess &= R.has(basin::Fact::Case);break;
        case T::Rushes:
            bSuccess &= bRecording && Take.IsEmpty() && TakeCount==16 && MovieFrame>1400 &&
                R.has(basin::Fact::Amber) && R.has(basin::Fact::LoadTest) && R.crossing().valid &&
                R.current() && Game.page==basin::Page::Walk;
            break;
        case T::Flurries:
            bSuccess &= bRecording && Take.IsEmpty() && TakeCount==3 && MovieFrame>250 &&
                bRecovered && R.winter && R.book.total()==1 && R.current() && Game.page==basin::Page::Walk;
            break;
        case T::Afterword:
            bSuccess &= bRecovered && !R.current() && Game.page==basin::Page::Walk &&
                R.eligible(R.verdict) && ShotCount>=5 && ShownRuling==int(R.verdict);
            break;
        case T::Reader:
            bSuccess &= Game.page==basin::Page::Credits && R.verdict!=E::None && R.has(basin::Fact::Original);
            break;
        default:bSuccess=false;
    }
    if (bTiming)
    {
        const auto Times=TrialFolder/TEXT("Intervals.csv");
        FString Reopened;
        bSuccess &= ShotCount==0 && Intervals==MovieFrame-TakeCount*4 &&
            !FPaths::FileExists(Times) &&
            FFileHelper::SaveStringToFile(Durations,*Times,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) &&
            FFileHelper::LoadFileToString(Reopened,*Times) && Reopened==Durations;
    }
    bSuccess &= bReady && !bProofError && ProofWidth>0 && ProofHeight>0;
    FString Report=FString::Printf(TEXT("result %s\nreason %s\nstep %d\npage %d\nstop %d\nposition %.4f %.4f\n")
        TEXT("language %s\nobservations %d\nfinds %d\nverdict %d\nrestored %d\nmetres %.3f\n")
        TEXT("simulated_seconds %.3f\ninput_events %d\nmotion_steps %d\nexposures %d\nrevision %llu\n"),
        bSuccess?TEXT("PASS"):TEXT("FAIL"),Reason,Exercise->index(),int32(Game.page),int32(Game.stop()),
        R.at.x,R.at.y,Game.options.english?TEXT("en"):TEXT("sk"),R.book.total(),Game.extraProof(),int32(R.verdict),
        bRecovered,R.steps,R.seconds,TrialPresses,MotionCount,ShotCount,uint64(Saved.generation));
    const auto Levels=Scalability::GetQualityLevels();
    Report+=FString::Printf(TEXT("width %d\nheight %d\nquality %d\nscale %.1f\n")
        TEXT("shadows %d\ngi %d\nreflections %d\ntext %d\nintervals %d\n"),
        ProofWidth,ProofHeight,Game.options.quality,double(Levels.ResolutionQuality),Levels.ShadowQuality,
        Levels.GlobalIlluminationQuality,Levels.ReflectionQuality,Game.options.text,Intervals);
    if (TrialName==T::Reader)
        Report+=FString::Printf(TEXT("input_seconds %.3f\nimage_reviews %d\n"),ReaderClock,ReaderChunk);
    if (bMovie)
    {
        Report+=FString::Printf(TEXT("movie_frames %d\ncontacts %d\n"),MovieFrame,bContacts);
        Report+=TakeList;
    }
    const auto File=TrialFolder/TEXT("Result.txt");
    FString Verification;
    if (!FPaths::FileExists(File) && FFileHelper::SaveStringToFile(Report,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        && FFileHelper::LoadFileToString(Verification,*File) && Report==Verification)
    {
        UE_LOG(LogTemp,Display,TEXT("MEDZNIK proof %s inputs %d"),bSuccess?TEXT("PASS"):TEXT("FAIL"),TrialPresses);
    }
    else
    {
        UE_LOG(LogTemp,Error,TEXT("MEDZNIK proof unreadable"));
    }
    ResultDelay=8;
}

bool FFieldwork::Splice(const char* Label)
{
    if (!bMovie || !bRecording || !PendingFrame.IsEmpty()) return false;
    if (Label)
    {
        if (!Take.IsEmpty() || TakeCount>=24) return false;
        Take=ANSI_TO_TCHAR(Label);
        StartFrame=MovieFrame;
        StartSample=Tape.Num()/4+FMath::RoundToInt(SoundRemainder);
        LeadIn=23;
        return true;
    }
    const int32 Count=MovieFrame-StartFrame;
    const int32 EndSample=Tape.Num()/4+FMath::RoundToInt(SoundRemainder);
    if (Take.IsEmpty() || Count<12 || FMath::Abs((EndSample-StartSample)*3-Count*3200)>3)
        return false;
    TakeList+=FString::Printf(TEXT("take %s %d %d %d\n"),*Take,StartFrame,Count,StartSample);
    ++TakeCount;
    Take.Reset();
    return true;
}

void FFieldwork::Expose()
{
    if (MovieFrame>2400) { bProofError=true; return; }
    const int32 Frame=MovieFrame++;
    if (bTiming)
    {
        // Interval measured on the game thread, including the frame cap.
        // No readback, file IO, wall-clock time or machine ID per sample.
        const double Now=FPlatformTime::Seconds();
        if (Frame-StartFrame>=4)
        {
            Durations+=FString::Printf(TEXT("%s,%d,%.5f\n"),*Take,Frame-StartFrame,1000.*(Now-FrameStart));
            ++Intervals;
        }
        FrameStart=Now;
        return;
    }
    if (bContacts && (Frame-StartFrame)%15!=0) return;
    PendingFrame=TrialFolder/FString::Printf(TEXT("Frame%05d.png"),Frame);
    if (FPaths::FileExists(PendingFrame) || FScreenshotRequest::IsScreenshotRequested())
        { bProofError=true; return; }
    FScreenshotRequest::RequestScreenshot(PendingFrame,false,false);
    ++ShotCount;
}

void FFieldwork::TrialStep()
{
    using I=basin::Instruction;
    if (bProofDone)
    {
        if (--ResultDelay<=0) FPlatformMisc::RequestExit(false);
        return;
    }
    // The test camera can hold the world still between updates. Keep the
    // acknowledgement current while waiting for a still or Reader command.
    if (WritingSince && !BookBlocked() && (Settle>0 || TrialName==basin::Trial::Reader))
        SaveBook();
    if (Frames<125) return;
    if (Frames>(TrialName==basin::Trial::Reader?144000u:24000u) || !bReady || bProofError) { TrialEnd(false,TEXT("initialisation or save")); return; }
    if (LeadIn>0) { --LeadIn; return; }
    if (!PendingFrame.IsEmpty())
    {
        if (IFileManager::Get().FileSize(*PendingFrame)<4096)
            { TrialEnd(false,TEXT("missing movie frame")); return; }
        PendingFrame.Reset();
    }
    if (Settle>0)
    {
        if (--Settle==6)
        {
            if (FPaths::FileExists(PendingShot)) { TrialEnd(false,TEXT("duplicate exposure")); return; }
            FScreenshotRequest::RequestScreenshot(PendingShot,false,false);
            ++ShotCount;
        }
        if (!Settle && IFileManager::Get().FileSize(*PendingShot)<4096)
            TrialEnd(false,TEXT("missing exposure"));
        return;
    }
    if (TrialName==basin::Trial::Reader)
    {
        ReadControls();
        return;
    }
    // Accelerate the walk between photographs, retaining each controller
    // event and collision step. The game state has no rehearsal setters.
    for (int32 Count=0;Count<40;++Count)
    {
        const auto Step=Exercise->command();
        if (Step.type==I::Error) { TrialEnd(false,ANSI_TO_TCHAR(Step.label)); return; }
        if (Step.type==I::Finish) { TrialEnd(true,TEXT("end of itinerary")); return; }
        if (Step.type==I::Splice)
        {
            if (!Splice(Step.label)) { TrialEnd(false,TEXT("invalid recording mark")); return; }
            if (LeadIn) return;
            continue;
        }
        if (Step.type==I::Picture)
        {
            PendingShot=TrialFolder/(FString(ANSI_TO_TCHAR(Step.label))+TEXT(".png"));
            Settle=51;
            return;
        }
        if (Step.type==I::Press)
        {
            const auto Key=PhysicalKey(Step.key);
            if (!Key.IsValid()) { TrialEnd(false,TEXT("unmapped key")); return; }
            Simulate(Key,IE_Pressed);
            Simulate(Key,IE_Released,0);
        }
        else if (Step.type==I::Mouse)
        {
            const double Unit=DegreesPerUnit();
            Simulate(EKeys::MouseX,IE_Axis,float(Step.x/Unit));
            Simulate(EKeys::MouseY,IE_Axis,float(Step.y/Unit)*(Game.options.invert ? -1.f : 1.f));
        }
        else if (Step.type==I::Forward)
        {
            Simulate(EKeys::W,IE_Pressed);
            if (Step.sprint) Simulate(EKeys::LeftShift,IE_Pressed);
            ++MotionCount;
        }
        const bool Rolling=!Take.IsEmpty();
        const double Dt=Rolling?1./30.:Step.dt;
        Update(float(Dt));
        if (bRecording) PrintSound(!Rolling && Step.type==I::Press?.082:Dt);
        if (Step.type==I::Forward)
        {
            if (Step.sprint) Simulate(EKeys::LeftShift,IE_Released,0);
            Simulate(EKeys::W,IE_Released,0);
        }
        if (Rolling) { Expose(); return; }
    }
}

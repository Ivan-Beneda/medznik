#include "Fieldwork.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

namespace
{
// Reader is an opt-in, local, offscreen test only. No desktop events,
// travel commands, console access or direct simulation state writes.
const FKey* ReaderKey(const FString& Label)
{
    struct KeyName { const TCHAR* Name; const FKey* Key; };
    static const KeyName List[]={
        {TEXT("W"),&EKeys::W},{TEXT("A"),&EKeys::A},{TEXT("S"),&EKeys::S},{TEXT("D"),&EKeys::D},
        {TEXT("M"),&EKeys::M},{TEXT("J"),&EKeys::J},{TEXT("I"),&EKeys::I},{TEXT("N"),&EKeys::N},
        {TEXT("F"),&EKeys::F},{TEXT("T"),&EKeys::T},{TEXT("H"),&EKeys::H},{TEXT("Q"),&EKeys::Q},
        {TEXT("E"),&EKeys::E},{TEXT("L"),&EKeys::L},{TEXT("R"),&EKeys::R},
        {TEXT("UP"),&EKeys::Up},{TEXT("DOWN"),&EKeys::Down},
        {TEXT("LEFT"),&EKeys::Left},{TEXT("RIGHT"),&EKeys::Right},
        {TEXT("IN"),&EKeys::MouseScrollUp},{TEXT("OUT"),&EKeys::MouseScrollDown},
        {TEXT("LMB"),&EKeys::LeftMouseButton},{TEXT("RMB"),&EKeys::RightMouseButton},
        {TEXT("TAB"),&EKeys::Tab},{TEXT("F2"),&EKeys::F2},{TEXT("ESC"),&EKeys::Escape},
        {TEXT("SPACE"),&EKeys::SpaceBar},{TEXT("SHIFT"),&EKeys::LeftShift},{TEXT("ENTER"),&EKeys::Enter},
        {TEXT("PADLT"),&EKeys::Gamepad_LeftTrigger},{TEXT("PADRT"),&EKeys::Gamepad_RightTrigger},
        {TEXT("PADLS"),&EKeys::Gamepad_LeftThumbstick},{TEXT("PADSTART"),&EKeys::Gamepad_Special_Right},
        {TEXT("PADU"),&EKeys::Gamepad_DPad_Up},{TEXT("PADD"),&EKeys::Gamepad_DPad_Down},
        {TEXT("PADL"),&EKeys::Gamepad_DPad_Left},{TEXT("PADR"),&EKeys::Gamepad_DPad_Right},
        {TEXT("PADA"),&EKeys::Gamepad_FaceButton_Bottom},{TEXT("PADB"),&EKeys::Gamepad_FaceButton_Right},
        {TEXT("PADX"),&EKeys::Gamepad_FaceButton_Left},{TEXT("PADY"),&EKeys::Gamepad_FaceButton_Top},
        {TEXT("PADEYE"),&EKeys::Gamepad_RightThumbstick},{TEXT("PADM"),&EKeys::Gamepad_Special_Left},
        {TEXT("PADRB"),&EKeys::Gamepad_RightShoulder},{TEXT("PADLB"),&EKeys::Gamepad_LeftShoulder}
    };
    for (const auto& Entry:List) if (Label==Entry.Name) return Entry.Key;
    return nullptr;
}
}

bool FFieldwork::ReadMovement(const FString& Text)
{
    TArray<FString> Rows;
    Text.ParseIntoArrayLines(Rows,true);
    if (!Rows.Num() || Rows.Num()>90) return false;
    int32 Total=0;
    for (const auto& Row:Rows)
    {
        TArray<FString> Parts;
        Row.ParseIntoArrayWS(Parts);
        if (!Parts.Num() || Parts.Num()>4 || Parts.Num()==3) return false;
        FReaderAction Item;
        const auto Label=Parts[0].ToUpper();
        Item.bFinish=Label==TEXT("DONE");
        Item.bPointer=Label==TEXT("CLICK");
        Item.bMove=Label==TEXT("MOVE");
        Item.bLook=Label==TEXT("LOOK");
        const bool Stick=Item.bMove || Item.bLook;
        if ((Item.bPointer || Stick) && Parts.Num()!=4) return false;
        if (Parts.Num()>=2)
        {
            if (!LexTryParseString(Item.Frames,*Parts[1]) || Item.Frames<1 || Item.Frames>1800)
                return false;
        }
        Total+=Item.Frames;
        if (Total>3600) return false;
        if (Parts.Num()==4)
        {
            if (!LexTryParseString(Item.MouseX,*Parts[2]) || !LexTryParseString(Item.MouseY,*Parts[3]) ||
                !FMath::IsFinite(Item.MouseX) || !FMath::IsFinite(Item.MouseY) ||
                FMath::Abs(Item.MouseX)>6000 || FMath::Abs(Item.MouseY)>6000) return false;
        }
        if (Stick)
        {
            if (FMath::Abs(Item.MouseX)>1 || FMath::Abs(Item.MouseY)>1) return false;
        }
        else if (Item.bPointer) Item.Keys.Add(EKeys::LeftMouseButton);
        else if (!Item.bFinish && Label!=TEXT("WAIT"))
        {
            TArray<FString> Keys;
            Label.ParseIntoArray(Keys,TEXT("+"),true);
            if (!Keys.Num() || Keys.Num()>5) return false;
            for (const auto& Key:Keys)
            {
                const auto* Mapped=ReaderKey(Key);
                if (!Mapped) return false;
                Item.Keys.Add(*Mapped);
            }
        }
        ReadQueue.Add(MoveTemp(Item));
    }
    return true;
}

void FFieldwork::ReadControls()
{
    if (!bOffscreen || ReaderChunk>500) { TrialEnd(false,TEXT("reader limit")); return; }
    if (ReaderIndex>=ReadQueue.Num())
    {
        if (ReaderIdle==0)
        {
            ReadQueue.Reset();
            ReaderIndex=0;
            PendingShot=TrialFolder/FString::Printf(TEXT("View%03d.png"),ReaderChunk);
            Settle=17;
            ReaderIdle=FPlatformTime::Seconds();
            return;
        }
        const auto Now=FPlatformTime::Seconds();
        if (Now-ReaderIdle>480.) { TrialEnd(false,TEXT("reader idle")); return; }
        const auto Stem=TrialFolder/FString::Printf(TEXT("Input%03d"),ReaderChunk);
        if (IFileManager::Get().FileSize(*(Stem+TEXT(".ok")))!=1)
        {
            FPlatformProcess::SleepNoStats(.124f);
            return;
        }
        FString Chunk;
        const auto Input=Stem+TEXT(".txt");
        const auto Size=IFileManager::Get().FileSize(*Input);
        if (Size<1 || Size>8192 || !FFileHelper::LoadFileToString(Chunk,*Input) || !ReadMovement(Chunk))
        {
            TrialEnd(false,TEXT("reader input"));
            return;
        }
        ReaderIdle=0;
        ++ReaderChunk;
    }
    const auto& Action=ReadQueue[ReaderIndex];
    if (Action.bFinish)
    {
        TrialEnd(true,TEXT("end of reader session"));
        return;
    }
    if (ReaderFrame==0)
    {
        TGuardValue<bool> PointerScope(bExamPointer,Action.bPointer);
        if (Action.bPointer) Pointer=FVector2D(Action.MouseX,Action.MouseY);
        for (const auto& Key:Action.Keys) Simulate(Key,IE_Pressed);
    }
    if (Action.bMove || Action.bLook)
    {
        Simulate(Action.bMove ? EKeys::Gamepad_LeftX : EKeys::Gamepad_RightX,IE_Axis,Action.MouseX);
        Simulate(Action.bMove ? EKeys::Gamepad_LeftY : EKeys::Gamepad_RightY,IE_Axis,Action.MouseY);
    }
    else if (!Action.bPointer)
    {
        const float A=float(ReaderFrame)/Action.Frames;
        const float B=float(ReaderFrame+1)/Action.Frames;
        auto Ramp=[](float T){ return T*T*(3.f-2.f*T); };
        const float Step=Ramp(B)-Ramp(A);
        if (Action.MouseX!=0) Simulate(EKeys::MouseX,IE_Axis,Action.MouseX*Step);
        if (Action.MouseY!=0) Simulate(EKeys::MouseY,IE_Axis,Action.MouseY*Step);
    }
    constexpr double Dt=1./30.;
    Update(float(Dt));
    ++MotionCount;
    if (bRecording) PrintSound(Dt);
    ReaderClock+=Dt;
    if (++ReaderFrame>=Action.Frames)
    {
        if (Action.bMove || Action.bLook)
        {
            Simulate(Action.bMove ? EKeys::Gamepad_LeftX : EKeys::Gamepad_RightX,IE_Axis,0);
            Simulate(Action.bMove ? EKeys::Gamepad_LeftY : EKeys::Gamepad_RightY,IE_Axis,0);
        }
        for (const auto& Key:Action.Keys) Simulate(Key,IE_Released,0);
        ++ReaderIndex;
        ReaderFrame=0;
    }
}

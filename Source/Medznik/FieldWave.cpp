#include "FieldWave.h"
#include "Fieldwork.h"
#include "AlpineMode.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

UFieldWave::UFieldWave(const FObjectInitializer& Init) : Super(Init)
{
    NumChannels=2;
    Duration=INDEFINITELY_LOOPING_DURATION;
    SoundGroup=SOUNDGROUP_Effects;
    bLooping=false;
    bCanProcessAsync=true;
    bProcedural=true;
    VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
}

bool UFieldWave::Open()
{
    SetSampleRate(basin::FieldSound::Rate);
    const TCHAR* Beds[]={TEXT("Larch"),TEXT("Shore"),TEXT("Squall"),TEXT("Stove")};
    const auto Folder=FPaths::ProjectContentDir()/TEXT("Survey/Ambience");
    for (int32 I=0;I<UE_ARRAY_COUNT(Beds);++I)
    {
        TArray<uint8> Samples;
        const auto Path=Folder/(FString(Beds[I])+TEXT(".wav"));
        if (!FFileHelper::LoadFileToArray(Samples,*Path) ||
            !Mixer.load(I,{Samples.GetData(),std::size_t(Samples.Num())})) return false;
    }
    return Mixer.prepare();
}
void UFieldWave::Apply(const basin::Expedition& Game) { Mixer.send(Game); }
bool UFieldWave::Stopping() { return Mixer.shutdown(); }

int32 UFieldWave::OnGeneratePCMAudio(TArray<uint8>& OutAudio,int32 NumSamples)
{
    if (NumSamples<=0 || NumSamples>1048576) return 0;
    OutAudio.SetNumUninitialized(NumSamples*2,EAllowShrinking::No);
    Mixer.render(reinterpret_cast<int16*>(OutAudio.GetData()),NumSamples/2);
    if (NumSamples%2) FMemory::Memzero(OutAudio.GetData()+(NumSamples-1)*2,2);
    return NumSamples;
}

void FFieldwork::OpenSound()
{
    const auto* Args=FCommandLine::Get();
    bRecording=Exercise && bOffscreen && FParse::Param(Args,TEXT("FieldAudioProof")) &&
        FParse::Param(Args,TEXT("NoSound"));
    if ((FParse::Param(Args,TEXT("NoSound")) || bOffscreen) && !bRecording) return;
    Wave=NewObject<UFieldWave>(&Host);
    Host.Kept.Add(Wave);
    if (!Wave || !Wave->Open())
    {
        UE_LOG(LogTemp,Error,TEXT("MEDZNIK incomplete sound bed"));
        if (bRecording) bProofError=true;
        Wave=nullptr;
        return;
    }
    Wave->Apply(Game);
    if (bRecording)
    {
        PrintSound(.69);
        return;
    }
    if (!Host.GetWorld() || !Host.GetWorld()->AllowAudioPlayback())
    {
        Wave=nullptr;
        return;
    }
    Receiver=NewObject<UAudioComponent>(&Host);
    Receiver->bAutoActivate=false;
    Receiver->bAutoDestroy=false;
    Receiver->bAllowSpatialization=false;
    Receiver->bIsUISound=true;
    Receiver->SetSound(Wave);
    Receiver->RegisterComponent();
    Receiver->FadeIn(.28f);
}
void FFieldwork::AudioUpdate()
{
    if (Wave && !bRecording && !bQuit) Wave->Apply(Game);
    Game.sounds.clear();
}
void FFieldwork::FadeSound()
{
    if (Wave && !bRecording && Wave->Running()) Wave->Stopping();
    if (Receiver) Receiver->FadeOut(.23f,0.f);
}

void FFieldwork::PrintSound(double Seconds)
{
    if (!bRecording || !Wave || bProofDone || bProofError) return;
    // The test sink uses Unreal's real procedural callback without opening
    // a hardware endpoint, capturing input or changing the system volume.
    const bool Changed=!Game.sounds.empty();
    SoundRemainder+=Seconds*basin::FieldSound::Rate;
    if (Changed || SoundRemainder>=512.) Wave->Apply(Game);
    Game.sounds.clear();
    while (SoundRemainder>=512.)
    {
        if (Tape.Num()>256*1024*1024)
        {
            bProofError=true;
            return;
        }
        const int32 At=Tape.AddUninitialized(2048);
        if (Wave->GeneratePCMData(Tape.GetData()+At,1024)!=2048)
        {
            bProofError=true;
            return;
        }
        SoundRemainder-=512.;
    }
}
bool FFieldwork::SealSound()
{
    if (!bRecording) return true;
    if (!Wave || bProofError || Wave->Overflow() || !Wave->Stopping()) return false;
    PrintSound(.45);
    if (Wave->Running() || bProofError || Tape.Num()<8192) return false;
    const auto Path=TrialFolder/TEXT("Field.s16le");
    bool Signal=false;
    for (int I=0;I<Tape.Num();++I)
    {
        Signal|=Tape[I]!=0;
        if (I>=Tape.Num()-1024 && Tape[I]) return false;
    }
    TArray<uint8> Echo;
    return Signal && !FPaths::FileExists(Path) && FFileHelper::SaveArrayToFile(Tape,*Path) &&
        FFileHelper::LoadFileToArray(Echo,*Path) && Echo==Tape;
}

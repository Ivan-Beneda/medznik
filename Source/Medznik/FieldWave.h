#pragma once
#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "World/Listening.h"
#include "FieldWave.generated.h"

// The wave owns the rendering state for the lifetime of Unreal's audio
// callback. The game thread publishes snapshots, never actor pointers.
UCLASS(Transient)
class UFieldWave : public USoundWaveProcedural
{
    GENERATED_BODY()
    basin::FieldSound Mixer;
public:
    UFieldWave(const FObjectInitializer& Init);
    bool Open();
    void Apply(const basin::Expedition& Game);
    bool Stopping();
    bool Running() const { return Mixer.alive(); }
    int32 Overflow() const { return int32(Mixer.dropped()); }
    virtual int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio,int32 NumSamples) override;
};

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "AlpineMode.generated.h"

class UCameraComponent;
class FFieldwork;

UCLASS()
class AAlpineMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AAlpineMode();
};

// The world root remains at the datum. The observer moves independently in
// the measured coordinates, which avoids hundreds of separate ticking actors.
UCLASS()
class ASurveyor : public APawn
{
    GENERATED_BODY()
public:
    ASurveyor();
    UPROPERTY(Transient)
    TObjectPtr<UCameraComponent> Eyes;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UObject>> Kept;
};

UCLASS()
class AFieldController : public APlayerController
{
    GENERATED_BODY()
public:
    AFieldController();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PlayerTick(float Delta) override;
    virtual bool InputKey(const FInputKeyEventArgs& Event) override;
    virtual void FlushPressedKeys() override;
    TSharedPtr<FFieldwork> Session;
};

UCLASS()
class AFieldNotes : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

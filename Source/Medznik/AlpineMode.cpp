#include "AlpineMode.h"
#include "Fieldwork.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerInput.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

AAlpineMode::AAlpineMode()
{
    DefaultPawnClass = nullptr;
    PlayerControllerClass = AFieldController::StaticClass();
    HUDClass = AFieldNotes::StaticClass();
    bStartPlayersAsSpectators = false;
}

ASurveyor::ASurveyor()
{
    PrimaryActorTick.bCanEverTick = false;
    auto* Frame = CreateDefaultSubobject<USceneComponent>(TEXT("Datum"));
    Frame->SetMobility(EComponentMobility::Static);
    SetRootComponent(Frame);
    Eyes = CreateDefaultSubobject<UCameraComponent>(TEXT("Observer"));
    Eyes->SetupAttachment(Frame);
    Eyes->SetMobility(EComponentMobility::Movable);
    Eyes->bUsePawnControlRotation = false;
    Eyes->bConstrainAspectRatio = false;
    Eyes->bOverrideAspectRatioAxisConstraint = true;
    Eyes->AspectRatioAxisConstraint = AspectRatio_MaintainYFOV;
    Eyes->SetEnableFirstPersonFieldOfView(true);
    Eyes->SetEnableFirstPersonScale(true);
    Eyes->SetFirstPersonFieldOfView(69.f);
    Eyes->SetFirstPersonScale(.48f);

    auto& Post = Eyes->PostProcessSettings;
    Post.bOverride_AutoExposureMethod = true;
    Post.AutoExposureMethod = AEM_Manual;
    Post.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
    Post.AutoExposureApplyPhysicalCameraExposure = false;
    Post.bOverride_AutoExposureBias = true;
    Post.AutoExposureBias = 0;
    Post.bOverride_BloomIntensity = true;
    Post.BloomIntensity = .27f;
    Post.bOverride_VignetteIntensity = true;
    Post.VignetteIntensity = .21f;
    Post.bOverride_MotionBlurAmount = true;
    Post.MotionBlurAmount = 0;
}

AFieldController::AFieldController()
{
    bAutoManageActiveCameraTarget = false;
    bShowMouseCursor = false;
}

void AFieldController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalPlayerController()) return;
    FActorSpawnParameters Spec;
    Spec.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Body = GetWorld()->SpawnActor<ASurveyor>(FVector::ZeroVector,FRotator::ZeroRotator,Spec);
    if (!Body) { FPlatformMisc::RequestExit(false); return; }
    Possess(Body);
    SetViewTarget(Body);
    if (!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
        SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    Session = MakeShared<FFieldwork>(*Body,*this);
    Session->Begin();
}

void AFieldController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Session) { Session->Close(); Session.Reset(); }
    Super::EndPlay(Reason);
}

void AFieldController::PlayerTick(float Delta)
{
    Super::PlayerTick(Delta);
    if (Session) Session->Tick(Delta);
}

bool AFieldController::InputKey(const FInputKeyEventArgs& Event)
{
    if (Session && Session->Key(Event)) return true;
    return Super::InputKey(Event);
}

void AFieldController::FlushPressedKeys()
{
    Super::FlushPressedKeys();
    if (Session) Session->Release();
}

void AFieldNotes::DrawHUD()
{
    Super::DrawHUD();
    auto* PC = Cast<AFieldController>(GetOwningPlayerController());
    if (PC && PC->Session && Canvas) PC->Session->Draw(*this,Canvas->SizeX,Canvas->SizeY);
}

FFieldwork::FFieldwork(ASurveyor& Body, AFieldController& Manager) : Host(Body), Controller(Manager) {}

void FFieldwork::Begin()
{
#if WITH_EDITOR
    FParse::Value(FCommandLine::Get(),TEXT("FieldScout="),Scout);
#endif
    bOffscreen=FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
    Land();
    Populate();
    Service();
    ReadBook();
    Game.title();
    TrialSetup();
    OpenSound();
    Daylight();
    Precipitation();
    Look(FVector(-106,28,9.09), -24, 4, 79);
    UE_LOG(LogTemp, Display, TEXT("MEDZNIK begin %d assets %d surfaces ready %d"),Library.Num(),Paint.Num(),bReady);
}

void FFieldwork::Look(FVector Metres, float Yaw, float Pitch, float FoV)
{
    Host.Eyes->SetWorldLocationAndRotation(Metres * 100, FRotator(Pitch, Yaw, 0));
    Host.Eyes->SetFieldOfView(FoV);
}

void FFieldwork::Close()
{
#if WITH_EDITOR
    if (!Scout.IsEmpty()) return;
#endif
    if (!bQuit) FadeSound();
    if (!bProofDone && Game.field.active) SaveBook(true);
}

void FFieldwork::Tick(float Delta)
{
    ++Frames;
#if WITH_EDITOR
    if (!Scout.IsEmpty()) { Wind(Delta); Inspect(); return; }
#endif
    if (bQuit)
    {
        ExitDelay+=Delta;
        if (ExitDelay>=.33f) FPlatformMisc::RequestExit(false);
        return;
    }
    if (Exercise) TrialStep();
    else Update(Delta);
    if (Game.quit && !bQuit)
    {
        bQuit=true;
        SaveBook(true);
        FadeSound();
    }
    RenderWorld(bMovie ? 1.f/30.f : Delta);
}

void FFieldwork::RenderWorld(float Delta)
{
    ApplyPreferences();
    Pose();
    Apparatus(Delta);
    const float Clock=Game.live() ? float(Game.field.seconds) : -2.f;
    if (LastWeather!=Clock && (FMath::Abs(Clock-LastWeather)>.16f || Clock<0))
    {
        const auto Air=Game.weather();
        Weather(float(Air.hour),float(Air.rain),float(Air.dusk),float(Air.snow));
        LastWeather=Clock;
    }
    if (!Game.options.reduced && (Game.live() || Game.page==basin::Page::Title)) Wind(Delta);
    PrecipitationStep();
    AudioUpdate();
    Cursor();
}

void FFieldwork::Pose()
{
    const auto View=Game.camera();
    using P=basin::Page;
    const auto Page=Game.page;
    double Angle=View.fov;
    // The survey lens keeps its calibrated vertical coverage. Independent
    // apparatus close-ups need the entire scale on a narrower 4:3 monitor.
    if (Page==P::Lab || Page==P::Gauge || Page==P::Drive || Page==P::Switchboard || Page==P::Talk)
    {
        const double Margin=(Page==P::Lab?1.:.53)*FMath::Clamp(16./9./FMath::Max(.84f,PrintAspect)-1.,0.,1.15);
        Angle=2./basin::Degree*std::atan((1.+Margin)*std::tan(Angle*.5*basin::Degree));
    }
    Look(FVector(View.at.x,View.at.y,View.z),float(View.aim.bearing-90.),float(View.aim.altitude),float(Angle));
}

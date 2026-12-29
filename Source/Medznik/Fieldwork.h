#pragma once

#include "CoreMinimal.h"
#include "FieldPages.h"
#include "World/Flurry.h"
#include "World/Rehearsal.h"

struct FFieldWriter;
class ASurveyor;
class AFieldController;
class AFieldNotes;
class UStaticMesh;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UPoseableMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTexture2D;
class UTextureCube;
class UDirectionalLightComponent;
class USkyLightComponent;
class UPointLightComponent;
class USpotLightComponent;
class UExponentialHeightFogComponent;
struct FInputKeyEventArgs;
namespace SurveyPrint { class FPressroom; }

class UFieldWave;
class UAudioComponent;
class FFieldwork
{
    friend class SurveyPrint::FPressroom;
    basin::Ground Terrain;
    basin::Scenery Flora;
    basin::Expedition Game{Terrain,Flora};
    basin::Diary Saved;
    TUniquePtr<basin::Rehearsal> Exercise;
    basin::Trial TrialName=basin::Trial::None;
    bool bOffscreen=false;
    bool bMenu=false;
    bool bControllerHints=false;
    bool bScriptEvent=false;
    bool bFine=false;
    bool bQuit=false;
    TSharedPtr<FFieldWriter> Writer;
    basin::book::Issue BookIssue=basin::book::Issue::Clear;
    bool bConfirmDiscard=false,bWarningEnglish=false,bOpeningBook=false;
    double WritingSince=0,CheckedUntil=0;
    bool BookBlocked() const { return BookIssue!=basin::book::Issue::Clear; }
    void BookFailure(basin::book::Issue Problem);
    void BookKey(const FKey& Key);
    void CloseBook();
    int32 ShotCount=0,Settle=0;
    FString TrialFolder,PendingShot;
    int32 MotionCount=0;
    int32 TrialPresses=0;
    int32 ResultDelay=0;
    bool bProofDone=false,bProofError=false;
    bool bRecovered=false;
    int32 AppliedQuality=-1,AppliedWidth=-1,AppliedRate=-1,AppliedScale=-1,AppliedVsync=-1;
    TSet<FKey> Held;
    FVector2D LeftStick=FVector2D::ZeroVector,RightStick=FVector2D::ZeroVector;
    FVector2D Pointer=FVector2D(-1,-1);
    float PrintAspect=16.f/9.f;
    float PaperScale=1.f;
    FVector2D SheetMiddle=FVector2D::ZeroVector,SheetLimit=FVector2D::ZeroVector;
    FVector2D PaperGrab=FVector2D(-1,-1);
    float SelectorY=-1.f;
    basin::Page PreviousLeaf=basin::Page::Walk;
    struct FTarget
    {
        float X,Y,W,H;
        int32 Index;
        basin::Act Action;
    };
    TArray<FTarget> Targets;
    FTarget* UnderPointer();
    float DegreesPerUnit() const;
    void Cursor();
    void ApplyPreferences();
    void ReadBook();
    bool SaveBook(bool bForce=false,bool bBarrier=false);
    UFieldWave* Wave=nullptr;
    UAudioComponent* Receiver=nullptr;
    bool bRecording=false;
    float ExitDelay=0;
    double SoundRemainder=0;
    TArray<uint8> Tape;
    void OpenSound();
    void AudioUpdate();
    void FadeSound();
    void PrintSound(double Seconds);
    bool SealSound();
    struct FReaderAction
    {
        TArray<FKey> Keys;
        int32 Frames=1;
        float MouseX=0,MouseY=0;
        bool bPointer=false,bFinish=false,bMove=false,bLook=false;
    };
    TArray<FReaderAction> ReadQueue;
    int32 ReaderChunk=0,ReaderIndex=0,ReaderFrame=0;
    double ReaderClock=0,ReaderIdle=0;
    bool bExamPointer=false;
    bool bMovie=false,bContacts=false,bTiming=false;
    int32 ProofWidth=0,ProofHeight=0,Intervals=0;
    double FrameStart=0;
    FString Durations;
    bool FreezeParts() const { return Exercise && !bMovie; }
    FString Take,TakeList,PendingFrame;
    int32 LeadIn=0,StartFrame=0,StartSample=0,MovieFrame=0,TakeCount=0;
    bool Splice(const char* Label);
    void Expose();
    void ReadControls();
    bool ReadMovement(const FString& Text);
    void TrialSetup();
    void TrialStep();
    void TrialEnd(bool bSuccess,const TCHAR* Reason);
    void Update(float Delta);
    void Pose();
    void EnterFolio(int32 Index,basin::Act Action);
    void Press(basin::Act Action);
    bool Keyboard(const FKey& Key,bool bRepeat);
    void Simulate(const FKey& Key,EInputEvent Type,float Amount=1);
    void RenderWorld(float Delta);
    UStaticMeshComponent* Cover=nullptr;
    UStaticMeshComponent* SlidingDoor=nullptr;
    UStaticMeshComponent* Notebook=nullptr;
    USpotLightComponent* Lamp=nullptr;
    UPointLightComponent* Fire=nullptr;
    float EntrySlide=0;
    UPointLightComponent* Lantern(FVector Metres,FLinearColor Colour,float Lumens,float Radius,bool bShadow=false);
    UStaticMeshComponent* HaulingLine=nullptr;
    UStaticMeshComponent* RedStake=nullptr;
    UStaticMeshComponent* Consequence[5]{};
    int32 ShownRuling=-1;
    void ShowRuling();
    UStaticMeshComponent* Trolley=nullptr;
    UStaticMeshComponent* HoistRopes=nullptr;
    UStaticMeshComponent* FreightCage=nullptr;
    UStaticMeshComponent* SafetyBar=nullptr;
    UStaticMeshComponent* Bullwheels[2]={nullptr,nullptr};
    UStaticMeshComponent* GaugeNeedle=nullptr;
    UStaticMeshComponent* ValveHandle=nullptr;
    float GaugeRotation=0;
    struct FGraduation
    {
        UStaticMeshComponent *Tap=nullptr,*Liquid=nullptr,*Grit=nullptr,*Runlet=nullptr;
        UMaterialInstanceDynamic* Tint=nullptr;
        float Haze=-1,Angle=-1,LastVolume=-1,LastDepth=-1;
    };
    FGraduation Jars[3];
    UStaticMeshComponent* Waterwheel=nullptr;
    UStaticMeshComponent* Rowboat=nullptr;
    struct FChamois
    {
        UPoseableMeshComponent* Coat=nullptr;
        UStaticMeshComponent* Head=nullptr;
        UStaticMeshComponent *Ear[2]{};
        UStaticMeshComponent *Hoof[4]{};
    };
    FChamois Herd[2];
    void PopulateHerd();
    void Gait();
    UStaticMeshComponent *BodyMount=nullptr,*Ocular=nullptr,*Circle=nullptr;
    UStaticMeshComponent *Specimens[2]{},*InSitu[2]{};
    UPointLightComponent* InspectionLight=nullptr;
    float PlateAngle=0;
    void InstallOptics();
    void OpticalCircle(float Delta);
    void Shoreline();
    void Waterworks(float Delta);
    void Erect();
    void Haul();
    void Service();
    void Apparatus(float Delta);
    FVector Foundation(basin::Point Point,double Rise=0) const;
    ASurveyor& Host;
    AFieldController& Controller;
    TMap<FString,UObject*> Library;
    TMap<FString,UMaterialInstanceDynamic*> Paint;
    UDirectionalLightComponent* Sun = nullptr;
    USkyLightComponent* Sky = nullptr;
    UTextureCube* GoldHour = nullptr;
    UTextureCube* CloudCover = nullptr;
    UExponentialHeightFogComponent* Fog = nullptr;
    UStaticMeshComponent* Dome = nullptr;
    UStaticMeshComponent* SnowRoofs[3]{};
    uint64 Frames = 0;
    float AirTime = 0;
    float Breeze = .47f;
    float LastWeather=-1;
    void Wind(float Delta);
    basin::Flurry WeatherSeeds;
    basin::Camera FallCamera;
    double FallSecond=-1;
    UInstancedStaticMeshComponent* Shower=nullptr;
    TArray<FTransform> Particles;
    void Precipitation();
    void PrecipitationStep();
    bool bReady = true;

    template<typename T>
    T* Asset(const FString& Label);
    UTexture2D* Texture(const FString& Name);
    UMaterialInstanceDynamic* Material(const FString& Name);
    UStaticMeshComponent* Place(const FString& Name,
        const FVector& Metres = FVector::ZeroVector, const FRotator& PitchYawRoll = FRotator::ZeroRotator,
        const FVector& Scale = FVector::OneVector, bool bMotion = false, bool bShadow = true);
    void Land();
    void Populate();
    void Daylight();
    void Weather(float Hours, float Mist, float Dusk, float Frost);
    void Look(FVector Metres, float Yaw, float Pitch, float FoV);
#if WITH_EDITOR
    FString Scout;
    void Inspect();
#endif
public:
    FFieldwork(ASurveyor& Body, AFieldController& Manager);
    void Begin();
    void Close();
    void Tick(float Delta);
    void Draw(AFieldNotes& HUD,int32 Width,int32 Height);
    bool Key(const FInputKeyEventArgs& Event);
    void Release();
};

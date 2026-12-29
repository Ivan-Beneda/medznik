#include "Fieldwork.h"
#include "AlpineMode.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

FVector FFieldwork::Foundation(basin::Point Point,double Rise) const
{
    return FVector(Point.x,Point.y,Terrain.z(Point)+Rise);
}

UPointLightComponent* FFieldwork::Lantern(FVector Metres,FLinearColor Colour,float Lumens,float Radius,bool bShadow)
{
    auto* Light=NewObject<UPointLightComponent>(&Host);
    Light->SetupAttachment(Host.GetRootComponent());
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetRelativeLocation(Metres*100);
    Light->SetIntensityUnits(ELightUnits::Lumens);
    Light->SetIntensity(Lumens);
    Light->SetLightColor(Colour);
    Light->SetSourceRadius(7.f);
    Light->SetSoftSourceRadius(11.f);
    Light->SetAttenuationRadius(Radius*100);
    Light->SetCastShadows(bShadow);
    Light->RegisterComponent();
    return Light;
}

namespace
{
const FVector Lodge(-132,67,11.46);
const FVector Rail(5.516,0,0);
}

void FFieldwork::Service()
{
    using namespace basin;
    for (auto Key:{TEXT("Cabin"),TEXT("Foundation"),TEXT("Porch"),TEXT("Eaves"),
                   TEXT("Desk"),TEXT("Exchange"),TEXT("Stove"),TEXT("Bunks"),TEXT("EntryMat")})
        Place(Key,Lodge);
    Notebook=Place(TEXT("Notebook"),Lodge,FRotator::ZeroRotator,FVector::OneVector,true);
    SlidingDoor=Place(TEXT("LodgeDoor"),Lodge+Rail,FRotator::ZeroRotator,FVector::OneVector,true);
    Place(TEXT("Corridor"),Lodge,FRotator::ZeroRotator,FVector::OneVector,false,false);
    Place(TEXT("OutsideHeel"),Foundation(site::Forgery),FRotator::ZeroRotator,FVector::OneVector,false,false);
    Place(TEXT("Plaster"),Foundation(site::Forgery));
    Place(TEXT("LodgeGlass"),Lodge,FRotator::ZeroRotator,FVector::OneVector,false,false);
    Place(TEXT("Flue"),Lodge+FVector(-4.08,-2.73,7.36),FRotator::ZeroRotator,FVector::OneVector,false,false);
    Place(TEXT("Shed"),Foundation(site::Shed));
    SnowRoofs[0]=Place(TEXT("LodgeSnow"),Lodge);
    SnowRoofs[1]=Place(TEXT("ShedSnow"),Foundation(site::Shed));
    SnowRoofs[2]=Place(TEXT("PostSnow"),Foundation(site::Outpost));
    Place(TEXT("Lookout"),Foundation(site::Hide));
    Place(TEXT("ArchiveHut"),Foundation(site::Outpost));
    Place(TEXT("ArchiveGlass"),Foundation(site::Outpost),FRotator::ZeroRotator,FVector::OneVector,false,false);
    Place(TEXT("Cache"),Foundation(site::Ledge));
    Lantern(Foundation(site::Outpost,1.411)+FVector(.173,.607,0),FLinearColor(1,.721f,.453f),13,2.1f);
    Lantern(Foundation(site::Hide,1.68)+FVector(-.281,.014,0),FLinearColor(.849f,.93f,1),33,2.583f);
    for (const auto& Post:wayposts)
        Place(ANSI_TO_TCHAR(Post.mesh),Foundation(Post.at),FRotator(0,Post.yaw,0));
    Lantern(Lodge+FVector(6.63,0,2.24),FLinearColor(1,.54f,.23f),76,4.2f,true);
    Lantern(Lodge+FVector(.07,.1,2.18),FLinearColor(1,.67f,.4f),207,6.1f,true);
    Lantern(Lodge+FVector(-1.215,-3.171,1.305),FLinearColor(1,.72f,.46f),17,2.49f,true);
    Lantern(Lodge+FVector(2.84,-2.51,1.87),FLinearColor(.91f,.93f,1),35,2.71f);
    Lantern(Lodge+FVector(-3.12,.47,1.66),FLinearColor(.71f,.81f,1),77,3.98f);
    Lantern(Lodge+FVector(-.29,-2.16,1.97),FLinearColor(.94f,.87f,.73f),43,2.97f);
    Lantern(Foundation(site::Shed,1.72)+FVector(.38,.57,0),FLinearColor(1,.79f,.54f),87,3.26f);
    Fire=Lantern(Lodge+FVector(-3.592,-2.097,.41),FLinearColor(1,.235f,.064f),16,2.2f);
    Lamp=NewObject<USpotLightComponent>(&Host);
    Lamp->SetupAttachment(Host.Eyes);
    Lamp->SetMobility(EComponentMobility::Movable);
    Lamp->SetRelativeLocation(FVector(7,13,-15));
    Lamp->SetIntensityUnits(ELightUnits::Lumens);
    Lamp->SetIntensity(84);
    Lamp->SetLightColor(FLinearColor(1,.814f,.56f));
    Lamp->SetInnerConeAngle(11);
    Lamp->SetOuterConeAngle(29);
    Lamp->SetAttenuationRadius(1760);
    Lamp->SetSourceRadius(3);
    Lamp->SetCastShadows(true);
    Lamp->SetVisibility(false);
    Lamp->RegisterComponent();
    for (int32 I=0;I<3;++I)
        Place(FString::Printf(TEXT("Station%c"),TCHAR('A'+I)),Foundation(stations[I]));
    Place(TEXT("SignalPost"),Foundation(site::Signal));
    Shoreline();
    PopulateHerd();
    InstallOptics();
    Erect();
    Place(TEXT("DriveVane"),Foundation(site::Drive));
    Place(TEXT("EastVane"),Foundation(site::Trestle));
    Place(TEXT("HighCairn"),Foundation(site::Cairn));
    Place(TEXT("OldStone"),Foundation(site::Marker));
    RedStake=Place(TEXT("NewStone"),Foundation(site::Forgery),FRotator::ZeroRotator,FVector::OneVector,true);
    Consequence[0]=Place(TEXT("Dismantled"),Foundation(site::Drive));
    Consequence[1]=Place(TEXT("Dispensary"),Foundation(site::Trestle));
    Consequence[2]=Place(TEXT("LeadSeal"),Foundation(site::Drive));
    Consequence[3]=Place(TEXT("UpperRoute"),Foundation(site::Cairn));
    Consequence[4]=Place(TEXT("SealedFile"),Foundation(site::Outpost));
    Cover=Place(TEXT("OldCover"),Foundation(site::Marker),FRotator::ZeroRotator,FVector::OneVector,true);
}

void FFieldwork::ShowRuling()
{
    using namespace basin;
    const auto Result=Game.field.verdict;
    if (ShownRuling==int(Result)) return;
    ShownRuling=int(Result);
    const bool Grounded=Result==Ending::Freeze;
    const bool NewLine=Result==Ending::Spur;
    const bool Medical=Result==Ending::Relief;
    const bool Shown[]={Grounded,Medical,Medical,NewLine,Result==Ending::Inquiry};
    for (int32 I=0;I<5;++I)
        if (Consequence[I]) Consequence[I]->SetVisibility(Shown[I]);
    for (auto* Gear:{HaulingLine,Trolley,HoistRopes,FreightCage,SafetyBar})
        if (Gear) Gear->SetVisibility(!Grounded);

    const auto Stake=site::Forgery;
    FTransform Post(Foundation(Stake)*100);
    if (NewLine)
    {
        // Lay the uprooted marker across its former footprint.
        // Fit the orientation to the actual gradient under both ends.
        constexpr double Half=.427;
        const auto Axis=direction(132.);
        const auto Low=Foundation(Stake-Axis*Half),High=Foundation(Stake+Axis*Half);
        const auto Rotation=FRotationMatrix::MakeFromZX((High-Low).GetSafeNormal(),FVector::UpVector).ToQuat();
        FVector Centre=(Low+High)*.5;
        Centre.Z+=.217;
        Post=FTransform(Rotation,(Centre-Rotation.GetAxisZ()*.331)*100);
    }
    if (RedStake) RedStake->SetWorldTransform(Post);
    if (InSitu[1])
    {
        const FTransform Local(FRotator(-90,-90,0),FVector(0,0,86.7));
        InSitu[1]->SetWorldTransform(Local*Post);
    }
}

void FFieldwork::Apparatus(float Delta)
{
    using namespace basin;
    const auto& R=Game.field;
    ShowRuling();
    Haul();
    Waterworks(Delta);
    Gait();
    OpticalCircle(Delta);
    if (SlidingDoor)
    {
        const float Goal=R.has(Fact::Door)?1.f:0.f;
        if (FreezeParts() || Game.options.reduced || Game.page!=Page::Walk) EntrySlide=Goal;
        else EntrySlide=FMath::FInterpConstantTo(EntrySlide,Goal,Delta,3.8f);
        const float Fraction=FMath::SmoothStep(0.f,1.f,EntrySlide);
        SlidingDoor->SetWorldLocation((Lodge+Rail-FVector(0,1.949*Fraction,0))*100);
    }
    if (Notebook) Notebook->SetVisibility(!R.has(Fact::Case));
    if (Lamp) Lamp->SetVisibility(R.has(Fact::Lamp)&&Game.page!=Page::Title);
    if (Fire)
    {
        const float Ember=Game.options.reduced?1.f:1.f+.087f*FMath::Sin(10.f*AirTime)+.073f*FMath::Cos(16.f*AirTime);
        Fire->SetIntensity((R.rest>0?32.f:16.f)*Ember);
    }
    if (Cover)
    {
        const double Open=R.has(Fact::Original) || (Game.page==Page::Inspect && !Game.isSeal()) ? 1 : 0;
        Cover->SetWorldLocation((Foundation(site::Marker)+FVector(.54,.21,-.076)*Open)*100);
    }
    const float Flash=R.power() && !Game.options.reduced ?
        .5f+.5f*FMath::Sin(float(R.seconds)*2.65f) : .0f;
    if (auto* M=Material(TEXT("SignalLamp")))
        M->SetScalarParameterValue(TEXT("Glow"),R.power() ? 2.4f+Flash*3.6f : .45f);
}

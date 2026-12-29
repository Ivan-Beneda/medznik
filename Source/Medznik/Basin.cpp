#include "Fieldwork.h"
#include "AlpineMode.h"
#include "Pigment.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureCube.h"
#include "Materials/MaterialInstanceDynamic.h"

template<typename T>
T* FFieldwork::Asset(const FString& Label)
{
    if (auto* Entry = Library.Find(Label)) return Cast<T>(*Entry);
    const auto Address = TEXT("/Game/Fieldwork/") + Label + TEXT(".") + FPaths::GetCleanFilename(Label);
    auto* Object = LoadObject<T>(nullptr,*Address);
    if (!Object)
    {
        bReady = false;
        UE_LOG(LogTemp, Error, TEXT("MEDZNIK missing %s"),*Label);
    }
    else Host.Kept.Add(Object);
    Library.Add(Label,Object);
    return Object;
}

template USkeletalMesh* FFieldwork::Asset<USkeletalMesh>(const FString& Label);

UTexture2D* FFieldwork::Texture(const FString& Name)
{
    return Asset<UTexture2D>(TEXT("Textures/T_")+Name);
}

UMaterialInstanceDynamic* FFieldwork::Material(const FString& Name)
{
    if (auto* M = Paint.Find(Name)) return *M;
    const FPigment* Recipe=nullptr;
    for (const auto& Entry:Pigments)
        if (Name==Entry.Key) { Recipe=&Entry; break; }
    const FString Parent=Recipe ? FString(Recipe->Parent) : Name;
    auto* Base = Asset<UMaterialInterface>(TEXT("Materials/M_")+Parent);
    if (!Base) return nullptr;
    auto* Result = UMaterialInstanceDynamic::Create(Base,&Host);
    Host.Kept.Add(Result);
    Paint.Add(Name,Result);
    if (Recipe)
    {
        const FString Set(Recipe->Source);
        auto Use = [&](const TCHAR* Key,const TCHAR* Suffix)
        {
            if (auto* Map=Texture(Set+Suffix)) Result->SetTextureParameterValue(Key,Map);
        };
        Result->SetVectorParameterValue(TEXT("Tint"),Recipe->Dye);
        if (Parent==TEXT("Surface"))
        {
            Use(TEXT("Albedo"),TEXT("_Base"));
            Use(TEXT("Normal"),TEXT("_Normal"));
            Use(TEXT("ARM"),TEXT("_Mask"));
            Result->SetScalarParameterValue(TEXT("ScaleU"),Recipe->U);
            Result->SetScalarParameterValue(TEXT("ScaleV"),Recipe->V);
        }
        if (Parent==TEXT("Plate") || Parent==TEXT("Mud")) Use(TEXT("Face"),TEXT(""));
        if (Parent==TEXT("Glass") || Parent==TEXT("Mud")) Result->SetScalarParameterValue(TEXT("Transmit"),Recipe->Glow);
        else if (Parent==TEXT("Leaf"))
        {
            Use(TEXT("Twig"),TEXT("_Twig"));
            Result->SetScalarParameterValue(TEXT("Transmit"),Recipe->Glow);
        }
        else
        {
            Result->SetScalarParameterValue(TEXT("Rough"),Recipe->Gloss);
            Result->SetScalarParameterValue(TEXT("Metal"),Recipe->Metal);
            Result->SetScalarParameterValue(TEXT("Glow"),Recipe->Glow);
        }
    }
    return Result;
}

UStaticMeshComponent* FFieldwork::Place(const FString& Name, const FVector& Metres,
    const FRotator& PitchYawRoll, const FVector& Scale, bool bMotion, bool bShadow)
{
    auto* Shape = Asset<UStaticMesh>(TEXT("Meshes/SM_")+Name);
    if (!Shape) return nullptr;
    auto* Model = NewObject<UStaticMeshComponent>(&Host);
    Model->SetupAttachment(Host.GetRootComponent());
    Model->SetMobility(bMotion ? EComponentMobility::Movable : EComponentMobility::Static);
    Model->SetGenerateOverlapEvents(false);
    Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Model->SetCanEverAffectNavigation(false);
    Model->SetCastShadow(bShadow);
    Model->SetStaticMesh(Shape);
    Model->SetRelativeTransform(FTransform(PitchYawRoll,Metres*100,Scale));
    const auto& Slots = Shape->GetStaticMaterials();
    for (int32 I=0; I<Slots.Num(); ++I)
    {
        if (auto* M = Material(Slots[I].MaterialSlotName.ToString())) Model->SetMaterial(I,M);
    }
    Model->RegisterComponent();
    return Model;
}

void FFieldwork::Land()
{
    auto Read = [&](TArray<uint8>& Bytes, const TCHAR* Name)
    {
        const FString File = FPaths::ProjectContentDir()/TEXT("Survey/Land")/Name;
        if (!FFileHelper::LoadFileToArray(Bytes,*File)) bReady = false;
        return basin::Data{Bytes.GetData(),std::size_t(Bytes.Num())};
    };
    TArray<uint8> H, S, W;
    const auto Elevation=Read(H,TEXT("Height.raw"));
    const auto Ground=Read(S,TEXT("Surface.raw"));
    const auto Ridges=Read(W,TEXT("Shoulder.raw"));
    if (!Terrain.load(Elevation,Ground,Ridges))
    {
        bReady=false;
        UE_LOG(LogTemp,Error,TEXT("MEDZNIK incomplete landscape"));
        return;
    }
    for (int32 J=0; J<4; ++J)
        for (int32 I=0; I<4; ++I)
            Place(FString::Printf(TEXT("Basin%d%d"),J,I));
    Place(TEXT("Shoulder"));
    Place(TEXT("Summits"));
    Place(TEXT("Pleso"),FVector::ZeroVector,FRotator::ZeroRotator,FVector::OneVector,false,false);
    Place(TEXT("Tailrace"),FVector::ZeroVector,FRotator::ZeroRotator,FVector::OneVector,false,false);
    Place(TEXT("Spindrift"),FVector::ZeroVector,FRotator::ZeroRotator,FVector::OneVector,false,false);
    Dome = Place(TEXT("Firmament"),FVector::ZeroVector,FRotator::ZeroRotator,FVector(6500),true,false);
    if (Dome)
    {
        Dome->bAffectDistanceFieldLighting = false;
        Dome->bAffectDynamicIndirectLighting = false;
    }
}

void FFieldwork::Populate()
{
    Flora.populate(Terrain);
    for (std::size_t Index=0; Index<Flora.groups.size(); ++Index)
    {
        const auto& Group=Flora.groups[Index];
        if (Group.empty()) continue;
        const auto& Entry=basin::plants[Index];
        const FString Name=ANSI_TO_TCHAR(Entry.name);
        auto* Shape = Asset<UStaticMesh>(TEXT("Meshes/SM_")+Name);
        if (!Shape) continue;
        auto* Grove=NewObject<UHierarchicalInstancedStaticMeshComponent>(&Host);
        Grove->SetupAttachment(Host.GetRootComponent());
        Grove->SetMobility(EComponentMobility::Static);
        Grove->SetGenerateOverlapEvents(false);
        Grove->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Grove->SetCanEverAffectNavigation(false);
        Grove->SetCastShadow(Entry.shadows);
        const bool bBough=Index>=std::size_t(basin::Species::LarchA);
        Grove->SetEvaluateWorldPositionOffset(bBough);
        if (bBough) Grove->SetWorldPositionOffsetDisableDistance(6450);
        Grove->SetStaticMesh(Shape);
        const auto& Slots=Shape->GetStaticMaterials();
        for (int32 I=0; I<Slots.Num(); ++I)
            if (auto* M=Material(Slots[I].MaterialSlotName.ToString())) Grove->SetMaterial(I,M);
        Grove->SetCullDistances(Entry.range*84,Entry.range*100);
        Grove->bAutoRebuildTreeOnInstanceChanges=false;
        TArray<FTransform> Instances;
        Instances.Reserve(int32(Group.size()));
        for (const auto& Item:Group)
        {
            Instances.Emplace(FRotator(Item.pitch,Item.yaw,Item.roll),
                              FVector(Item.p.x,Item.p.y,Item.z)*100,FVector(Item.sx,Item.sy,Item.sz));
        }
        Grove->AddInstances(Instances,false,false,false);
        Grove->BuildTreeIfOutdated(false,true);
        Grove->RegisterComponent();
    }
    UE_LOG(LogTemp,Display,TEXT("MEDZNIK landscape objects %d"),int32(Flora.count()));
}

void FFieldwork::Daylight()
{
    Sun = NewObject<UDirectionalLightComponent>(&Host);
    Sun->SetupAttachment(Host.GetRootComponent());
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetAtmosphereSunLight(false);
    Sun->SetLightSourceAngle(1.55f);
    Sun->ContactShadowLengthInWS=true;
    Sun->ContactShadowLength=17;
    Sun->ContactShadowNonCastingIntensity=.63f;
    Sun->SetDynamicShadowDistanceMovableLight(16000);
    Sun->SetCastShadows(true);
    Sun->RegisterComponent();

    Fog = NewObject<UExponentialHeightFogComponent>(&Host);
    Fog->SetupAttachment(Host.GetRootComponent());
    Fog->SetMobility(EComponentMobility::Movable);
    Fog->SetRelativeLocation(FVector(0,0,3200));
    Fog->SetStartDistance(1800);
    Fog->SetFogHeightFalloff(.028f);
    Fog->SetFogCutoffDistance(574000);
    Fog->RegisterComponent();

    // Do not sample the scene on the first frame. At a cold DX12 start
    // the sky dome can still be waiting for its pipeline state. The two
    // light studies already contain its linear exposure and orientation.
    GoldHour=Asset<UTextureCube>(TEXT("Textures/C_October"));
    CloudCover=Asset<UTextureCube>(TEXT("Textures/C_Front"));
    Sky = NewObject<USkyLightComponent>(&Host);
    Sky->SetupAttachment(Host.GetRootComponent());
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->SetRelativeLocation(FVector(0,0,10500));
    Sky->SourceType=SLS_SpecifiedCubemap;
    Sky->Cubemap=GoldHour;
    Sky->CubemapResolution=128;
    Sky->SkyDistanceThreshold = 555000;
    Sky->bLowerHemisphereIsBlack = true;
    Sky->SetLowerHemisphereColor(FLinearColor(.025f,.021f,.017f));
    Sky->RegisterComponent();
    Weather(0,0,0,0);
}

void FFieldwork::Weather(float Hours, float Mist, float Dusk, float Frost)
{
    // At the survey datum the HDR disc lies at u=.60022, v=.393799.
    // Rotate the directional key with that disc so sight shadows agree.
    const FQuat Tilt(FRotator(21.3f - 11.18f*Hours, 136.f + 19*Hours,0));
    const FQuat Start(FRotator(19.12f,216.08f,0));
    if (Dome) Dome->SetWorldRotation(Tilt*Start.Inverse());
    Sun->SetWorldRotation((-Tilt.GetAxisX()).Rotation());
    const bool Winter=Game.field.winter && Game.field.active && Game.page!=basin::Page::Title;
    const float Powder=Winter ? .71f+.26f*Mist : 0.f;
    for (auto* Cap:SnowRoofs)
        if (Cap && Cap->IsVisible()!=Winter) Cap->SetVisibility(Winter);
    Sun->SetIntensity(5.3f * (1 - .91f*Mist) * (1 - .86f*Dusk));
    Sun->SetLightColor(FLinearColor(1,.765f-.20f*Dusk+.126f*Powder,.49f-.19f*Dusk+.428f*Powder));
    if (GoldHour && CloudCover) Sky->SetCubemapBlend(GoldHour,CloudCover,Mist);
    Sky->SetLightColor(FLinearColor(1.f-.16f*Dusk,.985f-.11f*Dusk,.945f+.055f*Mist));
    // The full, undiluted panoramas sit above the terrain horizon. The
    // overcast study has about half the upper-hemisphere energy of the sunlit
    // one. Keep diffuse light in the late squall without flattening the lodge.
    Sky->SetIntensity(.34f + .14f*Mist - .072f*Dusk + .07f*Powder);
    Fog->SetFogDensity(.0058f + .024f*Mist);
    Fog->SetFogInscatteringColor(FLinearColor(.27f,.345f,.437f)*(1-.45f*Dusk));
    Fog->SetDirectionalInscatteringColor(FLinearColor(.41f,.28f,.17f)*(1-.93f*Mist));
    auto Param = [&](const TCHAR* Name, const TCHAR* Key, float V)
    {
        if (auto* M = Material(Name)) M->SetScalarParameterValue(Key,V);
    };
    Breeze=.44f+.89f*Mist;
    for (auto Key:{TEXT("LarchLeaf"),TEXT("SpruceLeaf"),TEXT("DwarfLeaf"),TEXT("SedgeLeaf")})
    {
        Param(Key,TEXT("Frost"),Frost);
        Param(Key,TEXT("Powder"),Powder);
    }
    if (auto* Bank=Material(TEXT("Haze")))
    {
        Bank->SetScalarParameterValue(TEXT("Density"),.55f+Mist*.37f);
        Bank->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.91f,.98f,1.08f)*(1-.32f*Dusk));
    }
    Param(TEXT("Sky"),TEXT("Dusk"),Dusk);
    Param(TEXT("Sky"),TEXT("Rain"),Mist);
    Param(TEXT("Lake"),TEXT("Gust"),.25f+.49f*Mist);
    for (const TCHAR* Region : {TEXT("Earth"),TEXT("Range"),TEXT("Boulder"),TEXT("Fissure")})
    {
        Param(Region,TEXT("Frost"),Frost);
        Param(Region,TEXT("Powder"),Powder);
        Param(Region,TEXT("Wet"),Mist);
    }
}

void FFieldwork::Wind(float Delta)
{
    AirTime+=FMath::Min(Delta,.1f);
    const float Phase=AirTime*.29f+.054f*FMath::Sin(AirTime*.97f);
    const float Force=Breeze*(.86f+.15f*FMath::Sin(AirTime*.43f));
    for (auto Key:{TEXT("LarchLeaf"),TEXT("SpruceLeaf"),TEXT("DwarfLeaf"),TEXT("SedgeLeaf")})
    {
        if (auto* Leaves=Paint.Find(Key))
        {
            (*Leaves)->SetScalarParameterValue(TEXT("Clock"),Phase);
            (*Leaves)->SetScalarParameterValue(TEXT("Sway"),Force);
        }
    }
}

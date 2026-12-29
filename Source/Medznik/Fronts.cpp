#include "Fieldwork.h"
#include "AlpineMode.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

void FFieldwork::Precipitation()
{
    auto* Grain=Asset<UStaticMesh>(TEXT("Meshes/SM_Grain"));
    if (!Grain) return;
    Shower=NewObject<UInstancedStaticMeshComponent>(&Host);
    Shower->SetupAttachment(Host.GetRootComponent());
    Shower->SetMobility(EComponentMobility::Movable);
    Shower->SetGenerateOverlapEvents(false);
    Shower->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Shower->SetCanEverAffectNavigation(false);
    Shower->SetCastShadow(false);
    Shower->SetVisibleInRayTracing(false);
    Shower->SetStaticMesh(Grain);
    Shower->SetMaterial(0,Material(TEXT("Squall")));
    Shower->SetVisibility(false);
    Particles.Init(FTransform::Identity,basin::Flurry::Count);
    Shower->AddInstances(Particles,false,false,false);
    Shower->RegisterComponent();
}

void FFieldwork::PrecipitationStep()
{
    if (!Shower) return;
    const auto Air=Game.weather();
    const auto& R=Game.field;
    const bool Winter=R.winter;
    const double Strength=basin::Flurry::strength(Air,Winter);
    const bool Visible=Game.live() && !Game.options.reduced && !Game.inLens() && Strength>.001;
    if (!Visible)
    {
        if (Shower->IsVisible()) Shower->SetVisibility(false);
        return;
    }
    const auto Eye=Game.camera();
    if (Shower->IsVisible() && FallSecond==R.seconds && FallCamera.at.x==Eye.at.x &&
        FallCamera.at.y==Eye.at.y && FallCamera.z==Eye.z) return;
    FallCamera=Eye;
    FallSecond=R.seconds;

    const auto Cage=Game.hoist();
    const double Load=Strength*(Game.options.quality==0?.58:Game.options.quality==1?.81:1.);
    const double Illumination=1.-Air.dusk*.41;
    const double Transition=Winter?1.:basin::smooth(.334,.511,Air.snow);
    if (auto* Water=Material(TEXT("Squall")))
    {
        const float Shade=static_cast<float>(Illumination*(.67+Transition*.34));
        Water->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.74f,.85f,.98f)*Shade);
        const float Opacity=float((.245+Transition*.32)*basin::smooth(.001,.147,Strength));
        Water->SetScalarParameterValue(TEXT("Density"),Opacity);
    }
    const FTransform Hidden(FQuat::Identity,FVector(Eye.at.x,Eye.at.y,Eye.z-4.)*100,FVector(.0001));
    for (int32 I=0;I<Particles.Num();++I)
    {
        const auto& Seed=WeatherSeeds.seeds[std::size_t(I)];
        auto& Transform=Particles[I];
        Transform=Hidden;
        if (Seed.priority>Load) continue;
        const bool Snow=Seed.drift<Transition;
        const auto Grain=basin::Flurry::trace(Seed,Eye,R.seconds,Snow);
        if (Grain.width<.0004 || basin::Flurry::covered(Grain.at,Grain.z,Cage)) continue;
        const FVector Velocity(Grain.velocity.x,Grain.velocity.y,Grain.dz);
        const FVector From=FVector(Grain.at.x,Grain.at.y,Grain.z);
        const FQuat Rotation=FQuat::FindBetweenNormals(FVector::UpVector,-Velocity.GetSafeNormal());
        const double Fade=.31+.69*basin::smooth(0.,.07,Load-Seed.priority);
        const FVector Size(Grain.width,Grain.width,Grain.length);
        Transform=FTransform(Rotation,From*100,Size*(Fade/.20));
    }
    // One instance-buffer update. Depth-faded, shadowless grains are never
    // part of collision, surveying or the ray-traced representation.
    Shower->BatchUpdateInstancesTransforms(0,Particles,false,true,true);
    if (!Shower->IsVisible()) Shower->SetVisibility(true);
}

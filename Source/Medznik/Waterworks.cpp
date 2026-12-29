#include "Fieldwork.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
const FVector Mill(-37,116,2.67);
const FVector Jetty(-81.23,48,1.29);
const FVector Mooring(-77.91,50.362,.016);
}

void FFieldwork::Shoreline()
{
    using namespace basin;
    Place(TEXT("Crossing"),Mill+FVector(6,0,0));
    Place(TEXT("Jetty"),Jetty);
    Place(TEXT("SluiceBox"),Mill);
    Place(TEXT("Wheelhouse"),Mill);
    const auto Source=Foundation(site::Spring);
    Place(TEXT("Pump"),Source,FRotator(0,90,0));
    auto Moving=[&](const TCHAR* Name,FVector At)
    {
        return Place(Name,At,FRotator::ZeroRotator,FVector::OneVector,true);
    };
    GaugeNeedle=Moving(TEXT("ScaleHand"),Mill+FVector(0,-1.207+.117,1.382));
    ValveHandle=Moving(TEXT("HandWheel"),Mill+FVector(0,-1.207+.255,1.382-.484));
    for (int32 I=0;I<3;++I)
    {
        const auto Base=Source+FVector(-.295,(I-1)*.171,1.133);
        auto& Glass=Jars[I];
        if (auto* Tube=Place(TEXT("Vessel"),Base,FRotator::ZeroRotator,FVector::OneVector,false,false))
            Tube->SetTranslucentSortPriority(4);
        Glass.Tap=Moving(TEXT("Tap"),Base+FVector(-.044,0,.382));
        Glass.Liquid=Place(TEXT("Suspended"),Base,FRotator::ZeroRotator,FVector::OneVector,true,false);
        Glass.Grit=Place(TEXT("Silt"),Base,FRotator::ZeroRotator,FVector::OneVector,true,false);
        Glass.Runlet=Place(TEXT("Runlet"),Base+FVector(0,0,.344),FRotator::ZeroRotator,FVector::OneVector,true,false);
        if (Glass.Liquid)
        {
            Glass.Liquid->SetTranslucentSortPriority(2);
            Glass.Tint=Glass.Liquid->CreateDynamicMaterialInstance(0,
                Asset<UMaterialInterface>(TEXT("Materials/M_Glass")));
            if (!Glass.Tint) bReady=false;
        }
        if (Glass.Runlet) Glass.Runlet->SetTranslucentSortPriority(3);
    }
    Waterwheel=Moving(TEXT("Turbine"),Mill+FVector(5.347,-3.968,-1.312));
    Rowboat=Moving(TEXT("Skiff"),Mooring);
    Lantern(Mill+FVector(.293,-.479,1.791),FLinearColor(.71f,.79f,.91f),19,2.4f);
    Lantern(Source+FVector(-.809,.414,1.717),FLinearColor(.91f,.92f,.86f),21,2.4f);
    Waterworks(1.f);
}

void FFieldwork::Waterworks(float Delta)
{
    using namespace basin;
    const auto& R=Game.field;
    if (Waterwheel)
    {
        const double Angle=R.has(Fact::Valve) ? std::fmod(29.*R.seconds,360.) : .0;
        Waterwheel->SetWorldRotation(FRotator(0,0,Angle));
    }
    const float Goal=-15.f*R.valve;
    GaugeRotation=(FreezeParts() || Game.options.reduced || Game.page!=Page::Gauge)?Goal:
        FMath::FixedTurn(GaugeRotation,Goal,Delta*226.f);
    const FRotator Rotation(GaugeRotation,0,0);
    if (GaugeNeedle) GaugeNeedle->SetWorldRotation(Rotation);
    if (ValveHandle) ValveHandle->SetWorldRotation(Rotation);

    // Rebuild only the finished tubes on a return visit. Mid-pour state
    // stays local to the instrument and never changes the saved location.
    Suspension Settled;
    const bool Active=Game.page==Page::Lab;
    if (!Active) Settled.begin(R.winter,R.sample,false);
    const auto& Bench=Active?Game.lab:Settled;
    for (int32 I=0;I<3;++I)
    {
        auto& Glass=Jars[I];
        const auto& Jar=Bench.glass(I);
        const float Height=float(Jar.volume);
        const float Depth=float(Bench.depth(I));
        const float Haze=float(Bench.haze(I)/.15);
        const bool Flowing=Jar.mode==Suspension::Mode::Flow;
        const float Angle=(Flowing?90.f:0.f)+((I==Bench.tap && Active)?17.f:0.f);
        if (Glass.Tap && Glass.Angle!=Angle)
        {
            Glass.Angle=(FreezeParts() || Game.options.reduced)?Angle:FMath::FInterpConstantTo(Glass.Angle,Angle,Delta,512.f);
            Glass.Tap->SetWorldRotation(FRotator(Glass.Angle,90,0));
        }
        if (Glass.Grit && Glass.LastDepth!=Depth)
        {
            Glass.Grit->SetVisibility(Depth>.001f);
            Glass.Grit->SetWorldScale3D(FVector(1,1,FMath::Max(.001f,Depth)));
            Glass.LastDepth=Depth;
        }
        if (Glass.Runlet)
        {
            Glass.Runlet->SetVisibility(Flowing);
            if (Flowing) Glass.Runlet->SetWorldScale3D(FVector(1,1,1.-.86*Height));
        }
        if (Glass.Liquid && Glass.LastVolume!=Height)
        {
            Glass.LastVolume=Height;
            Glass.Liquid->SetVisibility(Height>.002f);
            Glass.Liquid->SetWorldScale3D(FVector(1,1,FMath::Max(.002f,Height)));
        }
        if (Glass.Tint && Glass.Haze!=Haze)
        {
            Glass.Haze=Haze;
            const auto Shade=FMath::Lerp(FLinearColor(.033f,.208f,.285f),FLinearColor(.32f,.163f,.054f),Haze);
            Glass.Tint->SetVectorParameterValue(TEXT("Tint"),Shade);
            Glass.Tint->SetScalarParameterValue(TEXT("Transmit"),.27f+.57f*Haze);
        }
    }
    if (Rowboat)
    {
        const double T=Game.options.reduced?0.:double(AirTime);
        const double Sway=.037*std::sin(T*1.76)+.012*std::sin(T*2.7);
        Rowboat->SetWorldLocationAndRotation((Mooring+FVector(.0,.0,Sway))*100,
            FRotator(std::sin(T*.82)*.61,-6.7+std::sin(T*.33),std::sin(T*1.21)*1.48));
    }
}

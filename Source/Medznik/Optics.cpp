#include "Fieldwork.h"
#include "AlpineMode.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

void FFieldwork::InstallOptics()
{
    auto Eyepiece=[this](const TCHAR* Name)
    {
        auto* Piece=Place(Name,FVector::ZeroVector,FRotator::ZeroRotator,FVector::OneVector,true,false);
        if (Piece)
        {
            Piece->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
            Piece->SetVisibility(false);
        }
        return Piece;
    };
    BodyMount=Eyepiece(TEXT("Vernier"));
    Circle=Eyepiece(TEXT("HorizontalCircle"));
    Ocular=Eyepiece(TEXT("Eyepiece"));
    for (int32 K=0;K<2;++K)
    {
        auto* Name=K?TEXT("LaterStamp"):TEXT("FirstStamp");
        Specimens[K]=Eyepiece(Name);
        const auto Seat=K?Foundation(basin::site::Forgery,.867):Foundation(basin::site::Marker,.127);
        InSitu[K]=Place(Name,Seat,FRotator(-90,-90,0),FVector::OneVector,true);
    }
    InspectionLight=Lantern(FVector::ZeroVector,FLinearColor(1.f,.956f,.88f),.79f,.57f);
    InspectionLight->SetVisibility(false);
}

void FFieldwork::OpticalCircle(float Delta)
{
    const bool bTurn=Game.page==basin::Page::Inspect;
    const bool bTitle=Game.page==basin::Page::Title;
    const bool bMeter=Game.page==basin::Page::Scope && Game.zoom==0 && Game.stand>=0;
    for (int32 K=0;K<2;++K)
    {
        const bool bPicked=bTurn && K==int(Game.isSeal());
        if (InSitu[K]) InSitu[K]->SetVisibility(!bPicked);
        if (Specimens[K]) Specimens[K]->SetVisibility(bPicked);
    }
    for (auto* Item:{BodyMount,Circle,Ocular})
        if (Item) Item->SetVisibility(bMeter || bTitle);
    InspectionLight->SetVisibility(bMeter || bTurn);
    if (!bTurn) PlateAngle=0;
    if (!bMeter && !bTurn && !bTitle) return;
    const FTransform Head=Host.Eyes->GetComponentTransform();
    auto Position=[&](UStaticMeshComponent* Item,FVector At,FRotator Direction)
    {
        if (Item) Item->SetWorldLocationAndRotation(Head.TransformPosition(At*100),
            Head.GetRotation()*Direction.Quaternion());
    };
    // Small reflected fill at the observer's shoulder. The world still supplies
    // the key and rim lighting. First-person primitives are scaled around the eye.
    const FVector LightPos=bMeter?FVector(13.,-11.,4.7):FVector(14.,-11.,9.2);
    InspectionLight->SetWorldLocation(Head.TransformPosition(LightPos));
    InspectionLight->SetIntensity(bMeter?.47f:.89f);
    if (bTitle)
    {
        const double Narrow=FMath::Clamp((1.77-double(PrintAspect))*2.25,0.,1.);
        const FVector Centre(.609+.069*Narrow,.197-.041*Narrow,-.042);
        const FRotator Base(-3.8,-18,0);
        Position(BodyMount,Centre,Base);
        Position(Circle,Centre,(Base.Quaternion()*FRotator(0,67,0).Quaternion()).Rotator());
        Position(Ocular,Centre,FRotator(-5.3,-18,0));
    }
    else if (bMeter)
    {
        const FVector Centre(.645,0,-.088);
        Position(BodyMount,Centre,FRotator::ZeroRotator);
        Position(Circle,Centre,FRotator(0,Game.field.aim.bearing,0));
        Position(Ocular,Centre,FRotator(FMath::Clamp(Game.field.aim.altitude,-15.,15.),0,0));
    }
    if (bTurn)
    {
        const float Goal=float(Game.turnAngle());
        if (Game.options.reduced || FreezeParts()) PlateAngle=Goal;
        else PlateAngle=FMath::FixedTurn(PlateAngle,Goal,Delta*236.f);
        Position(Specimens[int(Game.isSeal())],FVector(.59,-.163,0),FRotator(0,-15.45+PlateAngle,0));
    }
}

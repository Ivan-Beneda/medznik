#include "Fieldwork.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void FFieldwork::Erect()
{
    using namespace basin;
    for (int32 I=0;I<2;++I)
    {
        const double Width=I?1.574:1.852;
        const FVector At=Foundation(I?site::Trestle:site::Drive);
        Place(TEXT("Anchors"),FVector(At.X,At.Y,cableLevel(I)));
        Place(I?TEXT("EastTower"):TEXT("WestTower"),At);
        Place(I?TEXT("EastExchange"):TEXT("WestExchange"),
              At+FVector(1.253,-Width+.051,1.231),FRotator(0,180,0));
        Bullwheels[I]=Place(TEXT("Flywheel"),At+FVector(-.45,Width-.671,1.31),
                             FRotator::ZeroRotator,FVector::OneVector,true);
        Lantern(At+FVector(-1.,-Width-.912,1.694),FLinearColor(.73f,.81f,.94f),34,2.1f);
    }
    const auto P=site::Drive;
    const FVector Origin(P.x,P.y,cableLevel(0));
    HaulingLine=Place(TEXT("Ropes"),Origin);
    auto Moving=[&](const TCHAR* Name)
    {
        return Place(Name,Origin,FRotator::ZeroRotator,FVector::OneVector,true);
    };
    Trolley=Moving(TEXT("Traveller"));
    HoistRopes=Moving(TEXT("Suspension"));
    FreightCage=Moving(TEXT("Cage"));
    SafetyBar=Moving(TEXT("CageDoor"));
    Haul();
}

void FFieldwork::Haul()
{
    using namespace basin;
    const auto& R=Game.field;
    const auto Cage=Game.hoist();
    const auto Direction=site::Trestle-site::Drive;
    const double Bearing=Direction.bearing()-90.;
    const double Pitch=std::atan2(12.72+27.2*Cage.progress,Direction.length())/Degree;
    const FVector Foot(Cage.at.x,Cage.at.y,Cage.floor);
    const FVector Head(Cage.at.x,Cage.at.y,Cage.pole);
    if (Trolley)
        Trolley->SetWorldLocationAndRotation(Head*100,FRotator(Pitch,Bearing,0));
    if (HoistRopes)
    {
        const double Length=Cage.pole-Cage.floor-3.101;
        HoistRopes->SetWorldTransform(FTransform(FRotator::ZeroRotator,
            (Head-FVector(0,0,.225))*100,FVector(1,1,Length)));
    }
    if (FreightCage) FreightCage->SetWorldLocation(Foot*100);
    if (SafetyBar)
        SafetyBar->SetWorldLocation((Foot+FVector(0,-.653,.948-.91*Cage.gate))*100);
    const double DriveAngle=R.power()?std::fmod(139.*R.seconds+Cage.progress*4820.,360.):0.;
    for (auto* Drum:Bullwheels)
        if (Drum) Drum->SetWorldRotation(FRotator(DriveAngle,0,0));
    if (auto* Red=Material(TEXT("Stopped")))
        Red->SetScalarParameterValue(TEXT("Glow"),R.power()?.028f:1.28f);
    if (auto* Green=Material(TEXT("Running")))
        Green->SetScalarParameterValue(TEXT("Glow"),R.power()?1.86f:.032f);
}

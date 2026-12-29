#include "Fieldwork.h"
#include "AlpineMode.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

void FFieldwork::PopulateHerd()
{
    auto* Skin=Asset<USkeletalMesh>(TEXT("Meshes/SK_Chamois"));
    if (!Skin || Skin->GetRefSkeleton().GetRawBoneNum()!=19 || Skin->GetMaterials().Num()!=1)
    {
        bReady=false;
        UE_LOG(LogTemp,Error,TEXT("MEDZNIK incomplete chamois skeleton"));
        return;
    }
    for (int32 Index=0;Index<2;++Index)
    {
        auto Shape=[&](const TCHAR* Name)
        {
            auto* Piece=Place(Name,Foundation(basin::pastures[Index]),FRotator::ZeroRotator,FVector::OneVector,true);
            if (Index && Piece)
            {
                const auto& Slots=Piece->GetStaticMesh()->GetStaticMaterials();
                for (int32 I=0; I<Slots.Num(); ++I)
                    if (Slots[I].MaterialSlotName==FName(TEXT("Fleece")))
                        Piece->SetMaterial(I,Material(TEXT("KidFleece")));
            }
            return Piece;
        };
        auto& Animal=Herd[Index];
        Animal.Coat=NewObject<UPoseableMeshComponent>(&Host);
        auto& Coat=*Animal.Coat;
        Coat.SetupAttachment(Host.GetRootComponent());
        Coat.SetMobility(EComponentMobility::Movable);
        Coat.SetGenerateOverlapEvents(false);
        Coat.SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Coat.SetCanEverAffectNavigation(false);
        Coat.SetCastShadow(true);
        Coat.SetSkinnedAssetAndUpdate(Skin);
        Coat.SetMaterial(0,Material(Index?TEXT("KidFleece"):TEXT("Fleece")));
        Coat.SetBoundsScale(1.38f);
        Coat.RegisterComponent();
        Animal.Head=Shape(TEXT("Muzzle"));
        Animal.Ear[0]=Shape(TEXT("EarL"));
        Animal.Ear[1]=Shape(TEXT("EarR"));
        for (auto& Foot:Animal.Hoof) Foot=Shape(TEXT("Hoof"));
    }
    Gait();
}

void FFieldwork::Gait()
{
    for (int32 I=0;I<2;++I)
    {
        const auto Sample=Game.animal(I);
        auto& Animal=Herd[I];
        if (!Animal.Coat || !Animal.Coat->GetSkinnedAsset()) continue;
        auto& Coat=*Animal.Coat;
        const auto& Bones=Coat.GetSkinnedAsset()->GetRefSkeleton();
        if (Coat.BoneSpaceTransforms.Num()!=19) continue;
        const double Scale=Sample.size;
        const double Heading=Sample.bearing-90.;
        const FQuat Yaw(FRotator(0,Heading,0));
        const FQuat Torso(FRotator(Sample.pitch,Heading,0));
        auto Put=[](UStaticMeshComponent* Model,FVector Metres,FQuat Rotation,FVector Dimensions)
        {
            if (Model) Model->SetWorldTransform(FTransform(Rotation,Metres*100,Dimensions));
        };
        const FVector Origin(Sample.at.x,Sample.at.y,Sample.elevation+Sample.bounce);
        const FVector Centre(0,0,.642*Scale);
        const auto Chest=Origin+Centre-Torso.RotateVector(Centre);
        FTransform Joints[19];
        Joints[0]=FTransform(Torso,Chest*100,FVector(Scale));
        Coat.SetWorldTransform(Joints[0]);
        const auto Pivot=Chest+Torso.RotateVector(FVector(.286,0,.674)*Scale);
        const FQuat Neck=Torso*FQuat(FRotator(Sample.neck,Sample.glance*.34,0));
        Joints[1]=FTransform(Neck,Pivot*100,FVector(Scale));
        const auto Head=Pivot+Neck.RotateVector(FVector(.251,0,.275)*Scale);
        const FQuat Face=Torso*FQuat(FRotator(-14.+Sample.neck*.773,Sample.glance,0));
        // The muzzle points 14 degrees down in the rest pose.
        Joints[2]=FTransform(Face*FQuat(FRotator(14,0,0)),Head*100,FVector(Scale));
        Put(Animal.Head,Head,Face,FVector(Scale));
        for (int32 J=0;J<2;++J)
        {
            const double EarJerk=std::pow(FMath::Max(0.,std::cos(Game.field.seconds*1.61+J*2)),13.);
            const double Side=J?1.:-1.;
            const FVector At=Head+Face.RotateVector(FVector(-.04,.052*Side,.064)*Scale);
            const FQuat Turn=Face*FQuat(FRotator(0,Side*(13.-27.*EarJerk),Side*EarJerk*12.));
            Put(Animal.Ear[J],At,Turn,FVector(Scale));
        }
        for (int32 Leg=0;Leg<4;++Leg)
        {
            const auto Pose=Game.stance(Sample,Leg);
            const int32 Base=3+Leg*4;
            auto At=[&](int32 N)
            {
                return FVector(Pose.at[N].x,Pose.at[N].y,Pose.height[N]);
            };
            for (int32 K=0;K<3;++K)
            {
                const FVector Span=At(K+1)-At(K);
                const auto Rest=Bones.GetRawRefBonePose()[Base+K+1].GetTranslation();
                const auto Rotation=FQuat::FindBetweenNormals(
                    Yaw.RotateVector(Rest.GetSafeNormal()),Span.GetSafeNormal())*Yaw;
                Joints[Base+K]=FTransform(Rotation,At(K)*100,FVector(Scale));
            }
            Joints[Base+3]=FTransform(Yaw,At(3)*100,FVector(Scale));
            Put(Animal.Hoof[Leg],At(3),Yaw,FVector(Scale));
        }
        // A single update keeps mammal, horn bases and the contact points on
        // all four feet synchronous even while the ground under them pitches.
        Coat.BoneSpaceTransforms[0]=FTransform::Identity;
        for (int32 J=1;J<19;++J)
        {
            const int32 Parent=Bones.GetRawParentIndex(J);
            Coat.BoneSpaceTransforms[J]=Joints[J].GetRelativeTransform(Joints[Parent]);
        }
        Coat.RefreshBoneTransforms();
    }
}

#include "Press.h"
#include "Animation/Skeleton.h"
#include "AssetCompilingManager.h"
#include "BoneWeights.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "Materials/Material.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "ReferenceSkeleton.h"
#include "Serialization/MemoryReader.h"
#include "SkeletalMeshAttributes.h"
#include "StaticToSkeletalMeshConverter.h"

namespace SurveyPress
{
// The transient .skin packet is generated with the mesh and never shipped.
bool Skin(const FString& File, const FString& Label, FMeshDescription& Geometry)
{
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes, *File)) return false;
    FMemoryReader Stream(Bytes);
    int32 Points = 0, Joints = 0;
    Stream << Points << Joints;
    if (Stream.IsError() || Joints != 19 || Points != Geometry.Vertices().Num() ||
        Points < 3 || Points > 120000 || Bytes.Num() != 8 + Joints * 36 + Points * 20)
        return false;

    auto* Coat = Read<UMaterial>(TEXT("Materials/M_Coat"));
    if (!Coat) return false;
    auto* Rig = Begin<USkeleton>(TEXT("Meshes/SKEL_Chamois"));
    FSkeletalMeshAttributes Attributes(Geometry);
    Attributes.Register(true);
    FReferenceSkeleton Reference;
    {
        FReferenceSkeletonModifier Bones(Reference, Rig);
        auto Names = Attributes.GetBoneNames();
        auto Parents = Attributes.GetBoneParentIndices();
        auto Offsets = Attributes.GetBonePoses();
        TSet<FName> Recorded;
        for (int32 I = 0; I < Joints; ++I)
        {
            ANSICHAR Text[21] = {};
            int32 Parent = INDEX_NONE;
            FVector3f Offset;
            Stream.Serialize(Text, 20);
            Stream << Parent << Offset.X << Offset.Y << Offset.Z;
            if (Stream.IsError() || !Text[0] || Text[19] || Offset.ContainsNaN() ||
                Offset.GetAbsMax() > 99 || (I == 0 ? Parent != -1 : Parent < 0 || Parent >= I)) return false;
            const FString Title = ANSI_TO_TCHAR(Text);
            for (auto C : Title) if (!(FChar::IsAlnum(C) || C == TEXT('_'))) return false;
            const FName Name(*Title);
            if (Recorded.Contains(Name) || Name.IsNone()) return false;
            Recorded.Add(Name);
            const FTransform Local{FVector(Offset)};
            Bones.Add(FMeshBoneInfo(Name, Title, Parent), Local);
            const auto Id = Attributes.CreateBone();
            Names[Id] = Name;
            Parents[Id] = Parent;
            Offsets[Id] = Local;
        }
    }

    auto Skinning = Attributes.GetVertexSkinWeights();
    TArray<uint8> Mapping;
    Mapping.SetNumUninitialized(4 * Points);
    Stream.Serialize(Mapping.GetData(), Mapping.Num());
    if (Stream.IsError()) return false;
    for (int32 I = 0; I < Points; ++I)
    {
        FBoneIndexType Indices[4] = {};
        float Weights[4] = {}, Total = 0;
        for (int32 J = 0; J < 4; ++J)
        {
            Indices[J] = Mapping[4 * I + J];
            Stream << Weights[J];
            if (Indices[J] >= Joints || !FMath::IsFinite(Weights[J]) || Weights[J] < 0 || Weights[J] > 1)
                return false;
            Total += Weights[J];
        }
        if (!FMath::IsNearlyEqual(Total, 1.f, .0001f)) return false;
        Skinning.Set(FVertexID(I), UE::AnimationCore::FBoneWeights::Create(Indices, Weights, 4));
    }
    if (Stream.IsError() || Stream.Tell() != Bytes.Num()) return false;

    UPackage* Package = CreatePackage(*PackageName(Label));
    Package->FullyLoad();
    auto* Model = NewObject<USkeletalMesh>(Package, *FPaths::GetCleanFilename(Label), RF_Public | RF_Standalone);
    Model->SetSkeleton(Rig);
    Model->SetHasVertexColors(true);
    Model->SetVertexColorGuid(FGuid::NewGuid());
    TArray<FSkeletalMaterial> Surfaces;
    const FName Slot(TEXT("Fleece"));
    Surfaces.Emplace(Coat, Slot, Slot);
    FStaticToSkeletalMeshConverter::FInitializationParams Settings;
    Settings.Materials = Surfaces;
    TArray<const FMeshDescription*> Data{ &Geometry };
    if (!FStaticToSkeletalMeshConverter::InitializeSkeletalMeshFromMeshDescriptions(
        Model, Data, Reference, Settings)) return false;
    FAssetCompilingManager::Get().FinishAllCompilation();
    if (!Rig->MergeAllBonesToBoneTree(Model, false)) return false;
    Rig->PostEditChange();
    if (Rig->GetReferenceSkeleton().GetRawBoneNum() != Joints || Model->GetLODNum() < 1 ||
        !Model->GetHasVertexColors() || Model->GetImportedBounds().BoxExtent.ContainsNaN() ||
        Model->GetImportedBounds().BoxExtent.GetMin() < 5.) return false;
    return Write(Rig) && Write(Model);
}
}

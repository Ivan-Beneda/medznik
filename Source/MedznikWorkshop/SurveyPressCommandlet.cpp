#include "SurveyPressCommandlet.h"
#include "Press.h"
#include "AssetCompilingManager.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureCube.h"
#include "HAL/FileManager.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Materials/Material.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Serialization/MemoryReader.h"
#include "StaticMeshAttributes.h"
#include "UObject/SavePackage.h"

namespace SurveyPress
{
const TCHAR* Root = TEXT("/Game/Fieldwork/");

FString PackageName(const FString& Label)
{
    return FString(Root) + Label;
}
FString Destination(const FString& Label)
{
    return FPackageName::LongPackageNameToFilename(PackageName(Label), FPackageName::GetAssetPackageExtension());
}
bool Valid(const FString& Value)
{
    if (Value.IsEmpty() || Value.Len() > 62) return false;
    for (auto C : Value) if (!(FChar::IsAlnum(C) || C == TEXT('_'))) return false;
    return true;
}
bool Write(UObject* Object)
{
    if (!Object) return false;
    auto* Package = Object->GetOutermost();
    FAssetRegistryModule::AssetCreated(Object);
    Object->MarkPackageDirty();
    FAssetCompilingManager::Get().FinishAllCompilation();
    auto File = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
    FSavePackageArgs Save;
    Save.TopLevelFlags = RF_Public | RF_Standalone;
    Save.SaveFlags = SAVE_NoError;
    const bool bSaved = UPackage::SavePackage(Package, Object, *File, Save);
    return bSaved && IFileManager::Get().FileSize(*File) > 1024;
}

bool Texture(const FString& File, const FString& Label)
{
    FImage Source;
    if (!FImageUtils::LoadImage(*File, Source) || Source.SizeX < 1 || Source.SizeX > 4096 ||
        Source.SizeY < 1 || Source.SizeY > 4096 || Source.NumSlices != 1) return false;
    const bool bHDR = File.EndsWith(TEXT(".hdr"));
    const bool bNormal = Label.EndsWith(TEXT("_Normal"));
    const bool bMask = Label.EndsWith(TEXT("_Mask"));
    const bool bUI = Label.EndsWith(TEXT("_Type")) || Label.EndsWith(TEXT("_Ink"));
    if (bHDR) Source.ChangeFormat(ERawImageFormat::RGBA16F, EGammaSpace::Linear);
    else Source.ChangeFormat(ERawImageFormat::BGRA8, Source.GammaSpace);
    if (bMask || bNormal) Source.GammaSpace = EGammaSpace::Linear;
    auto* Data = Begin<UTexture2D>(Label);
    Data->Source.Init(Source);
    Data->SRGB = !(bMask || bNormal || bHDR);
    Data->CompressionSettings = bUI ? TC_EditorIcon : bNormal ? TC_Normalmap : bMask ? TC_Masks :
        bHDR ? TC_HDR_Compressed : TC_Default;
    if (bUI)
    {
        Data->LODGroup = TEXTUREGROUP_UI;
        Data->MipGenSettings = TMGS_NoMipmaps;
        Data->Filter = TF_Bilinear;
        Data->AddressX = TA_Clamp;
        Data->AddressY = TA_Clamp;
        Data->NeverStream = true;
    }
    else if (File.EndsWith(TEXT(".png")) && !bNormal && !bMask && Label.EndsWith(TEXT("_Plate")))
    {
        // In-world folded paper is also drawn in the hands with a HUD canvas.
        Data->NeverStream = true;
    }
    else if (Label.EndsWith(TEXT("_Twig")))
    {
        Data->bDoScaleMipsForAlphaCoverage = true;
        Data->AlphaCoverageThresholds = FVector4(0,0,0,.29);
        Data->LODGroup = TEXTUREGROUP_World;
    }
    else if (bHDR)
    {
        Data->LODGroup = TEXTUREGROUP_Skybox;
        Data->AddressY = TA_Clamp;
    }
    Data->PostEditChange();
    return Write(Data);
}

// A direct source for diffuse light and rough reflections, independent of
// sky-dome streaming and first-launch pipeline state compilation. Match
// Weather.py's equirectangular UVs to the opening direction in Basin.cpp.
bool DaylightStudy(const FString& File,const FString& Label,float Gain)
{
    FImage Source;
    if (!FImageUtils::LoadImage(*File,Source) || Source.NumSlices!=1 ||
        Source.SizeX!=2*Source.SizeY || Source.SizeX<1024 || Source.SizeX>4096) return false;
    Source.ChangeFormat(ERawImageFormat::RGBA32F,EGammaSpace::Linear);
    const auto Original=Source.AsRGBA32F();
    for (auto& Pixel:Original)
    {
        Pixel=(Pixel*Gain).GetClamped(0.,15.);
        Pixel.A=1.f;
    }
    const FQuat WorldToSky=FQuat(FRotator(19.12,216.08,0))*FQuat(FRotator(21.3,136,0)).Inverse();
    constexpr int32 Size=512;
    FImage Print(2*Size,Size,ERawImageFormat::RGBA16F,EGammaSpace::Linear);
    auto Out=Print.AsRGBA16F();
    auto Fetch=[&](int32 U,int32 V)
    {
        U=(U+Source.SizeX)%Source.SizeX;
        return Original[FMath::Clamp(V,0,Source.SizeY-1)*Source.SizeX+U];
    };
    double Energy=0,Total=0;
    for (int32 J=0;J<Size;++J)
    {
        const double A=(J+.5)*UE_DOUBLE_PI/Size;
        const double Latitude=FMath::Cos(A);
        const double Horizontal=FMath::Sin(A);
        for (int32 I=0;I<2*Size;++I)
        {
            // The texture builder uses the northern meridian through -Y
            // as its centre seam reference. Longitude grows towards +X.
            const double Phi=((I+.5)/Size-1)*UE_DOUBLE_PI;
            const FVector Normal(Horizontal*FMath::Sin(Phi),-Horizontal*FMath::Cos(Phi),Latitude);
            const auto Axis=WorldToSky.RotateVector(Normal);
            const double X=FMath::Atan2(Axis.Y,Axis.X)*Source.SizeX/(2*UE_DOUBLE_PI)-.5;
            const double Y=FMath::Acos(FMath::Clamp(Axis.Z,-1.,1.))*Source.SizeY/UE_DOUBLE_PI-.5;
            const int32 U=FMath::FloorToInt(X),V=FMath::FloorToInt(Y);
            const auto High=FMath::Lerp(Fetch(U,V),Fetch(U+1,V),float(X-U));
            const auto Low=FMath::Lerp(Fetch(U,V+1),Fetch(U+1,V+1),float(X-U));
            const auto Pixel=FMath::Lerp(High,Low,float(Y-V));
            Out[I+J*2*Size]=FFloat16Color(Pixel);
            if (Latitude>0)
            {
                Energy+=Horizontal*Pixel.GetLuminance();
                Total+=Horizontal;
            }
        }
    }
    if (!FMath::IsFinite(Energy) || Energy<Total*.005 || Energy>Total*7.) return false;
    auto* Data=Begin<UTextureCube>(Label);
    Data->Source.Init(Print);
    Data->SRGB=false;
    Data->CompressionSettings=TC_HDR_Compressed;
    Data->LODGroup=TEXTUREGROUP_Skybox;
    Data->MaxTextureSize=256;
    Data->NeverStream=true;
    Data->PostEditChange();
    UE_LOG(LogTemp,Display,TEXT("SURVEY_PRESS dome %s average upper luminance %.4f"),*Label,Energy/Total);
    return Data->Source.IsLongLatCubemap() && Write(Data);
}

// Blender writes indexed positions, a slot table, and per-corner normals and
// UVs. Keep both hard edges and authored normal interpolation at UV seams.
bool Mesh(const FString& File, const FString& Label)
{
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes, *File)) return false;
    FMemoryReader Stream(Bytes);
    uint32 Magic = 0, NV = 0, NT = 0, NS = 0, Flags = 0;
    Stream << Magic << NV << NT << NS << Flags;
    if (Stream.IsError() || Magic != 0x31474250 || !NV || NV > 2000000 || !NT || NT > 1000000 ||
        !NS || NS > 48 || Bytes.Num() != static_cast<int32>(20 + NS * 32 + NV * ((Flags & 4) ? 16 : 12) + NT * 76)) return false;

    FMeshDescription Geometry;
    FStaticMeshAttributes Attributes(Geometry);
    Attributes.Register();
    auto Coordinates = Attributes.GetVertexInstanceUVs();
    Coordinates.SetNumChannels(1);
    auto Positions = Attributes.GetVertexPositions();
    auto Normals = Attributes.GetVertexInstanceNormals();
    auto Colors = Attributes.GetVertexInstanceColors();
    auto Names = Attributes.GetPolygonGroupMaterialSlotNames();
    const bool bSkin = Label == TEXT("Meshes/SK_Chamois");
    if (bSkin && (NS != 1 || !(Flags & 4))) return false;
    auto* Model = bSkin ? nullptr : Begin<UStaticMesh>(Label);
    auto* Default = Read<UMaterial>(TEXT("Materials/M_Bare"));
    if (!Default) return false;
    TArray<FPolygonGroupID> Groups;
    for (uint32 I = 0; I < NS; ++I)
    {
        ANSICHAR Text[33] = {};
        Stream.Serialize(Text, 32);
        const FString Name = ANSI_TO_TCHAR(Text);
        if (!Valid(Name)) return false;
        const FName Slot(*Name);
        auto Group = Geometry.CreatePolygonGroup();
        Groups.Add(Group);
        Names[Group] = Slot;
        if (Model) Model->GetStaticMaterials().Emplace(Default, Slot, Slot);
        else if (Name != TEXT("Fleece")) return false;
    }
    Geometry.ReserveNewVertices(NV);
    Geometry.ReserveNewVertexInstances(NT*3);
    Geometry.ReserveNewTriangles(NT);
    TArray<FVertexID> Points;
    Points.Reserve(NV);
    for (uint32 I = 0; I < NV; ++I)
    {
        FVector3f P;
        Stream << P.X << P.Y << P.Z;
        if (P.ContainsNaN() || P.GetAbsMax() > 420000) return false;
        auto Id = Geometry.CreateVertex();
        Points.Add(Id);
        Positions[Id] = P;
    }
    TArray<FVector4f> Pigment;
    if (Flags & 4)
    {
        Pigment.Reserve(NV);
        for (uint32 I = 0; I < NV; ++I)
        {
            uint8 R=0,G=0,B=0,A=0;
            Stream << R << G << B << A;
            Pigment.Emplace(R/255.f, G/255.f, B/255.f, A/255.f);
        }
    }
    for (uint32 I = 0; I < NT; ++I)
    {
        uint32 Slot = 0, Vertex[3] = {};
        Stream << Slot << Vertex[0] << Vertex[1] << Vertex[2];
        if (Slot >= NS || Vertex[0] >= NV || Vertex[1] >= NV || Vertex[2] >= NV) return false;
        FVertexInstanceID Wedge[3];
        for (int32 J = 0; J < 3; ++J)
        {
            FVector3f N;
            Stream << N.X << N.Y << N.Z;
            if (N.ContainsNaN() || N.IsNearlyZero()) return false;
            Wedge[J] = Geometry.CreateVertexInstance(Points[Vertex[J]]);
            Normals[Wedge[J]] = N.GetSafeNormal();
            Colors[Wedge[J]] = (Flags & 4) ? Pigment[Vertex[J]] : FVector4f(1,1,1,1);
        }
        for (auto Id : Wedge)
        {
            FVector2f UV;
            Stream << UV.X << UV.Y;
            if (UV.ContainsNaN()) return false;
            Coordinates.Set(Id, 0, UV);
        }
        Geometry.CreateTriangle(Groups[Slot], Wedge);
    }
    if (Stream.IsError() || Stream.Tell() != Bytes.Num()) return false;
    if (bSkin) return Skin(FPaths::ChangeExtension(File, TEXT("skin")), Label, Geometry);

    auto& Settings = Model->AddSourceModel().BuildSettings;
    Settings.bRecomputeNormals = false;
    Settings.bRecomputeTangents = true;
    Settings.bUseMikkTSpace = true;
    Settings.bGenerateLightmapUVs = false;
    Settings.bRemoveDegenerates = true;
    Settings.bUseFullPrecisionUVs = true;
    Settings.bUseHighPrecisionTangentBasis = true;
    Settings.DistanceFieldResolutionScale = (Flags & 2) ? 0.f : 1.f;
    Model->GetNaniteSettings().bEnabled = (Flags & 1) != 0;
    if ((Flags & 1) && Label.Contains(TEXT("/SM_Basin")))
    {
        // The conventional path uses the same measured triangles underfoot.
        auto& Nanite = Model->GetNaniteSettings();
        Nanite.FallbackPercentTriangles = 1.f;
        Nanite.FallbackRelativeError = 0.f;
    }
    Model->SetLightMapCoordinateIndex(0);
    Model->CreateMeshDescription(0, MoveTemp(Geometry));
    Model->CommitMeshDescription(0);
    Model->Build(true);
    Model->PostEditChange();
    FAssetCompilingManager::Get().FinishAllCompilation();
    if (Model->GetNumLODs() < 1 || Model->GetNumVertices(0) < 3) return false;
    return Write(Model);
}
}

USurveyPressCommandlet::USurveyPressCommandlet()
{
    IsClient = false;
    IsServer = false;
    IsEditor = true;
    LogToConsole = true;
    ShowErrorCount = true;
}

int32 USurveyPressCommandlet::Main(const FString& Params)
{
    using namespace SurveyPress;
    FString Work, Pass, Only;
    if (!FParse::Value(*Params, TEXT("Work="), Work)) return 2;
    FParse::Value(*Params, TEXT("Pass="), Pass);
    FParse::Value(*Params, TEXT("Only="), Only);
    const bool bReplace = FParse::Param(*Params, TEXT("RebuildGenerated"));
    int32 Written = 0, Kept = 0;
    auto Bake = [&](const FString& Label, auto Create)
    {
        if (!Only.IsEmpty() && !FPaths::GetCleanFilename(Label).MatchesWildcard(Only)) return true;
        if (!bReplace && FPaths::FileExists(Destination(Label))) { ++Kept; return true; }
        if (!Create())
        {
            UE_LOG(LogTemp, Error, TEXT("SURVEY_PRESS failed %s"), *Label);
            return false;
        }
        ++Written;
        UE_LOG(LogTemp, Display, TEXT("SURVEY_PRESS %s"), *Label);
        return true;
    };
    for (FString Kind : {TEXT("Textures"), TEXT("Materials"), TEXT("Meshes")})
    {
        if (!Pass.IsEmpty() && Pass != Kind) continue;
        if (Kind == TEXT("Materials"))
        {
            for (FString Style : {TEXT("Bare"), TEXT("Surface"), TEXT("Earth"), TEXT("Range"),
                TEXT("Lake"), TEXT("Stream"), TEXT("Sky"), TEXT("Boulder"), TEXT("Fissure"), TEXT("Leaf"), TEXT("Haze"),
                TEXT("Plate"), TEXT("Glass"), TEXT("Plume"), TEXT("Mud"), TEXT("Coat"), TEXT("Squall")})
            {
                if (!Bake(TEXT("Materials/M_") + Style, [&] { return CompileSurface(Style); })) return 1;
            }
            continue;
        }
        TArray<FString> Sources;
        IFileManager::Get().FindFiles(Sources, *(Work / Kind / TEXT("*")), true, false);
        Sources.Sort();
        for (const auto& Name : Sources)
        {
            const bool bMesh = Kind == TEXT("Meshes");
            const auto Ext = FPaths::GetExtension(Name).ToLower();
            if (bMesh ? Ext != TEXT("mesh") : !(Ext == TEXT("jpg") || Ext == TEXT("png") || Ext == TEXT("hdr"))) continue;
            const auto Stem = FPaths::GetBaseFilename(Name);
            if (!Valid(Stem)) return 2;
            const bool bSkin = bMesh && Stem == TEXT("Chamois");
            auto Label = Kind + (bSkin ? TEXT("/SK_") : bMesh ? TEXT("/SM_") : TEXT("/T_")) + Stem;
            if (bSkin && !bReplace &&
                FPaths::FileExists(Destination(Label)) != FPaths::FileExists(Destination(TEXT("Meshes/SKEL_Chamois"))))
            {
                UE_LOG(LogTemp, Error, TEXT("SURVEY_PRESS incomplete skeletal pair. Rebuild both assets."));
                return 1;
            }
            auto Source = Work / Kind / Name;
            if (!Bake(Label, [&] { return bMesh ? Mesh(Source, Label) : Texture(Source, Label); })) return 1;
            if (!bMesh && (Stem==TEXT("October_Sky") || Stem==TEXT("Front_Sky")))
            {
                const bool Clear=Stem==TEXT("October_Sky");
                const FString Cube=Kind+(Clear ? TEXT("/C_October") : TEXT("/C_Front"));
                if (!Bake(Cube,[&]{ return DaylightStudy(Source,Cube,Clear ? 2.45f : .58f); })) return 1;
            }
        }
    }
    UE_LOG(LogTemp, Display, TEXT("SURVEY_PRESS complete. Created %d, retained %d."), Written, Kept);
    return Written + Kept > 0 ? 0 : 1;
}

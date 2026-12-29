#include "Press.h"
#include "Materials/Material.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionAppendVector.h"
#include "Materials/MaterialExpressionClamp.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionNormalize.h"
#include "Materials/MaterialExpressionPanner.h"
#include "Materials/MaterialExpressionDepthFade.h"
#include "Materials/MaterialExpressionSine.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialExpressionDotProduct.h"
#include "Materials/MaterialExpressionSingleLayerWaterMaterialOutput.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionVectorParameter.h"

namespace SurveyPress
{
using Node = UMaterialExpression;

class Glaze
{
    UMaterial* M;
    TMap<int32, int32> Next;

    template<typename T>
    T* Part(int32 Column, int32 Tall = 180)
    {
        T* P = NewObject<T>(M);
        M->GetExpressionCollection().AddExpression(P);
        P->MaterialExpressionEditorX = -240 * Column;
        int32& Top = Next.FindOrAdd(Column);
        P->MaterialExpressionEditorY = Top - 780;
        Top += Tall;
        return P;
    }
    Node* Number(const TCHAR* Name, float Value)
    {
        auto* Param = Part<UMaterialExpressionScalarParameter>(10);
        Param->ParameterName = Name;
        Param->DefaultValue = Value;
        return Param;
    }
    Node* Tint(const TCHAR* Name = TEXT("Tint"), FLinearColor Value = FLinearColor::White)
    {
        auto* Param = Part<UMaterialExpressionVectorParameter>(11, 235);
        Param->ParameterName = Name;
        Param->DefaultValue = Value;
        return Param;
    }
    Node* Mul(Node* L, Node* R, int32 X = 2)
    {
        auto* N = Part<UMaterialExpressionMultiply>(X);
        N->A.Connect(0, L);
        N->B.Connect(0, R);
        return N;
    }
    struct Layer
    {
        Node* Color;
        Node* Normal;
        Node* Mask;
    };
    Node* UV = nullptr;
    Node* Vertex = nullptr;
    bool bReady = true;

    Node* Coordinates()
    {
        if (!UV) UV = Part<UMaterialExpressionTextureCoordinate>(14);
        return UV;
    }
    Node* VertexPaint(int32 Channel)
    {
        if (!Vertex) Vertex = Part<UMaterialExpressionVertexColor>(13, 265);
        return Component(Vertex, Channel, 12);
    }
    Node* Component(Node* Source, int32 Channel, int32 X = 3)
    {
        auto* N = Part<UMaterialExpressionMultiply>(X);
        N->A.Connect(Channel, Source);
        N->ConstB = 1;
        return N;
    }
    Node* Packed(Node* Source, int32 Channel)
    {
        auto* N = Part<UMaterialExpressionComponentMask>(2);
        N->Input.Connect(0, Source);
        N->R = Channel == 1;
        N->G = Channel == 2;
        N->B = Channel == 3;
        N->A = false;
        return N;
    }
    Node* Value(float V)
    {
        auto* N = Part<UMaterialExpressionConstant>(12, 118);
        N->R = V;
        return N;
    }
    Node* Color(float R, float G, float B)
    {
        auto* N = Part<UMaterialExpressionConstant3Vector>(12, 206);
        N->Constant = FLinearColor(R,G,B);
        return N;
    }
    Node* Sum(Node* L, Node* R, int32 X=3)
    {
        auto* N = Part<UMaterialExpressionAdd>(X);
        N->A.Connect(0, L);
        N->B.Connect(0, R);
        return N;
    }
    Node* Pair(Node* L, Node* R)
    {
        auto* N = Part<UMaterialExpressionAppendVector>(9);
        N->A.Connect(0, L);
        N->B.Connect(0, R);
        return N;
    }
    Node* Mix(Node* L, Node* R, Node* Alpha, int32 X=3)
    {
        auto* N = Part<UMaterialExpressionLinearInterpolate>(X, 210);
        N->A.Connect(0, L);
        N->B.Connect(0, R);
        N->Alpha.Connect(0, Alpha);
        return N;
    }
    Node* Unit(Node* Source)
    {
        auto* N = Part<UMaterialExpressionNormalize>(1);
        N->VectorInput.Connect(0, Source);
        return N;
    }
    Node* Limit(Node* Source, float Max=1.f, int32 X=3)
    {
        auto* N = Part<UMaterialExpressionClamp>(X, 208);
        N->Input.Connect(0, Source);
        N->MaxDefault = Max;
        return N;
    }
    Node* Sample(const TCHAR* Name, const FString& File, EMaterialSamplerType Type, Node* Coord)
    {
        auto* N = Part<UMaterialExpressionTextureSampleParameter2D>(7, 404);
        N->Texture = Read<UTexture2D>(TEXT("Textures/T_") + File);
        N->ParameterName = Name;
        N->SamplerType = Type;
        N->Coordinates.Connect(0, Coord);
        if (!File.EndsWith(TEXT("_Sky"))) N->SamplerSource = SSM_Wrap_WorldGroupSettings;
        if (!N->Texture) bReady = false;
        return N;
    }
    Layer Paint(const FString& Name, Node* Coord, bool bShared=false)
    {
        auto* C = Sample(bShared ? TEXT("Albedo") : *(Name + TEXT("Color")), Name + TEXT("_Base"), SAMPLERTYPE_Color, Coord);
        auto* N = Sample(bShared ? TEXT("Normal") : *(Name + TEXT("Normal")), Name + TEXT("_Normal"), SAMPLERTYPE_Normal, Coord);
        auto* A = Sample(bShared ? TEXT("ARM") : *(Name + TEXT("ARM")), Name + TEXT("_Mask"), SAMPLERTYPE_Masks, Coord);
        return { C,N,A };
    }
    Layer Strata(const TCHAR* Key, float Scale, Node* Shift)
    {
        auto S = Paint(Key, Mul(Coordinates(), Value(Scale), 8));
        S.Color = Mul(S.Color, Shift, 6);
        return S;
    }
    Layer Blend(const Layer& A, const Layer& B, Node* Alpha, int32 X)
    {
        return { Mix(A.Color,B.Color,Alpha,X), Mix(A.Normal,B.Normal,Alpha,X), Mix(A.Mask,B.Mask,Alpha,X) };
    }
    void Surface()
    {
        auto& P = *M->GetEditorOnlyData();
        auto* Scale = Pair(Number(TEXT("ScaleU"),1),Number(TEXT("ScaleV"),1));
        auto S = Paint(TEXT("Beam"), Mul(Coordinates(),Scale,8), true);
        auto* Dye = Mul(S.Color, Tint());
        P.BaseColor.Connect(0,Dye);
        P.Normal.Connect(0,S.Normal);
        P.AmbientOcclusion.Connect(0,Component(S.Mask,1));
        P.Roughness.Connect(0,Mul(Component(S.Mask,2),Number(TEXT("Rough"),1)));
        P.Metallic.Connect(0,Number(TEXT("Metal"),0));
        P.EmissiveColor.Connect(0,Mul(Dye,Number(TEXT("Glow"),0)));
    }
    void Landscape(bool bFar)
    {
        // Pigments are painted continuously across all neighbouring sectors.
        // On the far horizon, strata span several metres to avoid noisy mip
        // changes when the sight opens to its 12x focal length.
        auto& P = *M->GetEditorOnlyData();
        auto Meadow = Strata(TEXT("Grass"),bFar ? .118f : .398f,Color(.36f,.42f,.29f));
        auto Granite = bFar
            ? Strata(TEXT("Stone"),.065f,Color(1.02f,1.55f,2.45f))
            : Strata(TEXT("Talus"),.524f,Color(.68f,.78f,.84f));
        auto Snow = Strata(TEXT("Rime"),bFar ? .099f : .311f,Color(.96f,.98f,1.f));
        auto* PackedSnow = Number(TEXT("Powder"),0);
        auto Ground = Blend(Meadow, Granite, VertexPaint(2),5);
        if (!bFar)
        {
            auto Path = Strata(TEXT("Trail"),.446f,Color(2.26f,2.19f,1.94f));
            Ground = Blend(Ground, Path, VertexPaint(1),4);
            auto Walked = Strata(TEXT("Drift"),.361f,Color(.98f,1.01f,1.07f));
            Snow = Blend(Snow,Walked,VertexPaint(1),5);
        }
        auto* Fresh = Mul(Number(TEXT("Frost"),0),VertexPaint(4),9);
        // Hard cliff faces, exposed beach and scuffed paths take less snow.
        auto* Shelter = Mix(Value(1.03f),Value(.23f),VertexPaint(2),7);
        auto* Carry = Mix(Shelter,Value(.41f),VertexPaint(1),6);
        auto* Deposit = Mul(PackedSnow,Carry,5);
        auto* White = Limit(Sum(Sum(Fresh,VertexPaint(3),8),Deposit,5),1.f,4);
        auto Result = Blend(Ground,Snow,White,3);
        auto* Macro = Mix(Value(.53f),Value(1.13f),VertexPaint(4),6);
        auto* Saturation = Number(TEXT("Wet"),0);
        auto* Mineral = Sample(TEXT("Outcrop"),TEXT("Moss_Base"),SAMPLERTYPE_Color,
                               Mul(Coordinates(), Value(bFar ? .0044f : .024f),8));
        auto* Greys = Limit(Mul(Packed(Mineral,2),Value(3.2f),5),1.f,4);
        auto* Luma = Mul(Mix(Macro,Mul(Macro,Value(.62f),5),Saturation,4),
                         Mix(Value(.63f),Value(1.34f),Greys,3),2);
        auto* Iced = Mix(Value(.81f),Value(1.09f),VertexPaint(4),4);
        P.BaseColor.Connect(0,Mul(Result.Color,Mix(Luma,Iced,White,2),1));
        P.Normal.Connect(0,Unit(Result.Normal));
        auto* Rough = Packed(Result.Mask,2);
        P.Roughness.Connect(0,Mix(Rough,Value(.54f),Saturation,1));
        P.AmbientOcclusion.Connect(0,Packed(Result.Mask,1));
    }
    void Boulder(bool bCliff)
    {
        auto& P = *M->GetEditorOnlyData();
        auto Stone = Strata(TEXT("Stone"),bCliff ? .336f : .652f,Color(1.42f,1.98f,2.52f));
        auto Moss = Strata(TEXT("Moss"),bCliff ? .354f : .779f,Color(.48f,.57f,.43f));
        auto Lichen = Strata(TEXT("Lichen"),bCliff ? .51f : 1.07f,Color(2.41f,3.04f,3.32f));
        auto Granite = Blend(Stone,Moss,Mul(VertexPaint(1),Value(bCliff ? .33f : .81f),6),5);
        auto Result = Blend(Granite,Lichen,VertexPaint(2),4);
        auto* Luma = Mix(Value(.34f),Value(1.16f),VertexPaint(4),4);
        auto* Rain = Number(TEXT("Wet"),0);
        auto* Deposit = Number(TEXT("Powder"),0);
        auto* Snow = Limit(Mul(Sum(Number(TEXT("Frost"),0),Deposit,6),VertexPaint(3),4),1.f,2);
        auto* Dry = Mul(Result.Color,Luma,3);
        auto* Sheen = Mix(Dry,Mul(Dry,Value(.52f),2),Rain,2);
        auto* Powder = Mul(Color(.81f,.86f,.91f),Mix(Value(.65f),Value(1.f),VertexPaint(4),4));
        P.BaseColor.Connect(0,Mix(Sheen,Powder,Snow,1));
        P.Normal.Connect(0,Unit(Result.Normal));
        P.Roughness.Connect(0,Mix(Packed(Result.Mask,2),Value(.39f),Rain,1));
        P.AmbientOcclusion.Connect(0,Packed(Result.Mask,1));
    }
    void Leaf()
    {
        M->SetShadingModel(MSM_TwoSidedFoliage);
        M->BlendMode = BLEND_Masked;
        M->OpacityMaskClipValue = .29f;
        M->TwoSided = true;
        M->MaxWorldPositionOffsetDisplacement = 9;
        auto& P = *M->GetEditorOnlyData();
        auto* Needles = Sample(TEXT("Twig"),TEXT("Larch_Twig"),SAMPLERTYPE_Color,Coordinates());
        auto* Variation = Mix(Color(.81f,.91f,1.08f),Color(1.13f,1.f,.82f),VertexPaint(1),5);
        auto* Local = Mul(Mul(Needles,Tint(),5),Variation,4);
        auto* Day = Mul(Local,Mix(Value(.47f),Value(1.17f),VertexPaint(4),4),3);
        auto* Ice = Mul(Number(TEXT("Frost"),0),VertexPaint(3),5);
        auto* Deposit = Mul(Number(TEXT("Powder"),0),VertexPaint(4),5);
        auto* Frost = Limit(Sum(Ice,Mul(Deposit,Value(.72f),4)),1.f,3);
        auto* Powder = Mix(Color(.33f,.39f,.46f),Color(.88f,.92f,.97f),VertexPaint(1),4);
        P.BaseColor.Connect(0,Mix(Day,Powder,Frost,2));
        P.SubsurfaceColor.Connect(0,Mul(Local,Number(TEXT("Transmit"),.49f),2));
        P.OpacityMask.Connect(4,Needles);
        P.Opacity.Connect(0,Value(.8f));
        P.Specular.Connect(0,Value(.24f));
        P.Roughness.Connect(0,Value(.81f));
        auto* World = Part<UMaterialExpressionWorldPosition>(13);
        World->WorldPositionShaderOffset = WPT_ExcludeAllShaderOffsets;
        auto* Line = Part<UMaterialExpressionDotProduct>(10);
        Line->A.Connect(0,World);
        Line->B.Connect(0,Color(.00042f,-.00059f,.00012f));
        auto* Wind = Part<UMaterialExpressionSine>(6);
        Wind->Input.Connect(0,Sum(Sum(Number(TEXT("Clock"),0),Line,9),Mul(VertexPaint(2),Value(.12f),9),8));
        auto* Movement = Mul(VertexPaint(3),Mul(Number(TEXT("Sway"),1),Wind,5),4);
        P.WorldPositionOffset.Connect(0,Mul(Color(2.38f,-3.65f,.91f),Movement,2));
    }
    void Haze()
    {
        M->SetShadingModel(MSM_Unlit);
        M->BlendMode = BLEND_Translucent;
        M->TwoSided = true;
        auto& P = *M->GetEditorOnlyData();
        auto* Pan = Part<UMaterialExpressionPanner>(8);
        Pan->Coordinate.Connect(0,Coordinates());
        Pan->SpeedX = -.00048f;
        Pan->SpeedY = 0;
        Pan->bFractionalPart = true;
        auto* Veil = Sample(TEXT("Vapor"),TEXT("Scud"),SAMPLERTYPE_Color,Pan);
        auto* Opacity = Mul(Component(Veil,4,5),Number(TEXT("Density"),.53f),4);
        auto* Fade = Part<UMaterialExpressionDepthFade>(2);
        Fade->InOpacity.Connect(0,Opacity);
        Fade->FadeDistanceDefault=20500;
        P.Opacity.Connect(0,Fade);
        P.EmissiveColor.Connect(0,Mul(Veil,Tint()));
    }
    void Squall()
    {
        M->SetShadingModel(MSM_Unlit);
        M->BlendMode = BLEND_Translucent;
        M->TwoSided = true;
        auto& P = *M->GetEditorOnlyData();
        auto* Fade = Part<UMaterialExpressionDepthFade>(2);
        Fade->InOpacity.Connect(0,Mul(VertexPaint(1),Number(TEXT("Density"),.29f),4));
        Fade->FadeDistanceDefault=19;
        P.Opacity.Connect(0,Fade);
        P.EmissiveColor.Connect(0,Tint());
    }
    void Sky()
    {
        M->SetShadingModel(MSM_Unlit);
        M->TwoSided = true;
        M->bIsSky = true;
        auto Backdrop = [&](const TCHAR* Name, float EV)
        {
            auto* HDR = Sample(Name,FString(Name) + TEXT("_Sky"),SAMPLERTYPE_LinearColor,Coordinates());
            return Limit(Mul(HDR,Value(EV),6),15.f,5);
        };
        auto* A = Backdrop(TEXT("October"),2.45f);
        auto* B = Backdrop(TEXT("Twilight"),.48f);
        auto* C = Backdrop(TEXT("Front"),.58f);
        auto* Afternoon = Mix(A,B,Number(TEXT("Dusk"),0),4);
        auto* Clouds = Mix(Afternoon,C,Number(TEXT("Rain"),0),3);
        M->GetEditorOnlyData()->EmissiveColor.Connect(0,Mul(Clouds,Tint()));
    }
    void Water(bool bStream)
    {
        M->SetShadingModel(MSM_SingleLayerWater);
        auto& P = *M->GetEditorOnlyData();
        auto Wave = [&](const TCHAR* Name, float Tile, float E, float S)
        {
            auto* N = Part<UMaterialExpressionPanner>(8);
            N->Coordinate.Connect(0,Mul(Coordinates(),Value(Tile),9));
            N->SpeedX = E;
            N->SpeedY = S;
            N->bFractionalPart = true;
            return Sample(Name,TEXT("Ripple_Normal"),SAMPLERTYPE_Normal,N);
        };
        auto* Long = Wave(TEXT("Wind"),bStream ? .43f : .118f,.023f,bStream ? -.34f : .016f);
        auto* Fine = Wave(TEXT("Swell"),bStream ? .90f : .39f,-.062f,bStream ? -.67f : -.031f);
        auto* Slopes = Mix(Long,Fine,VertexPaint(3),6);
        auto* Gust = Number(TEXT("Gust"),bStream ? .88f : .31f);
        P.Normal.Connect(0,Unit(Mix(Color(0,0,1),Slopes,Gust,4)));
        P.Specular.Connect(0,Value(.28f));
        P.Roughness.Connect(0,Mix(Value(.081f),Value(.21f),Gust,4));
        P.Opacity.Connect(0,Mix(Value(.018f),Value(.083f),VertexPaint(1),5));
        P.BaseColor.Connect(0,Mix(Color(.009f,.044f,.052f),Color(.14f,.19f,.17f),VertexPaint(2),3));
        auto* WaterNode = Part<UMaterialExpressionSingleLayerWaterMaterialOutput>(2,295);
        WaterNode->ScatteringCoefficients.Connect(0,Color(.00035f,.00125f,.00140f));
        WaterNode->AbsorptionCoefficients.Connect(0,Color(.0062f,.0021f,.00175f));
        WaterNode->PhaseG.Connect(0,Value(.16f));
        WaterNode->ColorScaleBehindWater.Connect(0,Color(.66f,.84f,.89f));
    }
    void Plate()
    {
        auto& P = *M->GetEditorOnlyData();
        auto* Ink = Sample(TEXT("Face"),TEXT("Lodge_Plate"),SAMPLERTYPE_Color,Coordinates());
        auto* Dye = Mul(Ink,Tint(),4);
        P.BaseColor.Connect(0,Dye);
        P.EmissiveColor.Connect(0,Mul(Dye,Number(TEXT("Glow"),0)));
        P.Metallic.Connect(0,Number(TEXT("Metal"),0));
        P.Roughness.Connect(0,Number(TEXT("Rough"),.57f));
    }
    void Coat()
    {
        auto& P = *M->GetEditorOnlyData();
        auto* Mask = Sample(TEXT("Hair"),TEXT("Pelage_Plate"),SAMPLERTYPE_Color,Coordinates());
        auto* Bases = Sample(TEXT("Skin"),TEXT("Hide_Normal"),SAMPLERTYPE_Normal,Coordinates());
        auto* Pattern = Pair(Pair(VertexPaint(1),VertexPaint(2)),VertexPaint(3));
        auto* Amount = Mix(Value(.53f),Value(1.95f),Packed(Mask,1),4);
        P.BaseColor.Connect(0,Mul(Mul(Pattern,Tint(),4),Amount));
        P.Normal.Connect(0,Unit(Mix(Color(0,0,1),Bases,Value(.47f),3)));
        P.Specular.Connect(0,Value(.31f));
        P.Roughness.Connect(0,Value(.83f));
    }
    void Mud()
    {
        M->BlendMode = BLEND_Translucent;
        M->TranslucencyLightingMode = TLM_SurfacePerPixelLighting;
        auto& P = *M->GetEditorOnlyData();
        auto* Ink = Sample(TEXT("Face"),TEXT("Heel_Plate"),SAMPLERTYPE_Color,Coordinates());
        P.BaseColor.Connect(0,Mul(Ink,Tint(),4));
        P.Opacity.Connect(0,Mul(Component(Ink,4,5),Number(TEXT("Transmit"),.98f),4));
        P.Specular.Connect(0,Value(.28f));
        P.Roughness.Connect(0,Value(.74f));
    }
    void Glass()
    {
        M->BlendMode = BLEND_Translucent;
        M->TranslucencyLightingMode = TLM_SurfacePerPixelLighting;
        M->TwoSided = true;
        auto& P = *M->GetEditorOnlyData();
        P.BaseColor.Connect(0,Tint());
        P.Opacity.Connect(0,Number(TEXT("Transmit"),.18f));
        P.Metallic.Connect(0,Value(.15f));
        P.Specular.Connect(0,Value(.83f));
        P.Roughness.Connect(0,Value(.16f));
    }
    void Plume()
    {
        M->SetShadingModel(MSM_Unlit);
        M->BlendMode = BLEND_Translucent;
        M->TwoSided = true;
        auto& P = *M->GetEditorOnlyData();
        auto* Pan = Part<UMaterialExpressionPanner>(8);
        Pan->Coordinate.Connect(0,Coordinates());
        Pan->SpeedX = -.017f;
        Pan->SpeedY = .123f;
        Pan->bFractionalPart = true;
        auto* Veil = Sample(TEXT("Steam"),TEXT("Scud"),SAMPLERTYPE_Color,Pan);
        auto* Weight = Mul(VertexPaint(4),Number(TEXT("Density"),.68f),5);
        auto* Fade = Part<UMaterialExpressionDepthFade>(2);
        Fade->InOpacity.Connect(0,Mul(Component(Veil,4,5),Weight,4));
        Fade->FadeDistanceDefault=24;
        P.Opacity.Connect(0,Fade);
        P.EmissiveColor.Connect(0,Mul(Veil,Tint()));
    }
    void Bare()
    {
        auto& P = *M->GetEditorOnlyData();
        auto* Dye = Tint();
        P.BaseColor.Connect(0, Dye);
        P.EmissiveColor.Connect(0, Mul(Dye, Number(TEXT("Glow"), 0)));
        P.Metallic.Connect(0, Number(TEXT("Metal"), 0));
        P.Roughness.Connect(0, Number(TEXT("Rough"), .67f));
    }
public:
    bool Create(const FString& Style)
    {
        M = Begin<UMaterial>(TEXT("Materials/M_") + Style);
        M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
        if (Style == TEXT("Coat")) M->SetUsageByFlag(MATUSAGE_SkeletalMesh, true);
        if (Style == TEXT("Bare") || Style == TEXT("Surface") || Style == TEXT("Plate") || Style == TEXT("Boulder") || Style == TEXT("Fissure"))
            M->SetUsageByFlag(MATUSAGE_Nanite, true);
        if (Style == TEXT("Bare")) Bare();
        else if (Style == TEXT("Surface")) Surface();
        else if (Style == TEXT("Plate")) Plate();
        else if (Style == TEXT("Mud")) Mud();
        else if (Style == TEXT("Coat")) Coat();
        else if (Style == TEXT("Glass")) Glass();
        else if (Style == TEXT("Plume")) Plume();
        else if (Style == TEXT("Earth")) Landscape(false);
        else if (Style == TEXT("Range")) Landscape(true);
        else if (Style == TEXT("Boulder")) Boulder(false);
        else if (Style == TEXT("Fissure")) Boulder(true);
        else if (Style == TEXT("Leaf")) Leaf();
        else if (Style == TEXT("Sky")) Sky();
        else if (Style == TEXT("Squall")) Squall();
        else if (Style == TEXT("Haze")) Haze();
        else if (Style == TEXT("Lake")) Water(false);
        else if (Style == TEXT("Stream")) Water(true);
        else return false;
        if (!bReady) return false;
        M->PostEditChange();
        return Write(M);
    }
};

bool CompileSurface(const FString& Style)
{
    return Glaze().Create(Style);
}
}

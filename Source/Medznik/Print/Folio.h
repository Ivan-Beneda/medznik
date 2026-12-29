#pragma once
#include "CoreMinimal.h"
#include "World/Expedition.h"

class AFieldNotes;
class FFieldwork;
class UTexture2D;

namespace SurveyPrint
{
using Action=basin::Act;
using Sheet=basin::Page;
using Tint=FLinearColor;

inline Tint Dye(uint32 RGB,float Alpha=1)
{
    auto Value=Tint::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
    Value.A=Alpha;
    return Value;
}
inline Tint Thin(Tint Value,float Alpha)
{
    Value.A*=Alpha;
    return Value;
}
inline const Tint Soot=Dye(0x101615), Deep=Dye(0x101e1c), Black=Dye(0x040808);
inline const Tint TypeBlack=Dye(0x22302c), DarkBlue=Dye(0x204e5a), SlipRed=Dye(0x9b2c1a);
inline const Tint Cloud=Dye(0xfff9e9), Milk=Dye(0xefe7ce), Paper=Dye(0xece2c9);
inline const Tint Copper=Dye(0xe76a3d), Lit=Dye(0xffc578), Gold=Dye(0xf4deaa);
inline const Tint Sage=Dye(0xc3d0c7), Engraved=Dye(0xb9b59d);
enum Face : uint8 { Sans, Heavy, Mono, Body, Strong, Hand };
enum Align : uint8 { Left, Centre, Right };

class FPressroom
{
    FFieldwork& Session;
    AFieldNotes& HUD;
    const basin::Expedition& G;
    const basin::Record& R;
    const basin::Preferences& O;
    float Scale=1,W=1600,H=900,CX=800,CY=450;
    bool EN=false,High=false,Pad=false;
    Tint Light,Muted,Signal,Ink,Note,Red,Blue;
    const TCHAR* L(const TCHAR* Slovak,const TCHAR* English) const { return EN?English:Slovak; }
    float Em(float Size) const { return Size*(.90f+.1f*O.text); }
    void Rect(float X,float Y,float Width,float Height,Tint Colour);
    void Stroke(float X,float Y,float EndX,float EndY,Tint Colour,float Weight=1);
    void Loop(float X,float Y,float Radius,Tint Colour,float Weight=1,int Steps=36);
    void Image(const TCHAR* Motif,float X,float Y,float Width,float Height,Tint Colour=Tint::White,
        float Angle=0,float U=0,float V=0,float SpanU=1,float SpanV=1);
    void Glow(float X,float Y,float Width,float Height,float Alpha=.8f);
    void Hit(float X,float Y,float Width,float Height,Action Key=Action::Use,int Index=-1);
    void Problem(const TCHAR* Detail);
    float WidthOf(Face Cut,float Size,const FString& Line,float Space=0) const;
    float Word(Face Cut,float Size,float X,float Baseline,Tint Colour,const FString& Line,
        Align Anchor=Left,float MaxWidth=0,float Space=0,bool Shadow=false);
    TArray<FString> Fold(Face Cut,float Size,const FString& Text,float Span) const;
    float Lines(Face Cut,float Size,float X,float Y,float Span,float Depth,Tint Colour,
        const FString& Text,float Interline=1.19f,Align Anchor=Left,bool Shadow=false);
    void Cap(float X,float Y,Tint Colour,const FString& Line,float Span=0,Align Anchor=Left);
    void Accent(float X,float Y,float Length,Tint Colour);
    void Tick(float X,float Y,float Size,Tint Colour,bool Complete);
    void Leaf(float X,float Y,float Width,float Height,float Angle=0);
    void Hint(float X,float Y,const FString& Key,const FString& Line,Tint Colour,float Limit=0,bool Dark=false);
    FString Binding(const FString& Key) const;
    FString Controls(const FString& Copy) const;
    void Footer(float X,float Y,float Span,const FString& Title);
    void Notice();
    void StorageWarning();
    void Writing();
    void Title();
    void Trail();
    void Reticle();
    void Introduction();
    void Inspection();
    void Binder();
    void Settings();
    void Guide();
    void Credits();
    void Atlas();
    void Book();
    void Pack();
    void Notelet();
    void Sketch(basin::Paper Index,float X,float Y,float Size,float Angle=0);
    void Connection(float X,float Y,float Span,const FString& Header);
    void Reply(int I,float X,float Y,float Span,const FString& Text,bool Enabled=true);
    void Voice();
    void Switchboard();
    void Gauge();
    void Assay();
    void Ruling();
    void Decision();
    void Outcome();
    FString Task(bool Expanded=false) const;
    FString Finding(basin::Stop Place) const;
    FString Beacon(basin::Beacon SignalType) const;
    FString AlertText() const;
    FString Verdict(basin::Ending End) const;
    FString Rationale(basin::Ending End) const;
    FString Evidence(basin::Ending End) const;
    FString Owner(basin::Witness Person) const;
    FString Quote(basin::Witness Person,int Choice) const;
    FString Coda(basin::Witness Person) const;
    FString Direction(basin::Point Place) const;
    void Run();
public:
    FPressroom(FFieldwork& Live,AFieldNotes& OnGlass,int32 Width,int32 Height);
};
}

#include "Print/Folio.h"
#include "Fieldwork.h"
#include "AlpineMode.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"

namespace SurveyPrint
{
namespace Inkshop
{
struct FLetter
{
    uint16 X,Y;
    uint8 W,H;
    int8 L,T;
    uint16 Advance;
};
#include "Print/Faces.inc"
int Index(TCHAR C)
{
    if (C>=32 && C<=126) return C-32;
    for (int I=95;I<int(UE_ARRAY_COUNT(Alphabet))-1;++I)
        if (C==Alphabet[I]) return I;
    return -1;
}
}

FPressroom::FPressroom(FFieldwork& Live,AFieldNotes& OnGlass,int32 Width,int32 Height)
    :Session(Live),HUD(OnGlass),G(Live.Game),R(G.field),O(G.options)
{
    Scale=FMath::Min(Height/900.f,Width/1180.f);
    W=Width/Scale;
    Live.PrintAspect=float(Width)/Height;
    H=Height/Scale;
    CX=W*.5f;
    CY=H*.5f;
    EN=O.english;
    Pad=Live.bControllerHints;
    High=O.contrast;
    Light=High?Tint::White:Cloud;
    Muted=High?Light:Sage;
    Signal=High?Dye(0xffe267):Lit;
    Ink=High?Tint::Black:TypeBlack;
    Note=High?Dye(0xfffef3):Paper;
    Red=High?Dye(0x711600):SlipRed;
    Blue=High?Dye(0x002f46):DarkBlue;
    Live.Targets.Reset();
    if (Live.PreviousLeaf!=G.page)
    {
        Live.PreviousLeaf=G.page;
        Live.SelectorY=-1;
    }
    Run();
}

void FPressroom::Rect(float X,float Y,float Width,float Height,Tint Colour)
{
    if (Width>0 && Height>0)
        HUD.DrawRect(Colour,X*Scale,Y*Scale,Width*Scale,Height*Scale);
}
void FPressroom::Stroke(float X,float Y,float EndX,float EndY,Tint Colour,float Weight)
{
    if (FMath::IsNearlyEqual(Y,EndY))
    {
        const float Pen=FMath::Max(1/Scale,Weight);
        Rect(FMath::Min(X,EndX),Y-Pen*.5f,FMath::Abs(EndX-X),Pen,Colour);
    }
    else if (FMath::IsNearlyEqual(X,EndX))
    {
        const float Pen=FMath::Max(1/Scale,Weight);
        Rect(X-Pen*.5f,FMath::Min(Y,EndY),Pen,FMath::Abs(EndY-Y),Colour);
    }
    else HUD.DrawLine(X*Scale,Y*Scale,EndX*Scale,EndY*Scale,Colour,FMath::Max(1.f,Weight*Scale));
}
void FPressroom::Loop(float X,float Y,float Radius,Tint Colour,float Weight,int Steps)
{
    for (int I=0;I<Steps;++I)
    {
        const float A=UE_TWO_PI*I/Steps;
        const float B=UE_TWO_PI*(I+1)/Steps;
        Stroke(X+Radius*FMath::Cos(A),Y+Radius*FMath::Sin(A),X+Radius*FMath::Cos(B),
            Y+Radius*FMath::Sin(B),Colour,Weight);
    }
}
void FPressroom::Image(const TCHAR* Motif,float X,float Y,float Width,float Height,Tint Colour,
    float Angle,float U,float V,float SpanU,float SpanV)
{
    if (auto* Stamp=Session.Texture(Motif))
        HUD.DrawTexture(Stamp,X*Scale,Y*Scale,Width*Scale,Height*Scale,U,V,SpanU,SpanV,
            Colour,BLEND_Translucent,1,false,Angle,FVector2D(.5,.5));
}
void FPressroom::Glow(float X,float Y,float Width,float Height,float Alpha)
{
    const float Base=High?FMath::Min(1.f,Alpha+.11f):Alpha*.82f;
    Image(TEXT("Halo_Ink"),X-Width*.5f,Y-Height*.5f,Width,Height,Thin(Black,Base));
}
void FPressroom::Hit(float X,float Y,float Width,float Height,Action Key,int Index)
{
    if (X<-.01f || Y<-.01f || X+Width>W+.1f || Y+Height>H+.1f)
        Problem(TEXT("Off-screen input area"));
    Session.Targets.Add(FFieldwork::FTarget{X*Scale,Y*Scale,Width*Scale,Height*Scale,Index,Key});
}
void FPressroom::Problem(const TCHAR* Detail)
{
    if (Session.Exercise && !Session.bProofError)
    {
        UE_LOG(LogTemp,Error,TEXT("MEDZNIK proof page %d selection %d, %s"),int(G.page),G.pick,Detail);
        Session.bProofError=true;
    }
}
float FPressroom::WidthOf(Face Cut,float Size,const FString& Line,float Space) const
{
    using namespace Inkshop;
    const int K=Size*Scale<=31?0:1;
    const float Unit=Size/HeightInPixels[K];
    float Width=0;
    for (const TCHAR C:Line)
    {
        const int I=Index(C);
        if (I>=0) Width+=Type[int(Cut)][K][I].Advance*(Unit/64)+Space;
    }
    return FMath::Max(0.f,Width-Space);
}
float FPressroom::Word(Face Cut,float Size,float X,float Baseline,Tint Colour,const FString& Line,
    Align Anchor,float MaxWidth,float Space,bool Shadow)
{
    using namespace Inkshop;
    const float Original=WidthOf(Cut,Size,Line,Space);
    if (Original<=0) return 0;
    const float Ratio=MaxWidth>0 ? FMath::Min(1.f,MaxWidth/Original) : 1.f;
    const float Span=Original*Ratio;
    if (Ratio<.65f) Problem(*FString::Printf(TEXT("Narrow %.2f %s"),Ratio,*Line));
    const float Origin=X-Span*(Anchor==Right?1.f:Anchor==Centre?.5f:0.f);
    const int K=Size*Scale<=31?0:1;
    const float Unit=Size/HeightInPixels[K];
    const float UX=Unit*Scale*Ratio,UY=Scale*Unit;
    auto* Stamp=Session.Texture(PageName[int(Cut)]);
    if (!Stamp) return 0;
    auto Strike=[&](float DX,float DY,Tint Pen)
    {
        float Cursor=Origin*Scale+DX;
        const float Base=FMath::RoundToFloat(Baseline*Scale)+DY;
        for (const TCHAR C:Line)
        {
            int I=Index(C);
            if (I<0)
            {
                Problem(*FString::Printf(TEXT("Unprinted glyph U+%04X"),uint32(C)));
                I=Index('?');
            }
            const auto& Cell=Type[int(Cut)][K][I];
            if (Cell.W)
            {
                const float PX=Cursor+Cell.L*UX;
                const float PY=Base+Cell.T*UY;
                HUD.DrawTexture(Stamp,PX,PY,Cell.W*UX,Cell.H*UY,
                    float(Cell.X)/SheetWidth,float(Cell.Y)/SheetHeight,
                    float(Cell.W)/SheetWidth,float(Cell.H)/SheetHeight,Pen);
            }
            Cursor+=Cell.Advance*(UX/64)+Space*Scale*Ratio;
        }
    };
    if (Shadow)
    {
        Strike(0,FMath::Max(1.f,2.f*Scale),Thin(Black,.87f));
        if (High) Strike(0,-1.f,Thin(Black,.8f));
    }
    Strike(0,0,Colour);
    return Span;
}

TArray<FString> FPressroom::Fold(Face Cut,float Size,const FString& Text,float Span) const
{
    TArray<FString> Out,Paragraphs;
    Text.ParseIntoArray(Paragraphs,TEXT("\n"),false);
    for (const auto& Block:Paragraphs)
    {
        FString Line;
        TArray<FString> Words;
        Block.ParseIntoArray(Words,TEXT(" "),true);
        // Keep a measurement and its unit on one line, including on the
        // narrow field card and at the largest text setting.
        for (int32 I=Words.Num()-1;I>0;--I)
        {
            const auto& Previous=Words[I-1];
            if (Previous.IsEmpty() || !FChar::IsDigit(Previous[Previous.Len()-1])) continue;
            const auto& Token=Words[I];
            const FString Units=(Token.EndsWith(TEXT(",")) || Token.EndsWith(TEXT(".")))?Token.LeftChop(1):Token;
            if (Units==TEXT("m") || Units==TEXT("km") || Units==TEXT("ml"))
            {
                Words[I-1]+=TEXT(" ")+Token;
                Words.RemoveAt(I);
            }
        }
        for (const auto& Piece:Words)
        {
            const FString Next=Line.IsEmpty()?Piece:Line+TEXT(" ")+Piece;
            if (!Line.IsEmpty() && WidthOf(Cut,Size,Next)>Span)
            {
                Out.Add(Line);
                Line=Piece;
            }
            else Line=Next;
        }
        Out.Add(Line);
    }
    return Out;
}
float FPressroom::Lines(Face Cut,float Size,float X,float Y,float Span,float Depth,Tint Colour,
    const FString& Text,float Interline,Align Anchor,bool Shadow)
{
    float PrintSize=Size;
    auto Rows=Fold(Cut,PrintSize,Text,Span);
    auto Height=[&](){return PrintSize*(1.06f+Interline*FMath::Max(0,Rows.Num()-1));};
    while (Height()>Depth && PrintSize>Size*.79f)
    {
        PrintSize-=.5f;
        Rows=Fold(Cut,PrintSize,Text,Span);
    }
    if (Height()>Depth+1.f)
        Problem(*FString::Printf(TEXT("Crowded text %.0f/%.0f %s"),Height(),Depth,*Text.Left(34)));
    const float Start=Anchor==Right?X+Span:Anchor==Centre?X+Span*.5f:X;
    float Base=Y+PrintSize*.817f;
    for (const auto& Row:Rows)
    {
        Word(Cut,PrintSize,Start,Base,Colour,Row,Anchor,Span,0,Shadow);
        Base+=Interline*PrintSize;
    }
    return Height();
}
void FPressroom::Cap(float X,float Y,Tint Colour,const FString& Line,float Span,Align Anchor)
{
    Word(Heavy,Em(20),X,Y,Colour,Line.ToUpper(),Anchor,Span,1.8f);
}
void FPressroom::Accent(float X,float Y,float Length,Tint Colour)
{
    Rect(X,Y,Length,4,Colour);
    Rect(X,Y+8,Length,1,Colour);
}
void FPressroom::Tick(float X,float Y,float Size,Tint Colour,bool Complete)
{
    Loop(X,Y,Size*.49f,Colour,1.9f,18);
    if (!Complete) return;
    Stroke(X-Size*.24f,Y-Size*.07f,X,Y+Size*.23f,Colour,2.9f);
    Stroke(X,Y+Size*.23f,X+Size*.57f,Y-Size*.56f,Colour,2.9f);
}
void FPressroom::Leaf(float X,float Y,float Width,float Height,float Angle)
{
    Image(TEXT("Fiber_Ink"),X+6,Y+9,Width,Height,Thin(Black,.51f),Angle);
    Image(TEXT("Fiber_Ink"),X,Y,Width,Height,Tint::White,Angle);
    if (High) Rect(X,Y,Width,Height,Thin(Note,.82f));
}
FString FPressroom::Binding(const FString& Key) const
{
    if (!Pad) return Key;
    if (Key==TEXT("ESC")) return TEXT("B");
    if (G.page==Sheet::Guide)
    {
        if (Key==TEXT("A")) return TEXT("<");
        if (Key==TEXT("D")) return TEXT(">");
        return Key;
    }
    if (Key==TEXT("E") || Key==TEXT("ENTER")) return TEXT("A");
    if (Key==TEXT("F")) return G.page==Sheet::Map?TEXT("Y"):TEXT("LT");
    if (Key==TEXT("H")) return TEXT("RS");
    if (Key==TEXT("N")) return TEXT("LT");
    if (Key==TEXT("Q")) return G.page==Sheet::Scope?TEXT("D >"):TEXT("LB");
    if (Key==TEXT("R")) return TEXT("D v");
    if (Key==TEXT("M")) return TEXT("View");
    if (Key==TEXT("T")) return TEXT("Y");
    if (Key==TEXT("I")) return G.page==Sheet::Book?TEXT("Y"):TEXT("D >");
    if (Key==TEXT("J")) return G.page==Sheet::Pack?TEXT("Y"):TEXT("D ^");
    if (Key==TEXT("L")) return G.page==Sheet::Pack?TEXT("X"):TEXT("D <");
    if (Key==TEXT("WASD")) return TEXT("LS");
    if (Key==TEXT("Shift")) return TEXT("LB");
    if (Key==TEXT("A")) return TEXT("D <");
    if (Key==TEXT("D")) return TEXT("D >");
    if (Key==TEXT("+")) return TEXT("RB");
    if (Key==TEXT("±")) return TEXT("RB X");
    if (Key==TEXT("A D") || Key==TEXT("A  D")) return TEXT("< >");
    if (Key==TEXT("W S")) return TEXT("^ v");
    return Key;
}
FString FPressroom::Controls(const FString& Copy) const
{
    // Commands in prose are resolved at presentation time. The same
    // entry can be opened with a controller and reread with a keyboard.
    FString Result;
    int32 Start=0;
    for (;;)
    {
        const int32 Open=Copy.Find(TEXT("{"),ESearchCase::CaseSensitive,ESearchDir::FromStart,Start);
        if (Open==INDEX_NONE) break;
        const int32 Close=Copy.Find(TEXT("}"),ESearchCase::CaseSensitive,ESearchDir::FromStart,Open+1);
        if (Close==INDEX_NONE) break;
        Result+=Copy.Mid(Start,Open-Start);
        Result+=Binding(Copy.Mid(Open+1,Close-Open-1));
        Start=Close+1;
    }
    return Start?Result+Copy.Mid(Start):Copy;
}
void FPressroom::Hint(float X,float Y,const FString& Key,const FString& Line,Tint Colour,float Limit,bool Dark)
{
    const Tint KeyTone=Dark?Red:Signal;
    float Lead=Word(Mono,Em(21),X,Y,KeyTone,Binding(Key),Left,0,0,!Dark);
    Lead+=12;
    Word(Sans,Em(23),X+Lead,Y,Colour,Line,Left,Limit>0?Limit-Lead:0,0,!Dark);
}
void FPressroom::Footer(float X,float Y,float Span,const FString& TitleText)
{
    Stroke(X,Y-32,X+Span,Y-32,Thin(Ink,.49f),1.2f);
    Hint(X,Y,TEXT("ESC"),TitleText,Ink,Span*.6f,true);
    Hit(X,Y-28,Span*.54f,39,Action::Back);
    Word(Mono,Em(19),X+Span,Y,Blue,Pad?L(TEXT("SK"),TEXT("EN")):L(TEXT("F2  EN"),TEXT("F2  SK")),Right);
    Hit(X+Span-126,Y-28,126,39,Action::Language);
}
void FPressroom::StorageWarning()
{
    using Problem=basin::book::Issue;
    EN=Session.bWarningEnglish;
    const bool Leaving=Session.bConfirmDiscard;
    const bool Opening=Session.bOpeningBook;
    const float X=CX-465,Y=CY-253,Span=820;
    Rect(0,0,W,H,Thin(Black,.76f));
    Image(TEXT("Fiber_Ink"),X+26,Y-5,930,507,Dye(0xc3b593),-3.1f);
    Leaf(X,Y,930,506);
    Cap(X+55,Y+64,Red,L(TEXT("Kontrola zápisníka"),TEXT("Journal check")),Span-260);
    Word(Mono,Em(22),X+875,Y+64,Blue,(Pad?FString(TEXT("View  ")):FString(TEXT("F2  ")))+
        L(TEXT("English"),TEXT("Slovenčina")),Right,251);
    Hit(X+620,Y+30,259,55,Action::Language);
    Accent(X+55,Y+91,Span,Ink);
    const auto Heading=Leaving?Opening?L(TEXT("Zavrieť hru?"),TEXT("Quit the game?")):
        L(TEXT("Odísť bez potvrdenia zápisu?"),TEXT("Quit without verifying the save?")):
        Opening?L(TEXT("Zápisník sa nedá otvoriť"),TEXT("The journal cannot be opened")):
        L(TEXT("Zápis sa nepodarilo overiť"),TEXT("Could not verify the save"));
    Word(Strong,Em(40),X+55,Y+166,Ink,Heading,Left,Span);
    const auto Detail=[&]()
    {
        if (Leaving) return Opening?
            L(TEXT("Uložené pozície ostanú bez zmeny."),TEXT("Saved expeditions will remain untouched.")):
            L(TEXT("Môžeš prísť o zmeny od posledného overeného zápisu. Tlačidlom späť sa vrátiš ku kontrole."),
              TEXT("Changes since the last verified save may be lost. Go back to retry the check."));
        switch (Session.BookIssue)
        {
            case Problem::InUse:return L(
                TEXT("Tento zápisník už používa iná spustená hra. Najprv ju riadne zatvor a potom to skús znova."),
                TEXT("Another game is using this journal. Close that game normally, then try again here."));
            case Problem::Changed:return L(
                TEXT("Súbory sa zmenili alebo nepatria k sebe. Hra ich nebude prepisovať. Skontroluj obe stránky zápisníka."),
                TEXT("The files changed or no longer match. The game will not overwrite them. Check both journal pages."));
            case Problem::Unknown:return L(
                TEXT("Formát súborov nie je známy alebo chýba platná stránka. Skontroluj verziu hry a oba súbory."),
                TEXT("The format is unfamiliar or a valid page is missing. Check the game version and both files."));
            case Problem::Invalid:return L(
                TEXT("Stav výpravy neprešiel kontrolou. Hra neuloží neplatné údaje. Skontroluj súbory hry."),
                TEXT("The expedition failed validation. No invalid entry will be saved. Check the game files."));
            default:return L(
                TEXT("Skontroluj voľné miesto a prístup k uloženým pozíciám. Kým sa zápis nepotvrdí, nevypínaj počítač."),
                TEXT("Check free space and access to the save folder. Keep the computer on until the save is verified."));
        }
    };
    Lines(Body,Em(29),X+55,Y+203,Span,154,Ink,Detail());
    Stroke(X+55,Y+376,X+875,Y+376,Thin(Ink,.6f));
    Hint(X+55,Y+440,TEXT("E"),Leaving?
        L(TEXT("Ukončiť hru"),TEXT("Quit game")):L(TEXT("Skúsiť znova"),TEXT("Retry")),Ink,381,true);
    Hint(X+481,Y+440,TEXT("ESC"),Leaving?
        L(TEXT("Späť"),TEXT("Go back")):L(TEXT("Zavrieť hru…"),TEXT("Quit game…")),Ink,390,true);
    Hit(X+51,Y+394,384,73,Action::Use);
    Hit(X+477,Y+394,404,73,Action::Back);
}

void FPressroom::Writing()
{
    const double Now=FPlatformTime::Seconds();
    const bool Active=Session.WritingSince!=0.;
    if (!Active && Session.CheckedUntil<=Now) return;
    const float Fade=Active || O.reduced?1.f:FMath::Min(1.f,float(Session.CheckedUntil-Now)*5.5f);
    // The open ring closes with a tick only after flush, close and readback.
    const float X=W-32,Y=31;
    Glow(X,Y,111,113,.93f*Fade);
    const auto Pen=Thin(Active?Signal:Light,Fade);
    Tick(X,Y,28,Pen,!Active);
    if (!Active) return;
    Stroke(X-5,Y+5,X+6,Y-6,Pen,3.8f);
    Stroke(X-6,Y+7,X-3,Y+6,Pen,1.3f);
    if (Now-Session.WritingSince<.20) return;
    Glow(CX,26,817,100,.98f);
    Word(Heavy,Em(23),CX,34,Signal,
        L(TEXT("Zapisujem. Nevypínaj počítač."),TEXT("Saving. Keep the computer on.")),Centre,708,0,true);
}

void FPressroom::Run()
{
    if (Session.BookBlocked()) { StorageWarning(); return; }
    switch (G.page)
    {
        case Sheet::Title:case Sheet::Pause:Title();break;
        case Sheet::Walk:case Sheet::Ride:Trail();break;
        case Sheet::Scope:Reticle();break;
        case Sheet::Inspect:Inspection();break;
        case Sheet::Brief:Introduction();break;
        case Sheet::Slip:Notelet();break;
        case Sheet::Map:Atlas();break;
        case Sheet::Options:Settings();break;
        case Sheet::Guide:Guide();break;
        case Sheet::Credits:Credits();break;
        case Sheet::Drive:case Sheet::Switchboard:Switchboard();break;
        case Sheet::Talk:Voice();break;
        case Sheet::Gauge:Gauge();break;
        case Sheet::Lab:Assay();break;
        case Sheet::Book:Book();break;
        case Sheet::Pack:Pack();break;
        case Sheet::Report:Ruling();break;
        case Sheet::Confirm:case Sheet::Reset:Decision();break;
        case Sheet::End:Outcome();break;
        default:break;
    }
    if (G.notice!=basin::Alert::None) Notice();
    Writing();
}
}

void FFieldwork::Draw(AFieldNotes& HUD,int32 Width,int32 Height)
{
#if WITH_EDITOR
    if (!Scout.IsEmpty()) return;
#endif
    if (Exercise) { ProofWidth=Width; ProofHeight=Height; }
    if (Width>0 && Height>0) SurveyPrint::FPressroom Drawings(*this,HUD,Width,Height);
}

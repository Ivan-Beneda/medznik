#include "Print/Folio.h"
#include "Fieldwork.h"

namespace SurveyPrint
{
void FPressroom::Reticle()
{
    using namespace basin;
    const bool Fixed=G.stand>=0;
    const auto Mark=Observation::stamped(R.aim);
    const FString Bearing=FString::Printf(TEXT("%03d.%02d°"),Mark.bearing/100,Mark.bearing%100);
    const FString Altitude=FString::Printf(TEXT("%+.2f°"),Mark.altitude*.01);
    const FString Position=Fixed?FString(L(TEXT("BOD  "),TEXT("STA.  ")))+FString::Chr(TCHAR('A'+G.stand)):
        L(TEXT("Z RUKY"),TEXT("HANDHELD"));
    const auto Goal=G.mapVane;
    const bool Aided=G.help;
    const float Diameter=FMath::Min(900.f,W-422.f);
    const float Side=CX-Diameter*.5f;
    const float Inset=FMath::Min(56.f,Side*.16f);
    const float Span=Side-Inset-13;
    if (!G.inLens())
    {
        Glow(139,H-98,835,469,.91f);
        Glow(W-148,H-99,864,483,.91f);
        Word(Mono,Em(22),49,H-139,Signal,Position,Left,0,2,true);
        Word(Mono,Em(44),49,H-77,Light,Bearing,Left,0,0,true);
        Word(Sans,Em(23),49,H-36,Light,L(TEXT("Azimut  /  sever 000°"),TEXT("Azimuth  /  north 000°")),Left,411,0,true);
        const float Origin=W-FMath::Min(387.f,W*.254f);
        Hint(Origin,H-144,TEXT("+"),L(TEXT("Priblížiť terč"),TEXT("Magnify the vane")),Light,W-Origin-37);
        Hint(Origin,H-96,TEXT("H"),L(TEXT("Pomôcka"),TEXT("Field hint")),Light,W-Origin-37);
        Hint(Origin,H-48,TEXT("T"),L(TEXT("Zložiť statív"),TEXT("Pack the tripod")),Light,W-Origin-37);
        if (O.guide || Aided)
        {
            Image(TEXT("Corner_Ink"),0,0,894,397,Thin(Black,High?.96f:.83f));
            Word(Heavy,Em(31),49,63,Light,Beacon(Goal),Left,420,0,true);
            Hint(49,106,TEXT("Q"),L(TEXT("Ďalší terč"),TEXT("Change vane")),Light,420);
        }
        if (Aided)
        {
            Image(TEXT("Corner_Ink"),W-804,0,804,364,Thin(Black,High?.96f:.84f),0,1,0,-1,1);
            const auto I=std::size_t(Goal);
            Word(Mono,Em(26),W-52,70,Signal,Direction(landmarks[I]),Right,0,0,true);
            Word(Sans,Em(23),W-52,107,Light,L(TEXT("Približný smer"),TEXT("Approximate bearing")),Right,0,0,true);
        }
        // Open sight. The clear centre remains available for the distant vane.
        for (int Sign:{-1,1})
        {
            Stroke(CX+Sign*17,CY,CX+Sign*33,CY,Thin(Black,.91f),5);
            Stroke(CX+Sign*17,CY,CX+Sign*33,CY,Light,1.9f);
            Stroke(CX,CY+Sign*17,CX,CY+Sign*30,Thin(Black,.91f),5);
            Stroke(CX,CY+Sign*17,CX,CY+Sign*30,Light,1.9f);
        }
        return;
    }
    const float Radius=Diameter*667.f/1536;
    if (G.filter) Rect(0,0,W,H,Dye(0xf8ac36,.086f));
    Rect(0,0,Side+1,H,Soot);
    Rect(W-Side-1,0,Side+1,H,Soot);
    Rect(Side,0,Diameter,CY-Diameter*.5f+1,Soot);
    Rect(Side,CY+Diameter*.5f-1,Diameter,CY-Diameter*.5f+1,Soot);
    Image(TEXT("Lens_Ink"),Side,CY-Diameter*.5f,Diameter,Diameter);
    // Reticle intervals are projections of ten arc tenths per degree on
    // the live rectilinear camera. The two planes meet at the optical axis.
    const double Focus=CY/(std::tan(G.camera().fov*Degree*.5)*.5625);
    const auto Wire=[&](float X,float Y,float XX,float YY,float Weight)
    {
        Stroke(X,Y,XX,YY,Thin(Cloud,High?.92f:.63f),Weight+(High?3.5f:2.f));
        Stroke(X,Y,XX,YY,Black,Weight);
    };
    for (int N:{-1,1})
    {
        Wire(CX+N*7,CY,CX+N*(Radius-3),CY,1.6f);
        Wire(CX,CY+N*7,CX,CY+N*(Radius-3),1.6f);
        for (int I=1;I<=80;++I)
        {
            const float Distance=float(Focus*std::tan(.1*I*Degree));
            if (Distance>Radius-43) break;
            const float At=N*Distance;
            const float Length=I%10==0?13.f:I%5==0?8.f:4.f;
            if ((I%5 && Focus*Degree<110.) || Distance<34.f) continue;
            Wire(CX+At,CY-Length,CX+At,CY+Length,1.49f);
            Wire(CX-Length,CY+At,CX+Length,CY+At,1.49f);
        }
    }
    Rect(CX-2,CY-2,4,4,Cloud);
    Rect(CX-1,CY-1,2,2,Black);
    const auto Zoom=FString::Printf(TEXT("×%02d"),int(magnification[std::size_t(G.zoom)]));
    const float X=Inset,Y=CY-270,T=W-Side+12;
    const Tint Brass=High?Signal:Gold;
    Cap(X,Y,Muted,L(TEXT("Zámer"),TEXT("Observation")),Span);
    Word(Mono,Em(29),X,Y+47,Brass,Position,Left,Span);
    Stroke(X,Y+76,X+Span-12,Y+76,Thin(Engraved,.73f));
    Word(Sans,Em(22),X,Y+123,Muted,L(TEXT("Azimut"),TEXT("Azimuth")),Left,Span);
    Word(Mono,Em(39),X,Y+175,Light,Bearing,Left,Span-4);
    Word(Sans,Em(22),X,Y+228,Muted,L(TEXT("Výškový uhol"),TEXT("Elevation")),Left,Span);
    Word(Mono,Em(31),X,Y+273,Light,Altitude,Left,Span-8);
    Stroke(X,Y+308,X+Span-12,Y+308,Thin(Engraved,.73f));
    Word(Mono,Em(36),X,Y+368,Brass,Zoom);
    if (G.filter) Word(Sans,Em(23),X,Y+408,Signal,L(TEXT("Jantár"),TEXT("Amber")));
    Cap(T,Y,Muted,Fixed?L(TEXT("Meračský cieľ"),TEXT("Survey target")):
        L(TEXT("Zver"),TEXT("Wildlife")),Span);
    if (Fixed)
    {
        Lines(Heavy,Em(31),T,Y+28,Span,90,Light,Beacon(Goal));
        const auto I=std::size_t(Goal);
        const auto& Row=R.book.rows[I];
        for (int J=0;J<3;++J)
        {
            const float V=Y+151+45*J;
            const auto& Entry=Row[std::size_t(J)];
            const auto Tone=G.stand==J?Brass:Muted;
            Tick(T+11,V-9,18,Tone,Entry.valid());
            Word(Mono,Em(22),T+34,V,Tone,FString::Chr(TCHAR('A'+J)));
            Word(Mono,Em(21),T+Span-6,V,Tone,Entry.valid()?
                FString::Printf(TEXT("%03d.%02d°"),Entry.bearing/100,Entry.bearing%100):TEXT("—"),Right,Span-61);
        }
        if (Aided)
        {
            const auto BearingTo=directionTo(R.at,G.camera().z,landmarks[I],
                Session.Terrain.z(landmarks[I])+signals[I]);
            Word(Sans,Em(21),T,Y+297,Muted,L(TEXT("Približne"),TEXT("Approximate")),Left,Span);
            const auto AimText=FString::Printf(TEXT("%03d°  /  %+.1f°"),
                FMath::RoundToInt32(BearingTo.bearing)%360,BearingTo.altitude);
            Word(Mono,Em(22),T,Y+338,Signal,AimText,Left,Span);
        }
        Hint(T,Y+414,TEXT("Q"),L(TEXT("Ďalší terč"),TEXT("Next vane")),Light,Span);
    }
    else
    {
        Lines(Heavy,Em(29),T,Y+35,Span,169,Light,Controls(L(TEXT("Zameraj kamzíka a stlač {E}."),
            TEXT("Centre a chamois and press {E}."))));
        for (int J=0;J<2;++J)
        {
            const float V=Y+253+53*J;
            Tick(T+11,V-9,20,Brass,R.has(J?Fact::AnimalNorth:Fact::AnimalWest));
            Word(Sans,Em(23),T+35,V,Muted,J?L(TEXT("Sever"),TEXT("North")):L(TEXT("Západ"),TEXT("West")),Left,Span-38);
        }
    }
    Hint(X,H-161,TEXT("E"),L(TEXT("Zapísať"),TEXT("Record")),Light,Span);
    Hint(X,H-111,TEXT("±"),L(TEXT("Zväčšenie"),TEXT("Zoom")),Light,Span);
    Hint(X,H-61,TEXT("T"),L(TEXT("Zložiť"),TEXT("Pack up")),Light,Span);
    Hint(T,H-161,TEXT("Shift"),L(TEXT("Jemne"),TEXT("Fine")),Light,Span);
    if (R.has(Fact::Amber)) Hint(T,H-111,TEXT("F"),L(TEXT("Filter"),TEXT("Filter")),Light,Span);
    else Hint(T,H-111,TEXT("M"),L(TEXT("Mapa"),TEXT("Map")),Light,Span);
    Hint(T,H-61,TEXT("H"),L(TEXT("Pomôcka"),TEXT("Hint")),Light,Span);
}
}

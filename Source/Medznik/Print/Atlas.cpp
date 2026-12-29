#include "Print/Folio.h"
#include "Fieldwork.h"
#include "World/Chart.h"

namespace SurveyPrint
{
void FPressroom::Atlas()
{
    using namespace basin;
    const float Width=FMath::Min(964.f,W-378.f);
    const float Height=Width*5.f/7.f;
    const float X=CX-Width*.5f-146,Y=CY-Height*.5f;
    const float RightX=X+Width+23,Column=250;
    const float Top=Y-78,Bottom=Y+Height+77;
    const Chart Map{G.mapCenter,{X+Width*.5,Y+Height*.5},G.mapZoom,Width*G.mapZoom/476.};
    Session.PaperScale=float(Map.unit)*Scale;
    Session.SheetMiddle=FVector2D(Map.centre.x*Scale,Map.centre.y*Scale);
    Session.SheetLimit=FVector2D(Width*Scale*.5,Height*Scale*.5);
    Rect(0,0,W,H,Thin(Black,.71f));
    Leaf(X-21,Top,Width+324,Bottom-Top);
    const auto UV=Map.texture({X,Y}),EndUV=Map.texture({X+Width,Y+Height});
    Image(TEXT("BasinMap_Ink"),X,Y,Width,Height,Tint::White,0,
        float(UV.x),float(UV.y),float(EndUV.x-UV.x),float(EndUV.y-UV.y));
    if (High) Rect(X,Y,Width,Height,Thin(Cloud,.19f));
    const Tint MapRed=High?Dye(0x890000):Dye(0xac2919);
    const Tint MapBlue=High?Dye(0x041a44):Dye(0x143965);
    const Tint Graphite=High?Tint::Black:Dye(0x24352b);
    const float Pen=High?3.5f:2.7f;
    auto Segment=[&](Point A,Point B,Tint Colour,float Weight)
    {
        if (Map.clip(A,B)) Stroke(float(A.x),float(A.y),float(B.x),float(B.y),Colour,Weight);
    };
    auto Dash=[&](Point A,Point B,Tint Colour,float Weight)
    {
        if (!Map.clip(A,B)) return;
        const double D=(B-A).length();
        const auto Step=(B-A).unit();
        for (double I=0;I<D;I+=13.)
            Segment(A+Step*I,A+Step*FMath::Min(I+8.,D),Colour,Weight);
    };
    auto Mark=[&](Point P,float Size,Tint Colour)
    {
        if (!Map.inside(P,Size+2)) return;
        Loop(float(P.x),float(P.y),Size,Colour,Pen);
        Rect(float(P.x)-2,float(P.y)-2,4,4,Colour);
    };
    const auto Visitor=Map.plot(R.at);
    const auto Spot=Map.plot(G.pin);
    const bool Assisted=G.help;
    const bool ShowVisitor=Map.inside(Visitor,4) && (O.guide || Assisted);
    const bool OnPin=ShowVisitor && G.pinned && (Visitor-Spot).sq()<22*22;
    struct FArea
    {
        float L,T,R,B;
        bool Intersects(const FArea& Other) const
        {
            return L<Other.R && R>Other.L && T<Other.B && B>Other.T;
        }
    };
    TArray<FArea,TInlineAllocator<48>> Reserved;
    auto Reserve=[&](Point P,float Radius)
    {
        if (Map.inside(P,2))
            Reserved.Add(FArea{float(P.x)-Radius,float(P.y)-Radius,float(P.x)+Radius,float(P.y)+Radius});
    };
    Reserved.Add(FArea{X+Width-57,Y,X+Width-6,Y+98});
    Reserved.Add(FArea{X+Width-264,Y+Height-47,X+Width,Y+Height});
    if (ShowVisitor) Reserve(Visitor,20);
    if (G.pinned) Reserve(Spot,OnPin?26:17);
    if (G.mapZoom>1.) Reserve(Map.centre,16);
    for (const auto& Stand:stations) Reserve(Map.plot(Stand),16);
    for (auto Address:{site::Lodge,site::Shed,site::Drive,site::Intake,site::Spring,site::Trestle,
                       site::Outpost,site::Hide,site::Ledge,site::Pier}) Reserve(Map.plot(Address),5);
    // Lay ink beside its symbol. Reflow place names when the observer's
    // triangle or a fresh pencil mark occupies the normal baseline.
    auto Tag=[&](Point P,const FString& Line,float DX,float DY,Tint PenColour,float Size=19)
    {
        if (!Map.inside(P,3)) return;
        const float FaceSize=Em(Size),Half=WidthOf(Heavy,FaceSize,Line)*.5f;
        const float Side=Half+23,TopSide=-24,Below=FaceSize+22;
        const Point Choices[]={{DX,DY},{0,TopSide},{0,Below},{Side,FaceSize*.34f},{-Side,FaceSize*.34f},
            {Side*.74,TopSide},{-Side*.74,TopSide},{Side*.74,Below},{-Side*.74,Below},
            {0,TopSide-15},{0,Below+15},{Side,TopSide-9},{-Side,TopSide-9},{Side,Below+9},{-Side,Below+9}};
        float PositionX=0,PositionY=0;
        bool Fits=false;
        for (auto Offset:Choices)
        {
            PositionX=float(P.x+Offset.x);
            PositionY=float(P.y+Offset.y);
            const FArea Area{PositionX-Half-3,PositionY-FaceSize-1,PositionX+Half+3,PositionY+FaceSize*.27f+2};
            if (Area.L<X+1 || Area.R>X+Width-1 || Area.T<Y+1 || Area.B>Y+Height-2) continue;
            bool Free=true;
            for (const auto& Other:Reserved) if (Other.Intersects(Area)) { Free=false; break; }
            if (!Free) continue;
            Reserved.Add(Area);
            Fits=true;
            break;
        }
        if (!Fits) return;
        Word(Heavy,Em(Size),PositionX-1,PositionY-1,Note,Line,Centre);
        Word(Heavy,Em(Size),PositionX+1,PositionY+1,Note,Line,Centre);
        Word(Heavy,Em(Size),PositionX,PositionY,PenColour,Line,Centre);
    };
    auto Name=[&](Point P,const TCHAR* Caption,float DX,float DY)
    {
        const auto PaperPoint=Map.plot(P);
        if (Map.inside(PaperPoint,6))
            Rect(float(PaperPoint.x)-3,float(PaperPoint.y)-3,6,6,Graphite);
        Tag(PaperPoint,Caption,DX,DY,Graphite);
    };
    const auto Vane=G.mapVane;
    const auto& Measurements=R.book.rows[std::size_t(Vane)];
    const auto Fix=R.book.fix(Vane);
    const auto Primary=R.crossing();
    const bool Verify=R.located() && (G.mapLayer==1 || (G.mapLayer==0 && Vane==R.target()));
    const auto Datum=Map.plot(Primary.point);
    const auto Search=Map.plot(R.search());
    if (G.mapLayer==0)
    {
        for (int I=0;I<StandCount;++I)
        {
            const auto Reading=Measurements[std::size_t(I)];
            if (!Reading.valid()) continue;
            const auto P=stations[std::size_t(I)];
            const auto D=direction(Reading.line().bearing);
            const auto From=Map.plot(P);
            const auto To=Map.plot(P+D*(Fix.valid?(P-Fix.point).length()+16.:760.));
            Segment(From,To,Thin(Cloud,.81f),Pen+1.6f);
            Segment(From,To,MapRed,Pen);
        }
        if (Fix.valid) { Mark(Map.plot(Fix.point),10,MapRed); Reserve(Map.plot(Fix.point),13); }
    }
    else if (G.mapLayer==2)
    {
        // The red plan is an allegation. Its published position is never
        // used to solve the field sighting or to locate the original stone.
        const auto Post=Map.plot(site::Forgery);
        Segment(Map.plot(site::Trestle),Post,MapRed,Pen+1);
        Segment(Post,Map.plot(site::Outpost),MapRed,Pen+1);
        Mark(Post,12,MapRed);
        Reserve(Post,14);
        Tag(Post,TEXT("24"),29,6,MapRed,26);
    }
    if (Verify && (O.guide>0 || Assisted || R.has(Fact::Original) || G.mapLayer==1))
    {
        const auto Corner=Point{Search.x,Datum.y};
        Dash(Datum,Corner,MapBlue,Pen);
        Dash(Corner,Search,MapBlue,Pen);
        if (G.mapLayer==1)
        {
            Segment(Map.plot(site::Trestle+Point{-27,-2}),Search,MapBlue,Pen+1);
            Mark(Datum,9,MapBlue);
        }
        const float Error=float(Map.unit*Primary.radius);
        const float Pencil=FMath::Max(15.f,FMath::Max(Error,Assisted?11.f:21.f));
        if (Map.inside(Search,Pencil+1))
        {
            Loop(float(Search.x),float(Search.y),Pencil,MapBlue,2.4f,29);
            Loop(float(Search.x)+2,float(Search.y)-1,Pencil+1.5f,Thin(MapBlue,.65f),1.2f,31);
        }
        Reserve(Search,Pencil+1);
        Tag(Search,R.has(Fact::Original)?TEXT("24"):TEXT("24 ?"),-8,43,MapBlue,25);
    }
    if (R.has(Fact::Original)) Mark(Map.plot(site::Marker),7,MapBlue);
    if (R.has(Fact::Replica) && G.mapLayer!=2)
    {
        Mark(Map.plot(site::Forgery),8,MapRed);
        Reserve(Map.plot(site::Forgery),10);
        Tag(Map.plot(site::Forgery),TEXT("24"),24,7,MapRed,21);
    }
    Name(site::Lodge,L(TEXT("Chata"),TEXT("Lodge")),11,-17);
    Name(site::Shed,L(TEXT("Dielňa"),TEXT("Workshop")),-42,14);
    Name(site::Drive,L(TEXT("Pohon"),TEXT("Drive")),0,29);
    Name(site::Intake,L(TEXT("Prítok"),TEXT("Intake")),5,-17);
    Name(site::Spring,L(TEXT("Prameň"),TEXT("Spring")),-8,32);
    Name(site::Trestle,L(TEXT("Podpera"),TEXT("Trestle")),8,-14);
    Name(site::Outpost,L(TEXT("Archív"),TEXT("Archive")),0,-16);
    Name(site::Hide,L(TEXT("Posed"),TEXT("Hide")),-14,-13);
    if (R.has(Fact::Lens) || Assisted) Name(site::Ledge,L(TEXT("Skrinka"),TEXT("Locker")),0,-12);
    if (R.has(Fact::Slip) || Assisted) Name(site::Pier,L(TEXT("Mólo"),TEXT("Pier")),37,23);
    if (Assisted)
    {
        const auto P=Map.plot(landmarks[std::size_t(Vane)]);
        Mark(P,7,MapRed);
        Tag(P,Beacon(Vane),Vane==basin::Beacon::Signal?-76.f:0.f,-21,MapRed);
    }
    for (int I=0;I<StandCount;++I)
    {
        const auto P=Map.plot(stations[std::size_t(I)]);
        if (!Map.inside(P,17)) continue;
        const float PX=float(P.x),PY=float(P.y);
        const Tint C=Measurements[std::size_t(I)].valid()?MapRed:Graphite;
        const bool AtStand=ShowVisitor && (Visitor-P).sq()<21*21;
        if (!AtStand) for (const int Pass:{0,1})
        {
            const auto Colour=Pass?C:Note;
            const float StrokeSize=Pass?Pen:Pen+3.f;
            Stroke(PX-13,PY+10,PX,PY-14,Colour,StrokeSize);
            Stroke(PX,PY-14,PX+13,PY+10,Colour,StrokeSize);
            Stroke(PX-13,PY+10,PX+13,PY+10,Colour,StrokeSize);
        }
        if (!AtStand) Rect(PX-2,PY-2,4,4,C);
        Tag(P,FString::Chr(TCHAR('A'+I)),I==0?-26.f:26.f,8,C,29);
    }
    if (G.pinned)
    {
        if (OnPin) Mark(Spot,24,MapRed);
        else
        {
            for (double S:{-1.,1.})
                Segment(Spot+Point{-8,-8*S},Spot+Point{8,8*S},MapRed,3.8f);
            Mark(Spot,14,MapRed);
        }
    }
    if (ShowVisitor)
    {
        const auto Front=direction(R.aim.bearing),Across=Front.right();
        const auto Head=Visitor+Front*17;
        const auto A=Visitor-Front*10+Across*9;
        const auto B=Visitor-Front*10-Across*9;
        for (const int Pass:{0,1})
        {
            const auto Colour=Pass?MapBlue:Cloud;
            const float StrokeSize=Pass?4.f:8.f;
            Segment(A,Head,Colour,StrokeSize);
            Segment(B,Head,Colour,StrokeSize);
            Segment(A,B,Colour,StrokeSize);
        }
        Rect(float(Visitor.x)-3,float(Visitor.y)-3,6,6,Cloud);
    }
    if (G.mapZoom>1)
    {
        const float A=float(Map.centre.x),B=float(Map.centre.y);
        const float Gap=ShowVisitor && (Visitor-Map.centre).sq()<21*21?21.f:4.f;
        for (int S:{-1,1})
        {
            Stroke(A+S*Gap,B,A+S*(Gap+9),B,MapRed,1.9f);
            Stroke(A,B+S*Gap,A,B+S*(Gap+9),MapRed,1.9f);
        }
    }

    // Border, north mark and a scale in metres survive all zoom levels.
    for (const int I:{0,1})
    {
        Stroke(X,Y+I*Height,X+Width,Y+I*Height,Graphite,1.8f);
        Stroke(X+I*Width,Y,X+I*Width,Y+Height,Graphite,1.8f);
    }
    const float NorthX=X+Width-38;
    Word(Heavy,Em(20),NorthX,Y+33,Ink,L(TEXT("S"),TEXT("N")),Centre);
    Stroke(NorthX,Y+42,NorthX,Y+95,Graphite,2.1f);
    Stroke(NorthX,Y+42,NorthX-9,Y+68,Graphite,3);
    Stroke(NorthX,Y+42,NorthX+9,Y+68,Graphite,1.8f);
    const int Metres=G.mapZoom<1.6 ? 50 : G.mapZoom<2.8 ? 25 : 10;
    const float Length=float(Map.unit*Metres);
    const float Baseline=Y+Height-20;
    Rect(X+Width-Length-111,Baseline-24,106+Length,35,Thin(Note,.89f));
    Stroke(X+Width-23-Length,Baseline,X+Width-23,Baseline,Graphite,4);
    for(const float Frac:{0.f,.5f,1.f})
    {
        const float Position=X+Width-23-Length*Frac;
        Stroke(Position,Baseline-9,Position,Baseline+4,Graphite,2.3f);
    }
    Word(Mono,Em(18),X+Width-36-Length,Baseline,Graphite,
        FString::FromInt(Metres)+TEXT(" m"),Right);
    Word(Strong,Em(33),X,Top+53,Ink,L(TEXT("Sklená dolina"),TEXT("Sklená valley")),Left,333);
    const auto Layer=G.mapLayer==1?L(TEXT("Náčrt 1954"),TEXT("Sketch 1954")):
        G.mapLayer==2?L(TEXT("Plán 1978"),TEXT("Permit 1978")):L(TEXT("Zámery"),TEXT("Sight lines"));
    const float LayerX=X+Width-351;
    Hint(LayerX,Top+50,TEXT("F"),Layer,Blue,180,true);
    Hint(LayerX+193,Top+50,TEXT("H"),L(TEXT("Pomôcka"),TEXT("Field hint")),Blue,154,true);
    Hit(LayerX-7,Top+10,185,55,Action::Focus);
    Hit(LayerX+188,Top+10,157,55,Action::Hint);
    Hint(RightX,Top+50,TEXT("Q"),L(TEXT("Ďalší cieľ"),TEXT("Change vane")),Blue,Column,true);
    Hit(RightX,Top+10,Column,55,Action::Next);

    const float Row=Height/24.f;
    Lines(Heavy,Em(29),RightX,Y,Column,Row*2.7f,Ink,Beacon(Vane),1.07f);
    for (int I=0;I<StandCount;++I)
    {
        const float LineY=Y+Row*(3.92f+1.48f*I);
        const auto Entry=Measurements[std::size_t(I)];
        Word(Mono,Em(22),RightX,LineY,Blue,FString::Chr(TCHAR('A'+I)));
        Word(Mono,Em(22),RightX+Column-6,LineY,Entry.valid()?Red:Ink,Entry.valid()?
            FString::Printf(TEXT("%03d.%02d°"),Entry.bearing/100,Entry.bearing%100):TEXT("—"),Right);
    }
    Stroke(RightX,Y+Row*7.7f,RightX+Column,Y+Row*7.7f,Thin(Ink,.49f));
    const auto Message=[&]()->FString
    {
        if (G.mapLayer==2)
            return L(TEXT("V červenom pláne stojí nová 24 pri východnom chodníku."),
                     TEXT("The permit puts the new 24 on the eastern trail."));
        if (G.mapLayer==1)
            return R.winter?
                L(TEXT("Od bieleho terča 76 m na východ, 61 m na juh."),
                  TEXT("From the white vane walk 76 m east and 61 m south.")):
                L(TEXT("Od oranžového terča 14 m na východ, 14 m na juh."),
                  TEXT("From the orange vane walk 14 m east and 14 m south."));
        if (Vane!=R.target())
            return Fix.valid ? L(TEXT("Vedľajší cieľ je zameraný."),TEXT("Secondary fix established.")):
               L(TEXT("Na vedľajší cieľ stačia dve stanovištia."),TEXT("Two stations fix this secondary vane."));
        return Task();
    };
    Lines(Sans,Em(24),RightX,Y+Row*8.46f,Column,Row*6.4f,Ink,Message(),1.14f);
    if (G.pinned)
    {
        Cap(RightX,Y+Row*16.1f,Red,L(TEXT("Moja značka"),TEXT("My pin")),Column);
        Word(Mono,Em(21),RightX,Y+Row*17.6f,Blue,
            (G.pin-R.at).length()<2.3?FString(L(TEXT("Na mieste"),TEXT("Arrived"))):Direction(G.pin),Left,Column);
    }
    else if (Assisted)
    {
        Cap(RightX,Y+Row*16.1f,Red,L(TEXT("Poloha  V / J"),TEXT("Position  E / S")),Column);
        Word(Mono,Em(21),RightX,Y+Row*17.6f,Blue,
            FString::Printf(TEXT("%+.0f / %+.0f m"),R.at.x,R.at.y),Left,Column);
    }
    else
    {
        Word(Sans,Em(22),RightX,Y+Row*16.1f,Blue,L(TEXT("Vrstevnice po 5 m"),TEXT("5 m contours")),Left,Column);
        Word(Sans,Em(22),RightX,Y+Row*17.6f,Blue,L(TEXT("Štvorce po 20 m"),TEXT("20 m grid")),Left,Column);
    }
    Stroke(RightX,Y+Row*18.6f,RightX+Column,Y+Row*18.6f,Thin(Ink,.49f));
    Hint(RightX,Y+Row*20.55f,TEXT("N"),G.pinned?L(TEXT("Zrušiť značku"),TEXT("Clear pin")):
        L(TEXT("Označiť stred"),TEXT("Pin centre")),Blue,Column,true);
    Hit(RightX,Y+Row*19.f,Column,Row*2.1f,Action::Mark);
    Hint(RightX,Y+Row*22.9f,TEXT("R"),L(TEXT("Celá dolina"),TEXT("Whole valley")),Blue,Column,true);
    Hit(RightX,Y+Row*21.35f,Column,Row*2.2f,Action::Home);
    const float Keys=Bottom-31;
    Hint(X,Keys,TEXT("ESC"),L(TEXT("Zavrieť"),TEXT("Close")),Ink,164,true);
    Hit(X,Keys-33,164,50,Action::Back);
    Hint(X+184,Keys,TEXT("WASD"),L(TEXT("Posun"),TEXT("Pan")),Ink,180,true);
    Word(Mono,Em(26),X+390,Keys,Red,Pad?TEXT("X"):TEXT("−"));
    Hit(X+365,Keys-34,64,49,Action::ZoomOut);
    Word(Mono,Em(20),X+468,Keys,Ink,FString::Printf(TEXT("%.2f×"),G.mapZoom),Centre,75);
    Word(Mono,Em(26),X+534,Keys,Red,Pad?TEXT("RB"):TEXT("+"));
    Hit(X+517,Keys-34,60,49,Action::ZoomIn);
    Hint(X+Width-180,Keys,TEXT("J"),L(TEXT("Zápisník"),TEXT("Notes")),Ink,172,true);
    Hit(X+Width-190,Keys-34,188,51,Action::Book);
    Word(Hand,Em(29),RightX+Column,Keys,Blue,L(TEXT("Podklad na meranie"),TEXT("Working sheet")),Right,Column);
}
}

#include "Print/Folio.h"
#include "Fieldwork.h"
#include "AlpineMode.h"
#include "Engine/World.h"

namespace SurveyPrint
{
void FPressroom::Title()
{
    const bool Paused=G.page==Sheet::Pause;
    const float X=FMath::Clamp(W*.058f,57.f,143.f);
    const float Width=FMath::Min(547.f,.402f*W);
    const float Y=CY-450;
    const Tint Shade=High?Black:Deep;
    Image(TEXT("Shade_Ink"),0,0,(X+Width)*1.79f,H,Thin(Shade,.99f));
    Image(TEXT("Shade_Ink"),0,0,(X+Width)*1.37f,H,Thin(Black,High?1.f:.59f));
    Image(TEXT("Badge_Ink"),X-5,Y+45,71,71,Signal,11);
    Cap(X+80,Y+76,Light,L(TEXT("Meračský oddiel 4"),TEXT("Survey party 4")),Width-184);
    Word(Mono,18,X+80,Y+101,Muted,TEXT("SKLENÁ DOLINA"),Left,Width-180,1.3f);
    Word(Mono,21,X+Width,Y+78,Signal,TEXT("1978"),Right,0,2.4f);
    if (!Paused)
    {
        Image(TEXT("Medznik_Ink"),X-6,Y+129,Width+12,(Width+12)*.28125f,Light);
        Word(Sans,Em(26),X,Y+321,Muted,L(TEXT("Posledné meranie pred snehom"),
            TEXT("The last survey before snowfall")),Left,Width);
    }
    else
    {
        Word(Heavy,65,X,Y+203,Light,L(TEXT("Prestávka"),TEXT("Intermission")),Left,Width);
        Lines(Sans,Em(28),X,Y+238,Width,103,Muted,Task());
    }
    Stroke(X,Y+347,X+Width,Y+347,Thin(Light,.42f));
    const auto Item=[&](int I)
    {
        if (Paused)
        {
            switch (I)
            {
                case 0:return L(TEXT("Späť do terénu"),TEXT("Return to the valley"));
                case 1:return L(TEXT("Mapa doliny"),TEXT("Survey map"));
                case 2:return L(TEXT("Zápisník"),TEXT("Field notes"));
                case 3:return L(TEXT("Výstroj"),TEXT("Equipment"));
                case 4:return L(TEXT("Nastavenia"),TEXT("Settings"));
                case 5:return L(TEXT("Ako merať"),TEXT("Survey handbook"));
                default:return L(TEXT("Uložiť a zavrieť denník"),TEXT("Save and return to title"));
            }
        }
        switch (I)
        {
            case 0:return R.current()?L(TEXT("Pokračovať"),TEXT("Continue")):L(TEXT("Návrat do doliny"),TEXT("Revisit the valley"));
            case 1:return L(TEXT("Nová výprava"),TEXT("New expedition"));
            case 2:return L(TEXT("Zimný premer"),TEXT("Winter survey"));
            case 3:return L(TEXT("Nastavenia"),TEXT("Settings"));
            case 4:return L(TEXT("Ako merať"),TEXT("Survey handbook"));
            case 5:return L(TEXT("Tiráž"),TEXT("Credits"));
            default:return L(TEXT("Ukončiť hru"),TEXT("Quit"));
        }
    };
    const float Base=Y+395;
    const float Row=57;
    const float Wanted=Base+G.pick*Row-11;
    auto& Marker=Session.SelectorY;
    if (Marker<0 || O.reduced || Session.FreezeParts()) Marker=Wanted;
    else Marker=FMath::FInterpTo(Marker,Wanted,HUD.GetWorld()->GetDeltaSeconds(),23.f);
    Rect(X-1,Marker-16,5,32,Signal);
    Stroke(X+10,Marker-9,X+19,Marker,Signal,3);
    Stroke(X+10,Marker+9,X+19,Marker,Signal,3);
    for (int I=0;I<7;++I)
    {
        const float Baseline=Base+I*Row;
        const bool Chosen=I==G.pick;
        const bool Locked=!Paused && ((I==0 && !R.active)||(I==2 && !G.winterUnlocked()));
        const Tint Colour=Chosen?Signal:Locked?Thin(Light,High?.92f:.63f):Light;
        Word(Chosen?Heavy:Sans,Em(35),X+39,Baseline,Colour,Item(I),Left,Width-62,0,true);
        if (Locked)
            Word(Mono,Em(17),X+Width,Baseline-3,Colour,I==0?L(TEXT("PRÁZDNE"),TEXT("EMPTY")):
                L(TEXT("PO VÝPRAVE"),TEXT("FINISH ONCE")),Right,Width*.35f);
        Hit(X-5,Baseline-39,Width+14,Row,Action::Use,I);
    }
    Stroke(X,Y+777,X+Width,Y+777,Thin(Light,.45f));
    Hint(X,Y+824,TEXT("ENTER"),L(TEXT("Potvrdiť"),TEXT("Select")),Light,Width*.58f);
    Word(Mono,Em(21),X+Width,Y+824,Signal,Pad?L(TEXT("View   ENGLISH"),TEXT("View   SLOVENČINA")):
        L(TEXT("F2   ENGLISH"),TEXT("F2   SLOVENČINA")),Right);
    Hit(X,Y+788,Width*.48f,48);
    Hit(X+Width*.52f,Y+788,Width*.48f,48,Action::Language);
}
void FPressroom::Introduction()
{
    const float X=CX-522,Y=CY-363;
    Rect(0,0,W,H,Thin(Black,.67f));
    Image(TEXT("Fiber_Ink"),X+247,Y+56,764,664,Dye(0xc09261),-4.1f);
    Leaf(X,Y,1044,726);
    Rect(X+25,Y+30,8,664,Red);
    Image(TEXT("Badge_Ink"),X+827,Y+38,154,154,Thin(Blue,.76f),-16);
    Cap(X+73,Y+83,Blue,L(TEXT("Meračský oddiel 4   /   služobný príkaz"),
                              TEXT("Survey party 4   /   field order")),745);
    Word(Mono,23,X+75,Y+126,Red,R.winter?TEXT("17. XI. 1978   /   24-B"):TEXT("24. X. 1978   /   24-A"));
    Word(Strong,59,X+72,Y+218,Ink,R.winter?L(TEXT("Zimný premer"),TEXT("Winter survey")):
        L(TEXT("Dve mapy"),TEXT("Two maps")));
    const auto Commission=R.winter?
        L(TEXT("Sneh zavial prístup k oranžovému signálu. Našli sme náhradnú mieru zo severnej mohyly. Zameraj jej biely terč zo všetkých troch stanovíšť. Sporný medzník leží od mohyly 76 m na východ a 61 m na juh."),
          TEXT("Snow covered the approach to the orange signal. We recovered a second tie from the northern cairn. Sight its white vane from all three stations. The disputed stone lies 76 m east and 61 m south of the cairn.")):
        L(TEXT("Pred snehom mám vytýčiť posledný úsek lanovky. Na červenom pláne už stojí nový stĺpik 24. Podľa starého meračského náčrtu by tam nemal byť. Kým niekto podpíše odovzdanie stavby, musím nájsť pôvodný kameň."),
          TEXT("I have until the first snow to survey the last span of the cableway. A new post stands at 24 on the red plan. The old survey puts it somewhere else. Before anyone signs off on the works, I need to find the original stone."));
    Lines(Body,Em(32),X+76,Y+253,880,213,Ink,Commission,1.21f);
    Stroke(X+74,Y+485,X+960,Y+485,Thin(Blue,.4f),1.5f);
    Lines(Heavy,Em(30),X+75,Y+516,889,101,Blue,
        L(TEXT("Najprv do chaty s červenou strechou. Zelený kufor leží na stole pri okne."),
          TEXT("First stop, the lodge with the red roof. The green case is on the desk by the window.")));
    Hint(X+76,Y+662,TEXT("E"),L(TEXT("Vyraziť"),TEXT("Set out")),Ink,320,true);
    Word(Hand,36,X+952,Y+668,Blue,L(TEXT("Šeré pleso"),TEXT("Šeré pleso")),Right);
    Hit(X+45,Y+604,930,98);
}
}

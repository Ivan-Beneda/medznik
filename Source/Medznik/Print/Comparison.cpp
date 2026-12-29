#include "Print/Folio.h"

namespace SurveyPrint
{
void FPressroom::Assay()
{
    using Cylinder=basin::Suspension;
    using M=Cylinder::Mode;
    const auto& Bench=G.lab;
    const int I=Bench.tap;
    const auto& Current=Bench.glass(I);
    const bool Finished=Bench.ready();
    const float D=FMath::Min(497.f,CX-147.f),X=FMath::Max(45.f,CX-737.f),Y=CY-383;
    const float Shade=(X+D)*1.41f;
    Image(TEXT("Shade_Ink"),0,0,Shade,H,Thin(Deep,.99f));
    Image(TEXT("Shade_Ink"),0,0,Shade*.91f,H,Thin(Black,.91f));
    const auto Location=[&](int Tube)
    {
        const auto K=Bench.source(Tube);
        return K==0?L(TEXT("Pod vrtom"),TEXT("Below bore")):K==1?
            L(TEXT("Prameň"),TEXT("Spring")):L(TEXT("Mohyla"),TEXT("Cairn"));
    };
    Cap(X,Y+17,Signal,L(TEXT("Hydrológia   /   03"),TEXT("Hydrology   /   03")),D);
    Word(Strong,Em(43),X,Y+87,Light,Finished?
        L(TEXT("Pôvod zákalu"),TEXT("Source of silt")):L(TEXT("Tri odbery"),TEXT("Three samples")),Left,D);
    const auto Order=Finished?
        L(TEXT("Ktorá krajná vzorka má na dne podobnú vrstvu ako prameň v strede?"),
          TEXT("Which outer tube has a layer like the spring in the middle?")):
        Bench.assist?
        L(TEXT("Naplň všetky tri valce. Ventil sa sám uzavrie pri 750 ml. Odbery nechaj odstáť."),
          TEXT("Fill all three tubes. The tap closes at 750 ml. Leave the samples to settle.")):
        L(TEXT("{E} pustí vodu. Ďalším stlačením ju zastav pri červenej ryske 750 ml. Naplň všetky tri valce."),
          TEXT("Press {E} for water and again at the red 750 ml mark. Fill all three tubes."));
    Lines(Sans,Em(27),X,Y+127,D,128,Light,Controls(Order),1.14f,Left,true);
    Stroke(X,Y+271,X+D,Y+271,Thin(Muted,.57f),1.2f);
    const TCHAR* Numerals[]={TEXT("I"),TEXT("II"),TEXT("III")};
    for (int K=0;K<3;++K)
    {
        const float Top=Y+316+K*55;
        const auto& Vessel=Bench.glass(K);
        const auto Selected=K==I;
        const auto Colour=Selected?Signal:Light;
        if (Selected) Rect(X,Top-25,5,32,Signal);
        Word(Mono,Em(22),X+20,Top,Colour,Numerals[K],Left,53);
        Word(Selected?Heavy:Sans,Em(25),X+86,Top,Colour,Location(K),Left,D-258);
        const FString State=Finished?(Bench.depth(K)<.03?
            L(TEXT("málo kalu"),TEXT("trace")):L(TEXT("veľa kalu"),TEXT("heavy"))):
            Vessel.mode==M::Resting?L(TEXT("usádza sa"),TEXT("settling")):
            Vessel.mode==M::Draining?L(TEXT("odteká"),TEXT("draining")):
            FString::Printf(TEXT("%d ml"),FMath::RoundToInt32(Vessel.volume*1000));
        Word(Mono,Em(21),X+D-37,Top,Colour,State,Right,124);
        if (Vessel.mode==M::Ready) Tick(X+D-9,Top-10,19,Colour,true);
        else if (Vessel.mode==M::Flow || Vessel.mode==M::Resting)
        {
            const float Fraction=Vessel.mode==M::Flow?float(Vessel.volume):float(Vessel.settled);
            Rect(X+D-149,Top+10,134,2,Thin(Light,.49f));
            Rect(X+D-149,Top+10,Fraction*134,4,Signal);
        }
        if (!Selected && !Bench.open() && (!Finished || K!=1))
            Hit(X,Top-36,D,50,K==(I+1)%3?Action::Right:Action::Left);
    }
    Stroke(X,Y+460,X+D,Y+460,Thin(Muted,.57f),1.2f);
    auto StateText=[&]()
    {
        if (Finished)
        {
            if (Bench.incorrect)
                return L(TEXT("Vrstva je príliš tenká. Porovnaj druhý valec s prameňom."),
                    TEXT("That layer is too thin. Compare the other tube to the spring."));
            if (Bench.assist)
                return L(TEXT("Pod vrtom je takmer rovnaká vrstva ako v prameni."),
                    TEXT("The tube below the bore shows nearly the same deposit as the spring."));
            return L(TEXT("Vyber miesto a potvrď porovnanie."),TEXT("Select a source and confirm."));
        }
        if (Current.mode==M::Flow)
        {
            if (Current.volume>Cylinder::Mark+Cylinder::Band)
                return L(TEXT("Preliate. Zavri ventil. Voda odtečie."),TEXT("Overfilled. Close the tap to drain."));
            if (Current.volume>=Cylinder::Mark-Cylinder::Band)
                return L(TEXT("Teraz zavri ventil."),TEXT("Close the tap now."));
            return L(TEXT("Pri červenej ryske sa prietok spomalí."),TEXT("Flow slows near the red mark."));
        }
        if (Current.mode==M::Draining)
            return L(TEXT("Preliate. Keď voda odtečie, napusť valec znova."),
                TEXT("Overfilled. Wait for the water to drain and refill."));
        if (Current.mode==M::Resting || Current.mode==M::Ready)
            return L(TEXT("Ďalší valec môžeš napustiť aj počas usádzania."),
                TEXT("You can fill another tube while the sample settles."));
        if (Current.volume>0)
            return L(TEXT("Málo vody. Opäť otvor ventil."),TEXT("Not enough water. Open the tap again."));
        if (Bench.assist)
            return L(TEXT("Zvoľ valec. Ventil sa uzavrie automaticky."),TEXT("Select a tube. The tap closes automatically."));
        return L(TEXT("Začni vybraným valcom. {H} zapne automatické uzatváranie."),
            TEXT("Start with the selected tube. {H} toggles automatic shutoff."));
    };
    Lines(Heavy,Em(24),X,Y+492,D,95,Signal,Controls(StateText()),1.15f,Left,true);
    const auto Button=Finished?L(TEXT("Zapísať"),TEXT("Record")):Bench.open()?
        L(TEXT("Zavrieť"),TEXT("Close tap")):Current.mode==M::Ready?
        L(TEXT("Odobraté"),TEXT("Collected")):Current.mode==M::Resting || Current.mode==M::Draining?
        L(TEXT("Čakať"),TEXT("Wait")):L(TEXT("Napustiť"),TEXT("Fill tube"));
    Hint(X,Y+641,TEXT("A D"),L(TEXT("Valec"),TEXT("Tube")),Bench.open()?Muted:Light,D*.45f);
    Hint(X+D*.48f,Y+641,TEXT("E"),Button,Light,D*.52f);
    Hint(X,Y+714,TEXT("H"),Bench.assist?L(TEXT("Ručne"),TEXT("Manual")):L(TEXT("Pomoc"),TEXT("Assist")),Light,D*.45f);
    Hint(X+D*.48f,Y+714,TEXT("ESC"),L(TEXT("Odísť"),TEXT("Leave")),Light,D*.52f);
    Hit(X,Y+599,D*.44f,61,Action::Right);
    Hit(X+D*.47f,Y+599,D*.53f,61);
    Hit(X,Y+665,D*.44f,64,Action::Hint);
    Hit(X+D*.47f,Y+665,D*.53f,64,Action::Back);
}
}

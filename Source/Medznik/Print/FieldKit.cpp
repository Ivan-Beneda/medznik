#include "Print/Folio.h"

namespace SurveyPrint
{
void FPressroom::Pack()
{
    using F=basin::Fact;
    using P=basin::Paper;
    Binder();
    const float X=CX-512,B=CX+61,Y=CY-342,D=451;
    Cap(X,Y,Red,L(TEXT("Výstroj   /   sklad č. 3"),TEXT("Field kit   /   stores no. 3")),D);
    Cap(B,Y,Red,L(TEXT("Výdajný lístok"),TEXT("Issue ticket")),D-134);
    Word(Mono,Em(20),B+D,Y,Blue,FString::Printf(TEXT("24 · %02d"),G.pick+1),Right,132);
    Accent(X,Y+17,D,Ink);
    Accent(B,Y+17,D,Ink);
    struct FItem
    {
        const TCHAR* Name;
        F Fact;
        P Picture;
        const TCHAR* Place;
    };
    const auto Lodge=L(TEXT("Chata  /  pri západnom okne"),TEXT("Lodge  /  by the west window"));
    const auto Hide=L(TEXT("Pozorovateľňa  /  západná lúka"),TEXT("Hide  /  west meadow"));
    const auto Shed=L(TEXT("Dielňa  /  západne od chaty"),TEXT("Workshop  /  west of lodge"));
    const FItem Items[]={
        {L(TEXT("Zelený kufor"),TEXT("Green case")),F::Case,P::Case,Lodge},
        {L(TEXT("Teodolit T-7"),TEXT("T-7 theodolite")),F::Case,P::Instructions,Lodge},
        {L(TEXT("Predsádka 18×"),TEXT("18× attachment")),F::Lens,P::Lens,
            L(TEXT("Skalná polica  /  severozápad"),TEXT("Rock shelf  /  northwest"))},
        {L(TEXT("Jantárový filter"),TEXT("Amber filter")),F::Amber,P::Animal,Hide},
        {L(TEXT("Suché čižmy"),TEXT("Dry boots")),F::DryBoots,P::Blind,Hide},
        {L(TEXT("Čelové svetlo"),TEXT("Headlamp")),F::Workshop,P::Shed,Shed},
        {L(TEXT("Kľúč a poistka"),TEXT("Wrench and fuse")),F::Workshop,P::Motor,Shed},
        {L(TEXT("Vzorka vody"),TEXT("Water sample")),F::Sample,P::Hydrology,
            L(TEXT("Prameň  /  pod podperou"),TEXT("Spring  /  below the trestle"))},
        {L(TEXT("Odtlačok M / 12"),TEXT("Rubbing M / 12")),F::Replica,P::Index,
            L(TEXT("Červený stĺpik  /  východ"),TEXT("Red post  /  east"))},
        {L(TEXT("Dodací list 3"),TEXT("Dispatch slip 3")),F::Slip,P::Slip,
            L(TEXT("Mólo  /  pod debnou"),TEXT("Pier  /  under a crate"))}
    };
    const auto& Item=Items[G.pick];
    const bool Found=R.has(Item.Fact);
    int Count=0;
    for (int I=0;I<10;++I)
    {
        const bool Have=R.has(Items[I].Fact);
        const bool Chosen=G.pick==I;
        const float Top=Y+81+I*51;
        Count+=Have;
        Tick(X+13,Top-9,19,Chosen?Red:Blue,Have);
        Word(Chosen?Heavy:Sans,Em(27),X+49,Top,Chosen?Red:Ink,Items[I].Name,Left,D-123);
        Word(Mono,Em(19),X+D,Top,Chosen?Red:Blue,FString::Printf(TEXT("%02d"),I+1),Right);
        if (Chosen) Rect(X+45,Top+10,D-45,3,Red);
        else Stroke(X+45,Top+12,X+D,Top+12,Thin(Blue,.25f));
        Hit(X-5,Top-34,D+10,47,Action::Point,I);
    }
    Hint(X,Y+616,TEXT("W S"),L(TEXT("Vybrať"),TEXT("Browse")),Ink,207,true);
    Word(Sans,Em(23),X+D,Y+616,Blue,FString(L(TEXT("Prevzaté   "),TEXT("Collected   ")))+
        FString::Printf(TEXT("%d / 10"),Count),Right,233);
    Footer(X,Y+681,D,L(TEXT("Zavrieť"),TEXT("Close")));
    Word(Strong,Em(35),B,Y+92,Ink,Item.Name,Left,D);
    Sketch(Item.Picture,B+99,Y+106,248,-3.f);
    Stroke(B,Y+359,B+D,Y+359,Thin(Blue,.47f));
    Tick(B+10,Y+394,19,Found?Blue:Red,Found);
    Word(Heavy,Em(23),B+41,Y+403,Found?Blue:Red,
        Found?G.pick==6&&R.has(F::Motor)?L(TEXT("Poistka založená"),TEXT("Fuse fitted")):
              L(TEXT("Prevzaté"),TEXT("Collected")):
              L(TEXT("Nevyzdvihnuté"),TEXT("Not collected")),Left,D-44);
    const auto Description=[&]()->FString
    {
        switch (G.pick)
        {
        case 0:
            return R.winter?
                L(TEXT("Náhradný náčrt vyžaduje tri merania. Cieľom je biela mohyla na severe."),
                  TEXT("The spare sketch needs three readings. Aim at the white cairn in the north.")):
                L(TEXT("Náčrt vo veku spája oranžový signál a polohu pôvodného medzníka. Otvor zápisník cez {J}."),
                  TEXT("The sketch inside the lid relates the orange vane to the old marker. Open your notes with {J}."));
        case 1:
            return R.has(F::ThirdSight)?
                L(TEXT("Kontrolný zámer je zapísaný. V denníku môžeš porovnať tri smery."),
                  TEXT("Check sight recorded. Compare all three rays in your journal.")):
                L(TEXT("{T} priloží ďalekohľad. Na bode A, B alebo C postav statív a použi {E}."),
                  TEXT("{T} lifts the scope. Set up at A, B or C and press {E} to record a sight."));
        case 2:
            return L(TEXT("Za polohami 6× a 12× pridáva tretí krok. {Shift} pri priblížení spomalí pohyb."),
                TEXT("Adds a third step beyond 6× and 12×. {Shift} slows movement while sighting."));
        case 3:
            if (Found)
                return L(TEXT("Oba kamzíky sú v zápise. {F} v ďalekohľade prepne teplý filter do hmly."),
                    TEXT("Both chamois are on record. {F} toggles the warm filter in the scope."));
            return L(TEXT("Zapíš cez {T} a {E} oba kamzíky. Jeden je na západnej lúke, druhý pri severnom žľabe."),
                TEXT("Use {T} and {E} to log both chamois. Find one in the west meadow and one in the north gully."));
        case 4:
            return L(TEXT("Drsná podrážka umožní prejsť aj strmšie úseky mimo chodníka."),
                TEXT("The studded soles allow steeper traverses away from the path."));
        case 5:
            return Found?R.has(F::Lamp)?
                L(TEXT("Svetlo svieti. Pri hľadaní odtlačkov ho vypneš cez {L}."),
                  TEXT("Lamp on. Press {L} to switch it off when reading prints.")):
                L(TEXT("Svetlo je vypnuté. Pred vstupom do tmavých stavieb ho zapni cez {L}."),
                  TEXT("Lamp off. Press {L} before entering a dark building.")):
                L(TEXT("V skrinke pri poistke je aj lampa na večerné meranie."),
                  TEXT("A lamp for the evening rounds is in the locker with the fuse."));
        case 6:
            return R.has(F::Motor)?
                L(TEXT("Skúška pohonu prešla. Kľúč je späť v kufri. Poistka zostala v rozvádzači."),
                  TEXT("Drive test passed. Wrench back in the case. Fuse left in the switchboard.")):
                L(TEXT("Otvor stavidlo pri južnom moste. Potom vlož poistku v stanici lanovky."),
                  TEXT("Open the sluice at the south bridge, then fit the fuse at the terminal."));
        case 7:
            return Found?
                L(TEXT("Odbery pod vrtom a z prameňa sa podobajú. Oľga dá návrh na ochranu pásma."),
                  TEXT("The bore and spring samples look alike. Oľga will propose protection.")):
                L(TEXT("Porovnaj odbery pri prameni na východe. O výsledok sa zaujíma Oľga."),
                  TEXT("Compare the samples at the eastern spring. Oľga needs the result."));
        case 8:
            return Found?R.matchingHeel()?
                L(TEXT("Pri stĺpiku bol rovnaký odlomený podpätok ako v chate. Skontroluj zoznam zásob."),
                  TEXT("The broken tread at the post matches the lodge print. Check the cargo list.")):
                L(TEXT("Na rube je M / 12. Porovnaj stopy pri stĺpiku s odtlačkom pri dverách chaty."),
                  TEXT("M / 12 on the back. Compare the tracks with the print at the lodge door.")):
                L(TEXT("Otoč raznicu a prezri rub. Takto dokážeš porovnať oba medzníky číslo 24."),
                  TEXT("Turn the stamp and examine its back. Compare the two markers numbered 24."));
        default:
            return Found?
                L(TEXT("Dodávka je staršia než povolenie stavby. V zozname je palivo a lieky."),
                  TEXT("The delivery predates the works permit. Fuel and medicine are listed.")):
                L(TEXT("Hľadaj doklad o skutočnom náklade lanovky pod debnou na móle."),
                  TEXT("Look beneath the crate on the pier for a record of the real cargo."));
        }
    };
    Lines(Body,Em(24),B,Y+438,D,144,Ink,Controls(Description()));
    Word(Sans,Em(21),B,Y+617,Blue,Item.Place,Left,D);
    Stroke(B,Y+649,B+D,Y+649,Thin(Ink,.49f),1.2f);
    Hint(B,Y+681,TEXT("N"),L(TEXT("Ukázať na mape"),TEXT("Show on map")),Ink,263,true);
    Hit(B,Y+655,262,42,Action::Mark);
    const bool Lamp=G.pick==5 && Found;
    Hint(B+277,Y+681,Lamp?TEXT("L"):TEXT("J"),Lamp?L(TEXT("Svetlo"),TEXT("Lamp")):
        L(TEXT("Denník"),TEXT("Journal")),Ink,D-277,true);
    Hit(B+271,Y+655,D-271,42,Lamp?Action::Light:Action::Book);
}
}

#include "Print/Folio.h"

namespace SurveyPrint
{
FString FPressroom::Verdict(basin::Ending End) const
{
    using E=basin::Ending;
    switch (End)
    {
        case E::Freeze:return L(TEXT("Zastaviť stavbu"),TEXT("Stop the works"));
        case E::Relief:return L(TEXT("Povoliť zásobovanie"),TEXT("Permit supplies"));
        case E::Spur:return L(TEXT("Vytýčiť hornú trasu"),TEXT("Survey the upper line"));
        case E::Inquiry:return L(TEXT("Otvoriť vyšetrovanie"),TEXT("Open an inquiry"));
        default:return {};
    }
}
FString FPressroom::Rationale(basin::Ending End) const
{
    using E=basin::Ending;
    switch (End)
    {
        case E::Freeze:return L(
            TEXT("Obnoviť hranicu z roku 1954 a odstaviť lanovku. Nosiči budú musieť doniesť zásoby cez sedlo."),
            TEXT("Restore the 1954 boundary and close the cableway. Porters will have to carry supplies over the pass."));
        case E::Relief:return L(
            TEXT("Povoliť iba zimné zásoby. Lanovka ostane pod dohľadom v chode. Nový základ pri prameni sa zatiaľ nesmie rozšíriť."),
            TEXT("Allow winter supplies only. The line can operate under supervision. No further work on the new footing by the spring."));
        case E::Spur:return L(
            TEXT("Odstaviť dnešnú trať. Podperu presunúť nad mohylu, mimo prameňa. Odklad znamená zimu bez lanovky."),
            TEXT("Close the current line. Move the trestle above the cairn, clear of the spring. The delay costs a winter without the lift."));
        case E::Inquiry:return L(
            TEXT("Odovzdať kópiu opravy aj výpovede. Oddeliť núdzovú jazdu od zmeny hranice. Zásobovanie ostane pod dozorom."),
            TEXT("File the carbon copy and statements. Distinguish the emergency run from the boundary change. Keep supplies moving under supervision."));
        default:return {};
    }
}
FString FPressroom::Evidence(basin::Ending End) const
{
    using Path=basin::Lead;
    if (!R.current()) return L(TEXT("Platné rozhodnutie"),TEXT("Ruling on file"))+FString(TEXT("   /   "))+Verdict(R.verdict);
    switch (R.lead(End))
    {
        case Path::Original:return L(TEXT("Nájdi pôvodný medzník a over jeho raznicu na rube."),
            TEXT("Find the old marker and check the reverse of the stamp."));
        case Path::Marta:return L(TEXT("Vyžiadaj si výpoveď Marty z archívu cez telefón v chate."),
            TEXT("Call Marta in the archive from the lodge phone."));
        case Path::Bohus:return L(TEXT("Zavolaj z chaty Bohušovi. Potrebuješ aj stanovisko stavby."),
            TEXT("Call Bohuš from the lodge. Get the foreman’s side of the story."));
        case Path::Julo:return L(TEXT("Zavolaj Julovi z jednej zo staníc lanovky."),
            TEXT("Call Julo from either cableway terminal."));
        case Path::Tools:return L(TEXT("Vezmi poistku v dielni za chatou. Pohon potrebuje skúšku."),
            TEXT("Collect the fuse behind the lodge. The drive needs a test."));
        case Path::Water:return L(TEXT("Otvor stavidlo pri južnom moste. Turbína je bez vody."),
            TEXT("Open the sluice at the south bridge to feed the turbine."));
        case Path::Fuse:return L(TEXT("V stanici založ poistku a spusti skúšku pohonu."),
            TEXT("Fit the fuse and test the drive at either terminal."));
        case Path::Manifest:return L(TEXT("Pod debnou na móle je dodací list. Skontroluj dátum."),
            TEXT("Find the dispatch slip beneath the crate on the pier. Check the date."));
        case Path::Duplicate:return L(TEXT("Over rub raznice na červenom stĺpiku pri východnom brehu."),
            TEXT("Check the back of the stamp on the red post near the east bank."));
        case Path::Spring:return L(TEXT("Over pôvod kalu pri prameni pod východnou stanicou."),
            TEXT("Trace the silt at the spring below the east terminal."));
        case Path::Copy:return L(TEXT("Zober kópiu povolenia z dozornej na severovýchode."),
            TEXT("Take the permit copy from the watch office in the northeast."));
        case Path::Drive:return L(TEXT("Zameraj modrý terč pohonu z dvoch stanovíšť."),
            TEXT("Fix the blue winch vane from two stations."));
        case Path::East:return L(TEXT("Zameraj žltú podperu z dvoch bodov alebo prilož dodací list aj zhodu stôp."),
            TEXT("Fix the yellow trestle from two stations or pair the cargo slip with matching prints."));
        case Path::North:return R.winter?
            L(TEXT("Doplň dva smery na oranžový signál."),TEXT("Add two bearings on the orange signal.")):
            L(TEXT("Doplň dva smery na bielu mohylu."),TEXT("Add two bearings on the white cairn."));
        case Path::Ready:return L(TEXT("Dôkazy sú úplné. Hlásenie môžeš podať cez poľný telefón."),
            TEXT("Evidence complete. File your report on the field phone."));
    }
    return {};
}

void FPressroom::Ruling()
{
    using E=basin::Ending;
    const float X=CX-512,B=CX+61,Y=CY-342,D=451;
    Binder();
    Cap(X,Y,Red,L(TEXT("Komisia  /  spojenie 24"),TEXT("Board  /  line 24")),D);
    Cap(B,Y,Red,L(TEXT("Očakávaný účinok"),TEXT("Expected effect")),D);
    Accent(X,Y+17,D,Ink);
    Accent(B,Y+17,D,Ink);
    Word(Strong,Em(38),X,Y+94,Ink,L(TEXT("Znenie návrhu"),TEXT("Recommendation")),Left,D);
    for (int I=0;I<5;++I)
    {
        const auto Choice=E(I+1);
        const bool Chosen=G.pick==I;
        const bool Ready=I==4||R.eligible(Choice);
        const auto Colour=Chosen?Red:Ready?Ink:Blue;
        const float Top=Y+173+I*79;
        if (I<4) Tick(X+17,Top-10,23,Colour,Ready);
        else Stroke(X+5,Top-8,X+30,Top-8,Colour,3);
        Word(Chosen?Heavy:Sans,Em(28),X+49,Top,Colour,I<4?Verdict(Choice):
            L(TEXT("Doplniť spis v teréne"),TEXT("Return for evidence")),Left,D-57);
        if (Chosen) Rect(X+47,Top+13,D-47,3,Colour);
        else Stroke(X+47,Top+13,X+D,Top+13,Thin(Blue,.27f));
        Hit(X-5,Top-45,D+10,73,Action::Use,I);
    }
    Lines(Sans,Em(22),X,Y+547,D,81,Blue,L(
        TEXT("Zaškrtnuté návrhy môžeš podať. Pred odoslaním potvrdíš výber."),
        TEXT("Ticked options are ready. You will be asked to confirm before filing.")));
    Footer(X,Y+681,D,L(TEXT("Späť"),TEXT("Back")));
    if (G.pick==4)
    {
        Sketch(basin::Paper::Index,B+106,Y+74,237,-5.f);
        Lines(Body,Em(27),B,Y+361,D,222,Ink,Controls(
            L(TEXT("Bez podania ostane spis otvorený. Pozri si podmienky návrhov na piatom liste denníka. {N} označí nasledujúce miesto na mape."),
              TEXT("The file remains open. Check the proposals on sheet five of the journal. Use {N} there to mark the next location."))));
    }
    else
    {
        const auto Proposed=E(G.pick+1);
        Word(Strong,Em(33),B,Y+93,Ink,Verdict(Proposed),Left,D);
        Lines(Body,Em(26),B,Y+141,D,214,Ink,Rationale(Proposed));
        const bool Ready=R.eligible(Proposed);
        Accent(B,Y+376,D,Ready?Blue:Red);
        Cap(B,Y+434,Ready?Blue:Red,Ready?L(TEXT("Úplné"),TEXT("Complete")):
            L(TEXT("Chýbajúci dôkaz"),TEXT("Missing evidence")),D);
        Lines(Heavy,Em(25),B,Y+469,D,152,Blue,Evidence(Proposed));
    }
    Stroke(B,Y+649,B+D,Y+649,Thin(Ink,.49f));
    Hint(B,Y+681,TEXT("W S"),L(TEXT("Vybrať"),TEXT("Choose")),Ink,202,true);
    Hint(B+231,Y+681,TEXT("E"),L(TEXT("Ďalej"),TEXT("Next")),Ink,207,true);
    Hit(B+226,Y+653,220,43);
}
void FPressroom::Decision()
{
    const bool Fresh=G.page==basin::Page::Reset;
    const auto Proposal=basin::Ending(G.reportChoice+1);
    const float X=CX-458,Y=CY-265,D=916;
    Rect(0,0,W,H,Thin(Black,.67f));
    Image(TEXT("Fiber_Ink"),X+23,Y-4,D,533,Dye(0xc3b593),-3.1f);
    Leaf(X,Y,D,530);
    Cap(X+51,Y+64,Red,Fresh?
        L(TEXT("Nový zápisník"),TEXT("New journal")):
        L(TEXT("Komisia  /  konečné rozhodnutie"),TEXT("Board  /  final ruling")),D-102);
    Accent(X+51,Y+91,D-102,Ink);
    const auto Heading=Fresh?G.choosingWinter()?
        L(TEXT("Návrat v snehu"),TEXT("Return in snow")):
        L(TEXT("Nové meranie"),TEXT("Start a fresh survey")):Verdict(Proposal);
    Word(Strong,Em(42),X+51,Y+169,Ink,Heading,Left,D-112);
    const auto Statement=Fresh?
        L(TEXT("Nová výprava nahradí uloženú pozíciu, výstroj aj dôkazy. Odomknuté rozhodnutia a nastavenia ostanú zachované."),
          TEXT("A new expedition replaces the saved position, kit and evidence. Unlocked endings and settings will be kept.")):
        L(TEXT("Po odoslaní ostane rozhodnutie v tomto zápisníku záväzné. V doline môžeš ďalej skúmať stopy, no verdikt už nezmeníš."),
          TEXT("Filing makes this ruling final for the current journal. You may still explore the valley and examine evidence."));
    Lines(Body,Em(29),X+51,Y+209,D-102,143,Ink,Statement);
    Stroke(X+51,Y+371,X+D-51,Y+371,Thin(Blue,.52f));
    for (int I=0;I<2;++I)
    {
        const float ChoiceX=X+57+410*I;
        const auto Chosen=G.pick==I;
        Tick(ChoiceX+15,Y+418,25,Chosen?Red:Blue,Chosen);
        Word(Chosen?Heavy:Sans,Em(28),ChoiceX+49,Y+429,Chosen?Red:Ink,I==1?
            L(TEXT("Späť"),TEXT("Go back")):Fresh?L(TEXT("Začať znova"),TEXT("Start over")):
            L(TEXT("Podať hlásenie"),TEXT("File report")),Left,339);
        Hit(ChoiceX,Y+386,387,61,Action::Use,I);
    }
    Hint(X+60,Y+490,TEXT("A D"),L(TEXT("Zmeniť výber"),TEXT("Change selection")),Ink,365,true);
    Hint(X+468,Y+490,TEXT("E"),L(TEXT("Potvrdiť"),TEXT("Confirm")),Ink,329,true);
}
void FPressroom::Outcome()
{
    using E=basin::Ending;
    using P=basin::Paper;
    const auto Message=[&]()
    {
        switch (R.verdict)
        {
        case E::Freeze:return L(
            TEXT("Na druhý deň ráno zložil Julo lano. Bohuš sa na obed vrátil k mlčiacemu navijaku pre posledné vrece múky a vyniesol ho sám. Marta odniesla obe mapy do archívu. Na obálku ceruzou pripísala, že kameň sa nepohol."),
            TEXT("Julo took down the rope at dawn. At noon Bohuš returned to the silent winch for the last sack of flour and carried it up himself. Marta filed both maps. In pencil, on the envelope, she noted that the stone had never moved."));
        case E::Relief:return L(
            TEXT("Prvá klietka vyviezla lieky, druhá vrátila prázdne nádoby. V hornej chate znovu svietili obe okná. Na ráme provizórneho pohonu visí do jari biela plomba. Oľga chodí ku prameňu každý deň. Účet za novú pätku ostáva otvorený."),
            TEXT("The first cage brought medicine up. The next carried empty tins down. Both windows at the upper hut were lit again. A white seal will stay on the drive until spring. Oľga checks the water daily. The bill for the new footing is still open."));
        case E::Spur:return L(
            TEXT("Oľga zarazila pri mohyle prvý kolík novej trasy. Julo vypol pohon a ešte pred snežením vytiahol zo zeme červený stĺpik. Na jar položili lano vyššie. V septembri prišla pohľadnica s kresbou dvoch čistých pohárov."),
            TEXT("Oľga put the first peg of the new line by the cairn. Julo shut down the drive and lifted the red stake before the snow. In spring they hung the rope higher up. In September a postcard came, with a drawing of two clear glasses."));
        case E::Inquiry:return L(
            TEXT("Na stole komisie zostal preklepový papier. Žitný na ňom spoznal svoj podpis aj zmenu, ktorá mala presunúť cenu pätky na okres. Julo smie voziť zásoby. O stavbe sa rozhodne až po zime. Marta vrátila do dosiek aj druhú mapu."),
            TEXT("The carbon copy lay on the board’s desk. Žitný recognised his signature and the change meant to shift the footing bill to the district. Julo can keep carrying supplies. Construction must wait until spring. Marta put the second map back into the file."));
        default:return TEXT("");
        }
    };
    Rect(0,0,W,H,Thin(Black,.70f));
    const float X=CX-526,Y=CY-361,D=1052;
    Image(TEXT("Fiber_Ink"),X+30,Y-6,D,730,Dye(0xc3b593),-3.f);
    Leaf(X,Y,D,722);
    Cap(X+51,Y+64,Red,L(TEXT("Správa z doliny"),TEXT("Word from the valley")),651);
    Word(Mono,Em(20),X+D-51,Y+64,Blue,FString::Printf(TEXT("24  /  %02d"),int(R.verdict)),Right,198);
    Accent(X+51,Y+90,D-102,Ink);
    const TCHAR* Heads[]={
        TEXT(""),L(TEXT("Vrece múky"),TEXT("A sack of flour")),
        L(TEXT("Dve okná"),TEXT("Two windows")),L(TEXT("Horná trasa"),TEXT("The upper line")),
        L(TEXT("Druhá mapa"),TEXT("The second map"))
    };
    const P Motifs[]={P::Index,P::Stove,P::Motor,P::Cairn,P::Archive};
    Word(Strong,Em(48),X+49,Y+173,Ink,Heads[int(R.verdict)],Left,716);
    Lines(Body,Em(26),X+51,Y+209,669,277,Ink,Message(),1.19f);
    Sketch(Motifs[int(R.verdict)],X+746,Y+165,242,-6.f);
    Loop(X+863,Y+452,47,Red,2,80);
    Loop(X+863,Y+452,42,Red,1.3f,80);
    Word(Heavy,Em(27),X+863,Y+463,Red,TEXT("24"),Centre,71);
    for (int I=0;I<4;++I)
        Tick(X+782+I*54,Y+541,22,Blue,(O.unlocks&(1<<I))!=0);
    Lines(Heavy,Em(22),X+51,Y+499,666,87,Blue,R.winter?
        L(TEXT("Zimný zápisník ostáva otvorený pre ďalšie pozorovania."),
          TEXT("The winter journal stays open for further observations.")):
        L(TEXT("Odomknutý návrat v snehu. Tri stanoviská, iný signál a ťažšia viditeľnosť."),
          TEXT("Return in snow unlocked. Three stations, a new target and reduced visibility.")));
    Stroke(X+51,Y+603,X+D-51,Y+603,Thin(Ink,.49f));
    const TCHAR* Items[]={
        L(TEXT("Titulky"),TEXT("Credits")),L(TEXT("Do doliny"),TEXT("Explore")),
        L(TEXT("Hlavné menu"),TEXT("Main menu"))
    };
    for (int I=0;I<3;++I)
    {
        const float Place=X+54+326*I;
        const bool Chosen=G.pick==I;
        if (Chosen) Word(Heavy,Em(28),Place,Y+667,Red,TEXT(">"));
        Word(Chosen?Heavy:Sans,Em(27),Place+35,Y+667,Chosen?Red:Ink,Items[I],Left,248);
        Hit(Place-7,Y+626,302,59,Action::Use,I);
    }
}
}

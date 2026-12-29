#include "Print/Folio.h"

namespace SurveyPrint
{
void FPressroom::Sketch(basin::Paper Index,float X,float Y,float Size,float Angle)
{
    const int N=int(Index);
    Image(TEXT("Studies_Ink"),X,Y,Size,Size,Tint::White,Angle,
        (N%4)*.25f,(N/4)*.25f,.25f,.25f);
}
void FPressroom::Notelet()
{
    using P=basin::Paper;
    using F=basin::Fact;
    using V=basin::Beacon;
    struct FPage
    {
        const TCHAR* Head;
        FString Copy;
        const TCHAR* Below;
    };
    const auto Find=[&]()->FPage
    {
        using E=basin::Ending;
        if (R.verdict==E::Freeze && G.note==P::Motor)
            return {L(TEXT("Zložené lano"),TEXT("The last coil")),
                L(TEXT("Julo stiahol lano na dve laty. Na spodnom závite nechal červenú nitku z mapy. Ďalšie vrece už nik neprevážal. Na debne našiel niekto ošúchaný popruh a vyrobil z neho nosidlá na múku."),
                  TEXT("Julo coiled the rope on two timbers. The red thread from the map is on the bottom loop. No more sacks crossed by cable. Somebody cut a worn strap off a crate and made a flour sling.")),
                L(TEXT("Na tabuli je oznam o odstávke. Julo ostal na linke."),
                  TEXT("The sign confirms the closure. Julo is still on the line."))};
        if (R.verdict==E::Relief && G.note==P::East)
            return {L(TEXT("Posledná debna"),TEXT("The fourth crate")),
                L(TEXT("Štyri debny hore, dve prázdne kanvy dolu. Na viečku je detskou ceruzkou nakreslená zákruta a dve svetlá. V hornej chate čakali pri oknách, kým sa klietka vrátila po ďalší náklad."),
                  TEXT("Four crates up, two empty cans down. Someone has drawn a bend and two lights on a lid in crayon. They watched from the upper hut until the cage came back for its next load.")),
                L(TEXT("Na ovládači západnej stanice pribudla biela plomba."),
                  TEXT("There is a white seal on the west controls."))};
        if (R.verdict==E::Spur && G.note==P::Cairn)
            return {L(TEXT("Bod K 1"),TEXT("New peg K 1")),
                L(TEXT("Oľga zarazila kolík vedľa starej mohyly. Na špagáte je už uzol aj pre druhý bod. Mokrý papier pod ním drží pokope tá istá páska, ktorou sme označovali vzorky."),
                  TEXT("Oľga drove a peg beside the old cairn. A knot on the string marks the next point. The strip of wet paper beneath it is held together with the same tape we used on the water samples.")),
                L(TEXT("Červený stĺpik leží pri starej jamke. Dole na prameni čaká Oľga."),
                  TEXT("The red post lies by its hole. Oľga is waiting at the spring."))};
        if (R.verdict==E::Inquiry && G.note==P::Archive)
            return {L(TEXT("Výpis zo spisu"),TEXT("The notice")),
                L(TEXT("Prílohy ostávajú v dozornej. Komisia si vyžiadala pôvodný náčrt aj opravené povolenie. Na stole sú oba listy previazané červenou šnúrou. Žitného podpis už nikto nezakryl."),
                  TEXT("Both attachments stay at the watch office. The board wants the first sketch and the amended permit. They are tied together in red cord on the desk. Žitný’s signature lies uncovered.")),
                L(TEXT("Lanovka smie prevážať zásoby. Stavbu zastavili. Marta čaká pri telefóne."),
                  TEXT("Supplies may cross. Construction is suspended. Marta is on the phone."))};
        switch (G.note)
        {
        case P::Case:
            return {L(TEXT("Zelený kufor"),TEXT("The green case")),
                R.winter?
                L(TEXT("Prístroj zostal suchý. Biela mohyla na severe nahrádza oranžový signál. Zameraj ju zo stanovíšť A, B aj C. Od priesečníka choď 76 m na východ a 61 m na juh."),
                  TEXT("The instrument is dry. Use the white cairn in the north instead of the orange signal. Sight it from A, B and C. From the intersection walk 76 m east and 61 m south.")):
                L(TEXT("Na veku je náčrt z roku 1954. Nájdi oranžový terč za plesom. Zameraj ho z dvoch rôznych stanovíšť A, B alebo C. Od priesečníka choď 14 m na východ a 14 m na juh."),
                  TEXT("A sketch from 1954 lines the lid. Find the orange vane across the lake. Sight it from two different stations, A, B or C. Walk 14 m east and 14 m south of the intersection.")),
                L(TEXT("{M} otvorí mapu. Bod A je na západnom brehu. Pred odchodom môžeš zavolať z chaty."),
                  TEXT("{M} opens the map. Station A is on the west shore. You can use the lodge phone before leaving."))};
        case P::Instructions:
            return {L(TEXT("Prvý zámer"),TEXT("First sight")),
                Pad?
                L(TEXT("V otvorenom zámere nájdi terč. Priblíž ho cez RB. Čiernu čiarku v strede terča daj do kríža a stlač A. LB spomalí pohyb. Stlačením RS zistíš približný smer."),
                  TEXT("Find the vane in the open sight. Use RB to zoom. Align the crosshairs with its black centre line and press A. LB slows your aim. Press RS for an approximate bearing.")):
                L(TEXT("V otvorenom zámere nájdi terč. Kolieskom alebo + ho priblíž. Čiernu čiarku v strede terča daj do kríža a stlač E. Shift spomalí pohyb. H pripomenie smer."),
                  TEXT("Find the vane in the open sight. Zoom with the wheel or +. Put the crosshairs on its black centre line and press E. Shift slows your movement. H shows the bearing.")),
                R.winter?
                L(TEXT("Biela mohyla • A, B aj C. {M} zobrazí smery. {T} zloží statív."),
                  TEXT("White cairn • A, B and C. {M} shows the rays. {T} packs the tripod.")):
                L(TEXT("Oranžový signál • dve stanovištia. {M} zobrazí smery. {T} zloží statív."),
                  TEXT("Orange signal • two stations. {M} shows the rays. {T} packs the tripod."))};
        case P::Archive:
            return {L(TEXT("Preklepový papier"),TEXT("The carbon copy")),
                L(TEXT("Pod modrou kópiou povolenia presvitá pôvodné číslo 24. Červená oprava posunula čiaru na východ o dvadsaťsedem metrov. Žitného podpis pretína obe čiary."),
                  TEXT("The original 24 shows through a blue carbon copy of the permit. A red correction moves the line twenty-seven metres east. Žitný’s signature crosses both strokes.")),
                L(TEXT("Ak beží pohon, telefón pri spise funguje. Použi ho znova."),
                  TEXT("If the drive is running the archive phone works. Use this desk again."))};
        case P::Shed:
            return {L(TEXT("Rezervná poistka"),TEXT("The spare fuse")),
                L(TEXT("V plechovej skrinke leží kľúč, poistka a čelové svetlo. Na papieri od Jula je pokyn pustiť najprv vodu cez stavidlo pri južnom moste."),
                  TEXT("A wrench, fuse and headlamp in the metal locker. Julo’s pencil note says to open the sluice by the south bridge before starting the drive.")),
                L(TEXT("{L} prepína svetlo. Poistku založíš pri štarte pohonu."),TEXT("{L} toggles the headlamp. Fit the fuse at the drive."))};
        case P::Motor:
            return {L(TEXT("Pohon drží"),TEXT("The drive holds")),
                L(TEXT("Nová poistka zapadla. Hlavné koleso berie lano a v slúchadle konečne počuť vzdialený archív. Klietka má pri rozjazde ostrý zvuk."),
                  TEXT("The fuse seats with a click. The bullwheel takes the rope and I can hear the archive through the receiver. The cage starts with a sharp clank.")),
                L(TEXT("Klietku privoláš z oboch strán. {E} skráti jazdu."),TEXT("Call the cage from either bank. {E} finishes the crossing early."))};
        case P::Slip:
            return {L(TEXT("Dodací list 3"),TEXT("Dispatch slip 3")),
                L(TEXT("Zásielka múky, liekov a paliva na zimu. Dátum 12. októbra je skorší než povolenie stavby. V rohu je ceruzou dopísané M / 12 a Julo Hanák."),
                  TEXT("Flour, medicine and fuel for winter. Dated 12 October, before the works were authorised. The corner bears a pencil note, M / 12 and Julo Hanák.")),
                R.has(F::Mechanic)?
                L(TEXT("Dodací list aj mechanikova výpoveď sú v zápisníku."),
                  TEXT("The slip and the mechanic’s account are both in your journal.")):
                L(TEXT("V západnej stanici sa na zásielku opýtaj mechanika."),
                  TEXT("Ask the mechanic at the west terminal about the cargo."))};
        case P::Lens:
            return {L(TEXT("Predsádka 18×"),TEXT("18× attachment")),
                L(TEXT("V koženom puzdre je úzky objektív. Predĺži zámer na vzdialenú podperu. Pri veľkom zväčšení stačí aj drobný pohyb."),
                  TEXT("A narrow objective in a leather sleeve. It brings the distant trestle closer. At this magnification even the smallest movement matters.")),
                L(TEXT("Po zväčšení 12× stlač {+}. Pohyb zjemníš cez {Shift}."),
                  TEXT("Press {+} once more at 12×. Use {Shift} to fine-tune your aim."))};
        case P::Intake:
            return {L(TEXT("Voda pre turbínu"),TEXT("Water to the turbine")),
                L(TEXT("Ručička sa zastavila na značke. Prúd vyplavil z mriežky ihličie. Pod mostom sa rozbehli lopatky a zrazu počuť každú druhú, ako škrie o kryt."),
                  TEXT("The needle settles on the mark. Pine needles wash through the grille. Beneath the bridge the blades begin to turn. Every other blade rasps against the cover.")),
                R.has(F::Motor)?
                L(TEXT("Pohon prešiel skúškou."),TEXT("The drive has passed its test.")):
                R.has(F::Workshop)?
                L(TEXT("Vezmi poistku k pohonu v západnej stanici."),TEXT("Take your fuse to the drive at the west terminal.")):
                L(TEXT("Pred skúškou pohonu nájdi poistku v dielni."),TEXT("Find the fuse in the workshop before testing the drive."))};
        case P::Hydrology:
            return {L(TEXT("Číra voda, jemný kal"),TEXT("Clear water, fine silt")),
                L(TEXT("Na dne prameňa aj pod vrtom zostal podobný nános. Zhodu má preveriť Oľga. Podľa jej mapy stojí nová podpera priamo v zbernom pásme. Starý plán ho obchádzal."),
                  TEXT("Similar silt settles in the bore and spring samples. Oľga will check the match. Her map puts the new footing in the catchment. The earlier alignment avoided it.")),
                R.book.fix(V::Cairn).valid && R.book.fix(V::Signal).valid?
                L(TEXT("Oba severné terče sú zamerané. V zápisníku nájdeš podklady pre vrchnú trasu."),
                  TEXT("Both northern fixes are in. Check your journal for the upper line proposal.")):
                L(TEXT("Pre obchádzku premeraj aj druhý terč na severe."),
                  TEXT("To propose a diversion, survey the other northern vane as well."))};
        case P::Blind:
            return {L(TEXT("Strážcov odkaz"),TEXT("The ranger’s note")),
                L(TEXT("Na západnej lúke a pri severnom žľabe vídavam po jednom kamzíkovi. Zmysel má iba druhý, nezávislý záznam. Suché čižmy nechávam v búdke."),
                  TEXT("One chamois on the west meadow, another near the north gully. A second, distinct sighting matters. I left dry boots in the hide.")),
                L(TEXT("{T} zdvihne ďalekohľad. Zameraj oboch, každého zapíš cez {E}."),
                  TEXT("{T} lifts the scope. Centre each animal separately and record it with {E}."))};
        case P::Cairn:
            return {L(TEXT("Vrchná trasa"),TEXT("The upper line")),
                L(TEXT("Pod ploskou žulou je záložný náčrt. Od stredu bieleho terča merali 76 m na východ a 61 m na juh. Stará hranica sa dá obnoviť aj odtiaľto."),
                  TEXT("A reserve sketch beneath the granite. The old line lies 76 m east and 61 m south of the white vane. This gives another way to check the boundary.")),
                L(TEXT("Pre návrh novej trasy treba zamerať biely aj oranžový terč."),
                  TEXT("A new alignment requires fixes on both white and orange vanes."))};
        case P::Stove:
            return {L(TEXT("Tri suché polená"),TEXT("Three dry logs")),
                L(TEXT("Stará kachľová pec sa ozvala puknutím. Zápisník schne. Cez sklo už rozoznám protiľahlý breh. Kým príde ďalšia prehánka, stihnem jedno meranie."),
                  TEXT("A tile cracks as the stove warms. The logbook dries by the fire. I can make out the far shore again. Enough time for a reading before the next shower.")),
                L(TEXT("Teraz bude na chvíľu lepšie vidno."),TEXT("Visibility briefly improves."))};
        case P::East:
            return {L(TEXT("Čerstvá pätka"),TEXT("Fresh concrete")),
                L(TEXT("Malta pod žltým terčom ešte nie je tvrdá. Základ je nový. V starom náčrte na tomto mieste vidím iba tenkú modrú čiaru prameňa."),
                  TEXT("The mortar under the yellow vane has yet to set. The footing is new. The old sketch shows only the thin blue line of the spring here.")),
                R.has(F::Sample)?
                L(TEXT("Porovnaj vzorku z prameňa s červenou čiarou na mape."),
                  TEXT("Compare the spring sample with the red permit line on the map.")):
                L(TEXT("Odberné miesto je západne od podpery."),TEXT("The sampling point is west of the trestle."))};
        case P::Heel:
            return {L(TEXT("Odlomený podpätok"),TEXT("A broken heel")),
                L(TEXT("V zaschnutom blate chýba ľavý roh podpätku. Stopy vedú od telefónu ku dverám. Ak nájdem rovnakú stopu v teréne, spojí obe miesta. Sama osebe však neurčí človeka."),
                  TEXT("The left corner of a heel is missing in the dried mud. Prints run from the phone to the door. A match outdoors could link the two places. It cannot identify the wearer.")),
                R.matchingHeel()?
                L(TEXT("Vzory sa zhodujú. Pozri si fyzické dôkazy v zápisníku."),
                  TEXT("The two prints match. Check physical evidence in your notes.")):
                L(TEXT("Porovnaj vzor pri červenom stĺpiku s číslom 24."),
                  TEXT("Compare the tread at the red post marked 24."))};
        default:return {TEXT("24"),Task(),TEXT("Šeré pleso")};
        }
    };
    const auto Item=Find();
    const float X=CX-512,Y=CY-294;
    Rect(0,0,W,H,Thin(Black,.55f));
    Image(TEXT("Fiber_Ink"),X+36,Y-10,966,606,Dye(0xc3b593),-2.6f);
    Leaf(X,Y,1024,588);
    const auto FolioNumber=FString::Printf(TEXT("24  /  %02d"),int(G.note)+1);
    Cap(X+51,Y+58,Red,L(TEXT("Terénny zápis"),TEXT("Field entry")),495);
    Word(Mono,Em(20),X+960,Y+58,Blue,FolioNumber,Right,280);
    Stroke(X+49,Y+81,X+967,Y+81,Thin(Blue,.52f));
    Word(Strong,Em(44),X+48,Y+149,Ink,Item.Head,Left,645);
    Lines(Body,Em(28),X+51,Y+179,631,247,Ink,Item.Copy,1.22f);
    Sketch(G.note,X+700,Y+125,285,-4.5f);
    Stroke(X+51,Y+423,X+968,Y+423,Thin(Blue,.46f));
    Lines(Heavy,Em(25),X+51,Y+449,733,106,Blue,Controls(Item.Below),1.17f);
    Hint(X+824,Y+508,TEXT("E"),L(TEXT("Ďalej"),TEXT("Next")),Ink,151,true);
    Hit(X+36,Y+422,951,141);
}
}

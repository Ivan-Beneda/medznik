#include "Print/Folio.h"

namespace SurveyPrint
{
FString FPressroom::Owner(basin::Witness Person) const
{
    using Wt=basin::Witness;
    switch (Person)
    {
        case Wt::Marta:return TEXT("Marta Šoltésová");
        case Wt::Bohus:return TEXT("Bohuš Žitný");
        case Wt::Julo:return TEXT("Julo Hanák");
        case Wt::Olga:return TEXT("Oľga Koreňová");
        default:return {};
    }
}
FString FPressroom::Quote(basin::Witness Person,int Choice) const
{
    using Wt=basin::Witness;
    switch (Person)
    {
        case Wt::Marta:
            if (Choice==1) return L(
                TEXT("Otec v júni päťdesiatštyri vyrazil do mosadze K / 07. Pozri sa na rub. Zvrchu sú obe dvadsaťštvorky rovnaké. Pôvodný kameň uložili naležato, aby ho na jar nestrhla voda."),
                TEXT("Father struck K / 07 in brass in June ’54. Turn the stamp over. Both twenty-fours look alike from the top. They laid the first stone flat so spring floods couldn’t carry it off."));
            if (Choice==2) return L(
                TEXT("Na severovýchode je stará dozorná. V spodnej zásuvke nechávam preklepový papier. Opravu z neho nezoškrabú. Kým beží turbína, dovoláš sa odtiaľ rovno komisii."),
                TEXT("Find the old watch office in the northeast. I keep carbon sheets in the bottom drawer. They can’t scrape the correction off those. With the turbine running, call the board from there."));
            return L(TEXT("Tu archív. Zložku dvadsaťštyri mi vrátili bez priesvitky. Na špendlíku ostala jedna červená nitka."),
                TEXT("Archive here. Folder twenty-four came back without the tracing. There’s a red thread still caught on the pin."));
        case Wt::Bohus:
            if (Choice==1) return L(
                TEXT("V hornej chate čakajú dve rodiny. Ešte jeden náklad, potom zložím lano. Len čo ma v marci pustia späť, pôjdem po vrchnej trase. Ak mi ju dovtedy niekto zameria."),
                TEXT("Two families are waiting at the upper hut. One last load and I’ll take down the rope. Come March I’ll use the upper route, if somebody can survey it by then."));
            if (Choice==2) return L(
                TEXT("Čiaru som potiahol ja. Ak sa zakreslí ako trvalá, okres preplatí navijak aj nový základ. Dovtedy visí celý účet na mne. Pozri si to v dozornej, papier znesie aj môj podpis."),
                TEXT("I drew that line. If it becomes permanent the district pays for the winch and the new footing. Until then the bill is mine. Check the watch office. My signature is on it."));
            return L(TEXT("Žitný pri telefóne. Čakajú na môj podpis, ja na váš. Keď nasneží, na druhý breh nám nepôjde ani nosič."),
                TEXT("Žitný speaking. They’re waiting on my signature, I’m waiting on yours. After the first snow even the porters won’t cross."));
        case Wt::Julo:
            if (Choice==1) return L(
                TEXT("Odpojil som starý kábel a nasadil klietku na zásoby. To priznám. V dielni je poistka. Najprv otoč stavidlo pri moste podľa štítku. Potom dones poistku ku mne."),
                TEXT("I disconnected the old cable and slung the supply cage myself. There’s a fuse at the workshop. Set the sluice by the bridge to the marked number, then bring me the fuse."));
            if (Choice==2) return L(
                TEXT("M / 12 je naša značka. Robil som raznicu na dočasný kolík. Na móle ostal dodací list pod debnou. Odnes ho, kým nezmokne. Povedz im, čo sme naozaj viezli."),
                TEXT("M / 12 is our shop mark. I made the stamp for a temporary stake. The slip is under a crate on the pier. Get it before it rains. Tell them what we really hauled."));
            return L(TEXT("Julo pri pohone. Šéf chcel jednu skúšobnú jazdu. Teraz sa ma pýtajú, kto dal stavať betónovú pätku."),
                TEXT("Julo at the drive. The boss asked for one test run. Now they’re asking who ordered concrete for a footing."));
        case Wt::Olga:
            if (Choice==1) return L(
                TEXT("Do každého valca napusti tri štvrte litra. Počkaj, kým sa na dne ukáže usadenina. Porovnaj stredný valec s oboma krajnými. Ktorá vzorka sa podobá na vodu z prameňa?"),
                TEXT("Fill each tube to three quarters of a litre and wait for the sediment to settle. Compare the centre tube with the outer ones. Which sample resembles the spring?"));
            if (Choice==2) return L(
                TEXT("Voda z okolia žltej podpery steká do tohto prameňa. Pri mohyle je pevná žula. Ak odoberieš vzorku a zameriaš oba severné terče, vieme navrhnúť obchádzku."),
                TEXT("The slope below the yellow trestle drains into this spring. There’s sound granite at the cairn. Sample the water and fix both northern vanes, and we can propose a diversion."));
            return L(TEXT("Koreňová, hydrológia. Do stredného valca vedie prameň. Jedna krajná hadica ide spod vrtu, druhá od žuly pri mohyle. Skús ich porovnať."),
                TEXT("Koreňová, hydrology. The middle tube draws from the spring. The others come from below the bore and from the cairn. Compare them."));
        default:return {};
    }
}

FString FPressroom::Coda(basin::Witness Person) const
{
    using Wt=basin::Witness;
    using E=basin::Ending;
    switch (R.verdict)
    {
        case E::Freeze:
            if (Person==Wt::Marta) return L(
                TEXT("Nadpis som prepísala na Hranica overená. Otec by si zasa pýtal pravítko. Nikdy nám nedovolil ťahať čiaru od oka, ani keď išlo len o riadok v zošite."),
                TEXT("I changed the heading to Boundary confirmed. Father would ask for a ruler again. He never let us draw a line by eye, even on a school page."));
            if (Person==Wt::Bohus) return L(
                TEXT("Ešte ma bolí plece z toho vreca. Mali sme ho rozdeliť na dve. Hore z neho upiekli päť chlebov a ten prvý mi dali do batoha na spiatočnú cestu."),
                TEXT("My shoulder still aches from that sack. We should have split it in two. They baked five loaves up there and put the first in my pack for the walk back."));
            if (Person==Wt::Julo) return L(
                TEXT("Nechal som ti tu posledný závit. Všimni si ten lesklý fľak. Lano sa opieralo o nesprávnu hranu. Mám celú zimu na to, aby som zistil odkedy."),
                TEXT("I kept the last coil for you. See the shiny spot? The rope ran against the wrong edge. I have all winter to find out for how long."));
            return L(TEXT("Vŕtačka je preč. Nechám tie tri valce vedľa seba do rána. Zajtra už uvidíme aj jemný prach."),
                TEXT("The drill is gone. I’ll leave the three tubes together overnight. Even the fine dust will show by morning."));
        case E::Relief:
            if (Person==Wt::Marta) return L(
                TEXT("Pre dodacie lístky som založila osobitnú obálku. Na jar nech nikto nemusí hádať, či sme viezli cement alebo lieky."),
                TEXT("I opened a separate envelope for the receipts. Come spring, nobody should have to guess whether we hauled cement or medicine."));
            if (Person==Wt::Bohus) return L(
                TEXT("Prvé okno zasvietilo hneď, druhé až o hodinu. Malý spal. Vrátili mi dolu dve kanvy a voskovku, čo ostala v debne."),
                TEXT("The first window lit up straight away, the second an hour later. The little one was asleep. They sent two cans back down and a crayon from the crate."));
            if (Person==Wt::Julo) return L(
                TEXT("Plomba má číslo dvadsaťštyri. Vážime každú debnu a do knihy zapisujem čas na oboch brehoch. Tentoraz sa nik nepomýli v tom, čo viselo na lane."),
                TEXT("Seal number twenty-four. We weigh every crate and I log the time at both ends. This time there’ll be no mistake about what hung from the rope."));
            return L(TEXT("Voda je dnes kalná aj bez vŕtania. Prídem znova ráno. Jeden čistý pohár na povolenie stavby nestačí."),
                TEXT("The water is cloudy today even without drilling. I’ll be back tomorrow. One clear glass won’t settle a building permit."));
        case E::Spur:
            if (Person==Wt::Marta) return L(
                TEXT("Do novej zložky som dala aj náčrt s prameňom. V tej starej ostáva červená čiara. Keby sa niekto zasa pýtal, prečo sme išli tak vysoko."),
                TEXT("I put the spring sketch in the new folder. The red line stays in the old one, in case anyone asks why we went so high."));
            if (Person==Wt::Bohus) return L(
                TEXT("Zmerali ste mi dlhšiu cestu. Včera som ju prešiel. Na žule ostanú po topánkach dve mokré škvrny, ale voda odtiaľ ide na druhú stranu."),
                TEXT("You gave me the longer route. I walked it yesterday. My boots left two wet marks on the granite, but the water drains the other way."));
            if (Person==Wt::Julo) return L(
                TEXT("Starý stĺpik som vytiahol aj s pätkou a položil vedľa jamy. Po raznicu sa vrátim na jar. Už ju nepotrebujem na ďalšiu kópiu."),
                TEXT("I lifted the post with its footing and laid it by the hole. I’ll fetch the stamp in spring. I have no use for a second copy."));
            return L(TEXT("Prvý kolík má číslo K 1. Na ďalší mi ostal len kúsok špagátu. Keď prídeš k mohyle, pozri sa, na ktorú stranu ho ťahá vietor."),
                TEXT("I called the first peg K 1. All I have for the next is a length of string. When you reach the cairn, see which way the wind pulls it."));
        case E::Inquiry:
            if (Person==Wt::Marta) return L(
                TEXT("Oba listy som previazala tou istou šnúrou. Nech si ich na pojednávaní rozložia vedľa seba. Kľúč od dozornej má teraz aj zástupca okresu."),
                TEXT("I tied both sheets with the same cord. Let them spread them side by side at the hearing. The district officer now holds a key to the watch office too."));
            if (Person==Wt::Bohus && R.answers[1]==2) return L(
                TEXT("Povedal som vám to do telefónu. Dnes som to zopakoval komisii. Čiaru som potiahol ja. Účet za pätku nechali na stole pri mojom mene."),
                TEXT("I told you on the phone and repeated it to the board. I drew that line. They left the footing bill beside my name."));
            if (Person==Wt::Bohus) return L(
                TEXT("Pýtali sa ma na tie dve rodiny. Potom predo mňa položili kópiu. Na jednej strane môj podpis a na druhej účet. Zimu budem mať dlhú."),
                TEXT("They asked about the two families. Then they laid out the copy. My signature on one side and the bill on the other. It will be a long winter."));
            if (Person==Wt::Julo) return L(
                TEXT("Vybrali z knihy tri strany na kontrolu. Ráno povezú hore zásoby. Zvyšok dňa bude klietka stáť, kým spíšem všetky jazdy."),
                TEXT("They took three pages from the log for review. Supplies go up in the morning. The cage will wait while I account for every crossing."));
            return L(TEXT("Odložila som aj pôvodné vzorky. Na dne už vidno druhú vrstvu. Tú z fotografií nik nevyčíta."),
                TEXT("I kept the original samples too. There’s a second layer on the bottom now. Nobody could have read that from the photographs."));
        default:return {};
    }
}

void FPressroom::Connection(float X,float Y,float Span,const FString& Header)
{
    Image(TEXT("Shade_Ink"),X-350,0,W-X+350,H,Thin(Deep,.99f),180);
    Image(TEXT("Shade_Ink"),X-206,0,W-X+206,H,Thin(Black,.81f),180);
    const float Radius=18;
    Loop(X+Radius,Y+13,Radius,Signal,2,26);
    Loop(X+Radius,Y+13,Radius*.38f,Signal,2,15);
    Stroke(X+38,Y+13,X+67,Y+13,Signal,2);
    Cap(X+84,Y+21,Signal,Header,Span-86);
    Stroke(X,Y+62,X+Span,Y+62,Thin(Muted,.57f),1.2f);
}

void FPressroom::Reply(int I,float X,float Y,float Span,const FString& Text,bool Enabled)
{
    const bool Chosen=G.pick==I;
    const auto Colour=Chosen?Signal:Enabled?Light:Muted;
    if (Chosen)
    {
        Stroke(X+4,Y-22,X+16,Y-11,Signal,3);
        Stroke(X+4,Y,X+16,Y-11,Signal,3);
    }
    else if (!Enabled) Stroke(X+6,Y-11,X+19,Y-11,Muted,2);
    else Rect(X+10,Y-14,6,6,Thin(Light,.64f));
    Word(Chosen?Heavy:Sans,Em(29),X+39,Y,Colour,Text,Left,Span-42,0,true);
    Hit(X-5,Y-39,Span+10,52,Action::Use,I);
}

void FPressroom::Switchboard()
{
    using namespace basin;
    const bool Drive=G.page==Page::Drive;
    const float Span=FMath::Min(591.f,CX-82.f),X=W-Span-74,Y=CY-325;
    Connection(X,Y,Span,Drive?L(TEXT("Nákladná lanovka"),TEXT("Freight cableway")):
        L(TEXT("Poľná sieť"),TEXT("Field network")));
    const auto TitleText=Drive?(G.atEast?L(TEXT("Východná stanica"),TEXT("East terminal")):
        L(TEXT("Západná stanica"),TEXT("West terminal"))):R.at.x>0?
        L(TEXT("Dozorná 03"),TEXT("Watch office 03")):L(TEXT("Chata pri plese"),TEXT("Lakeside lodge"));
    Word(Strong,Em(45),X,Y+134,Light,TitleText,Left,Span);
    if (Drive)
    {
        const auto Description=R.power()?(G.atEast==R.has(Fact::CarEast)?
            L(TEXT("Klietka je pripravená pri nástupišti."),TEXT("The cage is waiting at the platform.")):
            L(TEXT("Najprv privoláš prázdnu klietku."),TEXT("Call the empty cage before boarding."))):
            R.current()?L(TEXT("Pohon stojí. Prívod vody aj poistka musia byť v poriadku."),
                          TEXT("Drive stopped. Check the water supply and fuse.")):
            L(TEXT("Komisia nariadila odstávku."),TEXT("The board has suspended service."));
        Lines(Sans,Em(28),X,Y+171,Span,119,Muted,Description,1.18f,Left,true);
        Reply(0,X,Y+341,Span,L(TEXT("Spojiť s mechanikom"),TEXT("Call the mechanic")));
        Reply(1,X,Y+407,Span,R.has(Fact::Motor)?L(TEXT("Skúška dokončená"),TEXT("Drive tested")):
            L(TEXT("Založiť poistku a spustiť pohon"),TEXT("Fit the fuse and start up")),!R.has(Fact::Motor)&&R.current());
        Reply(2,X,Y+473,Span,G.atEast?L(TEXT("Na západnú stanicu"),TEXT("Cross to the west")):
            L(TEXT("Na východnú stanicu"),TEXT("Cross to the east")),R.power());
        Reply(3,X,Y+539,Span,L(TEXT("Odísť"),TEXT("Leave")));
    }
    else
    {
        Lines(Sans,Em(28),X,Y+171,Span,119,Muted,!R.current()?
            L(TEXT("V denníku je uložená odpoveď komisie."),TEXT("The board’s reply is on file.")):
            R.has(Fact::Original)?L(TEXT("Môžeš podať hlásenie alebo doplniť dôkazy."),
                                 TEXT("File your report now or gather more evidence.")):
            L(TEXT("Spojenie s komisiou vyžaduje pôvodnú raznicu."),TEXT("Find the original stamp before calling the board.")),
            1.18f,Left,true);
        Reply(0,X,Y+341,Span,R.current()?L(TEXT("Podať hlásenie"),TEXT("File a report")):
            L(TEXT("Prečítať rozhodnutie"),TEXT("Read the verdict")),R.has(Fact::Original));
        Reply(1,X,Y+407,Span,L(TEXT("Archív    /    Marta Šoltésová"),TEXT("Archive    /    Marta Šoltésová")));
        Reply(2,X,Y+473,Span,L(TEXT("Stavba    /    Bohuš Žitný"),TEXT("Foreman    /    Bohuš Žitný")));
        Reply(3,X,Y+539,Span,L(TEXT("Položiť slúchadlo"),TEXT("Hang up")));
    }
    Hint(X,Y+634,TEXT("E"),L(TEXT("Potvrdiť"),TEXT("Select")),Light,Span*.55f);
    Hint(X+Span*.59f,Y+634,TEXT("ESC"),L(TEXT("Späť"),TEXT("Back")),Light,Span*.4f);
    Hit(X+Span*.55f,Y+596,Span*.45f,65,Action::Back);
}

void FPressroom::Voice()
{
    using Wt=basin::Witness;
    const auto Person=G.person;
    const float Span=FMath::Min(632.f,CX-66.f),X=W-Span-69,Y=CY-328;
    const auto Channel=Person==Wt::Marta?L(TEXT("01   Archív"),TEXT("01   Archive")):
        Person==Wt::Bohus?L(TEXT("02   Vedúci stavby"),TEXT("02   Site foreman")):
        Person==Wt::Julo?L(TEXT("03   Mechanik"),TEXT("03   Mechanic")):
            L(TEXT("04   Hydrológia"),TEXT("04   Hydrology"));
    Connection(X,Y,Span,Channel);
    Word(Strong,Em(43),X,Y+135,Light,Owner(Person),Left,Span);
    const int Answer=G.response?R.answers[std::size_t(Person)]:0;
    const bool After=G.afterCall();
    Lines(Body,Em(29),X,Y+178,Span,263,Light,After?Coda(Person):Quote(Person,Answer),1.22f,Left,true);
    if (!G.response)
    {
        const auto Query=[&](bool Second)
        {
            if (Person==Wt::Marta) return Second?
                L(TEXT("Ostala niekde kópia povolenia?"),TEXT("Is there a second permit copy?")):
                L(TEXT("Ako spoznám pôvodnú raznicu?"),TEXT("How do I recognise the first stamp?"));
            if (Person==Wt::Bohus) return Second?
                L(TEXT("Kto posunul červenú čiaru?"),TEXT("Who moved the red line?")):
                L(TEXT("Kto potrebuje poslednú jazdu?"),TEXT("Who needs one last crossing?"));
            if (Person==Wt::Julo) return Second?
                L(TEXT("Čo znamená značka M / 12?"),TEXT("What does M / 12 stand for?")):
                L(TEXT("Kto spustil skúšobnú jazdu?"),TEXT("Who ran that test?"));
            return Second?
                L(TEXT("Kadiaľ by viedla iná trasa?"),TEXT("Where could we reroute the line?")):
                L(TEXT("Ako získam spoľahlivú vzorku?"),TEXT("How do I take a clean sample?"));
        };
        Reply(0,X,Y+488,Span,Query(false));
        Reply(1,X,Y+555,Span,Query(true));
    }
    else
    {
        Stroke(X,Y+466,X+Span,Y+466,Thin(Muted,.58f));
        Cap(X,Y+518,Signal,After?L(TEXT("Po rozhodnutí"),TEXT("After the ruling")):
            L(TEXT("Prepísané do zápisníka"),TEXT("Filed in your notes")),Span);
        Hit(X,Y+463,Span,118);
    }
    Hint(X,Y+641,TEXT("E"),G.response?L(TEXT("Ďalej"),TEXT("Next")):
        L(TEXT("Opýtať sa"),TEXT("Ask")),Light,Span*.55f);
    Hint(X+Span*.59f,Y+641,TEXT("ESC"),L(TEXT("Späť"),TEXT("Back")),Light,Span*.4f);
    Hit(X,Y+597,Span*.49f,66);
    Hit(X+Span*.55f,Y+597,Span*.45f,66,Action::Back);
}

void FPressroom::Gauge()
{
    const float Span=FMath::Min(505.f,CX-113.f),X=FMath::Max(52.f,CX-710.f),Y=CY-305;
    const float Depth=X+Span;
    Image(TEXT("Shade_Ink"),0,0,Depth*1.68f,H,Thin(Deep,.99f));
    Image(TEXT("Shade_Ink"),0,0,Depth*1.27f,H,Thin(Black,.78f));
    Cap(X,Y+17,Signal,L(TEXT("Južný most   /   turbína"),TEXT("South bridge   /   turbine")),Span);
    Word(Strong,Em(49),X,Y+106,Light,L(TEXT("Stavidlo"),TEXT("Sluice gate")),Left,Span);
    const auto TaskLine=L(TEXT("Nastav prietok podľa štítku. Keď sa ručička ustáli na správnom čísle, otvor prítok."),
          TEXT("Match the flow to the tag. When the needle reaches the correct number, open the intake."));
    Lines(Sans,Em(29),X,Y+157,Span,151,Light,TaskLine,1.18f,Left,true);
    const int Now=G.gaugeTick(),Desired=G.desiredTick();
    Cap(X,Y+350,Muted,L(TEXT("Ručička"),TEXT("Needle")),Span*.42f);
    Cap(X+Span*.56f,Y+350,Muted,L(TEXT("Štítok"),TEXT("Tag")),Span*.42f);
    Word(Mono,Em(54),X,Y+422,Now==Desired?Signal:Light,FString::Printf(TEXT("%02d"),Now));
    Word(Mono,Em(54),X+Span*.56f,Y+422,Signal,FString::Printf(TEXT("%02d"),Desired));
    if (Now==Desired) Tick(X+Span*.34f,Y+398,33,Signal,true);
    Stroke(X,Y+457,X+Span,Y+457,Thin(Muted,.59f));
    Hint(X,Y+513,TEXT("A"),L(TEXT("Doľava"),TEXT("Turn left")),Light,Span*.46f);
    Hint(X+Span*.56f,Y+513,TEXT("D"),L(TEXT("Doprava"),TEXT("Turn right")),Light,Span*.44f);
    Hit(X-5,Y+469,Span*.46f,61,Action::Left);
    Hit(X+Span*.51f,Y+469,Span*.49f,61,Action::Right);
    Hint(X,Y+592,TEXT("E"),L(TEXT("Otvoriť"),TEXT("Open")),Light,Span*.46f);
    Hint(X+Span*.56f,Y+592,TEXT("ESC"),L(TEXT("Odísť"),TEXT("Leave")),Light,Span*.44f);
    Hit(X-5,Y+546,Span*.46f,62);
    Hit(X+Span*.51f,Y+546,Span*.49f,62,Action::Back);
}
}

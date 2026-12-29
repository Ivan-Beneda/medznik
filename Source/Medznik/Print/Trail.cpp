#include "Print/Folio.h"
#include "Fieldwork.h"

namespace SurveyPrint
{
FString FPressroom::Beacon(basin::Beacon SignalType) const
{
    switch (SignalType)
    {
        case basin::Beacon::Signal:return L(TEXT("Oranžový signál"),TEXT("Orange signal"));
        case basin::Beacon::Drive:return L(TEXT("Modrý pohon"),TEXT("Blue winch"));
        case basin::Beacon::Trestle:return L(TEXT("Žltá podpera"),TEXT("Yellow trestle"));
        case basin::Beacon::Cairn:return L(TEXT("Biela mohyla"),TEXT("White cairn"));
    }
    return {};
}

FString FPressroom::Direction(basin::Point Place) const
{
    const auto Difference=Place-R.at;
    return FString::Printf(TEXT("%03d°  /  %d m"),FMath::RoundToInt32(Difference.bearing())%360,
        FMath::RoundToInt32(Difference.length()));
}

FString FPressroom::Task(bool Expanded) const
{
    using namespace basin;
    const auto GoalNow=R.goal();
    FString Text;
    Point Destination{};
    int Suggested=-1;
    switch (GoalNow)
    {
        case Goal::Desk:
            if (R.has(Fact::Door))
            {
                Text=L(TEXT("Vezmi kufor zo stola pri okne."),TEXT("Pick up the case on the desk by the window."));
                Destination=info(Stop::Case).at;
            }
            else
            {
                Text=L(TEXT("Vchod do červenej chaty je zo strany plesa."),TEXT("The red-roofed lodge faces the lake."));
                Destination=info(Stop::Entrance).at;
            }
            break;
        case Goal::FirstSight: case Goal::SecondSight: case Goal::ThirdSight:
        {
            const auto& Entries=R.book.rows[std::size_t(R.target())];
            int First=-1,Other=-1;
            for (int I=0;I<3;++I)
            {
                if (Entries[I].valid()) continue;
                if (First<0) First=I;
                else Other=I;
            }
            if (First<0) First=0;
            Suggested=First;
            Destination=stations[std::size_t(First)];
            if (GoalNow==Goal::FirstSight)
                Text=L(TEXT("Začni na bode A na západnom brehu."),TEXT("Start at A on the west shore."));
            else
            {
                Text=FString(L(TEXT("Rovnaký terč zameraj z "),TEXT("Sight the same vane from ")))+FString::Chr(TCHAR('A'+First));
                if (Other>=0)
                {
                    Text+=FString(L(TEXT(" alebo "),TEXT(" or ")))+FString::Chr(TCHAR('A'+Other));
                    if ((stations[std::size_t(Other)]-R.at).length()+18.<(Destination-R.at).length())
                    {
                        Suggested=Other;
                        Destination=stations[std::size_t(Other)];
                    }
                }
                Text+=TEXT(".");
            }
            if (Expanded) Text+=TEXT("  ")+Beacon(R.target())+TEXT(".");
            break;
        }
        case Goal::FindStone:
            Text=L(TEXT("Nájdi pôvodný medzník pod plochým kameňom."),
                   TEXT("Look beneath a flat rock for the original marker."));
            Destination=R.search();
            break;
        case Goal::CallIn:
            Destination=info(Stop::Phone).at;
            if (R.has(Fact::CarbonCopy) && R.power() &&
                (R.at-info(Stop::Archive).at).sq()<(R.at-Destination).sq())
            {
                Text=L(TEXT("Zavolaj z archívu alebo z chaty."),TEXT("File your report from the archive or lodge."));
                Destination=info(Stop::Archive).at;
            }
            else Text=L(TEXT("Odovzdaj hlásenie telefónom v chate."),TEXT("File your report by phone at the lodge."));
            break;
        case Goal::Complete:
            Destination=info(R.postscript()).approach;
            if (R.verdict==Ending::Freeze)
                Text=L(TEXT("Pri západnom navijaku ostalo lano."),TEXT("Look for the rope at the west winch."));
            if (R.verdict==Ending::Relief)
                Text=L(TEXT("Pri východnej stanici sú debny."),TEXT("Check the crates at the east terminal."));
            if (R.verdict==Ending::Spur)
                Text=L(TEXT("Pri bielej mohyle stojí nový kolík."),TEXT("A new peg stands by the white cairn."));
            if (R.verdict==Ending::Inquiry)
                Text=L(TEXT("V dozornej visí rozhodnutie komisie."),TEXT("The ruling is posted at the watch office."));
            break;
    }
    if (Expanded)
    {
        Text+=TEXT("\n");
        if (Suggested>=0) Text+=FString::Chr(TCHAR('A'+Suggested))+TEXT("    ");
        Text+=Direction(Destination);
    }
    return Text;
}
FString FPressroom::Finding(basin::Stop Place) const
{
    using namespace basin;
    if (!R.current() && R.postscript()==Place)
    {
        if (Place==Stop::Motor) return L(TEXT("Skontrolovať odstávku"),TEXT("Check the closure notice"));
        if (Place==Stop::East) return L(TEXT("Prevziať dodací lístok"),TEXT("Read the receipt"));
        if (Place==Stop::Cairn) return L(TEXT("Pozrieť nový bod K 1"),TEXT("Inspect the new peg K 1"));
        if (Place==Stop::Archive) return L(TEXT("Prečítať výpis komisie"),TEXT("Read the board notice"));
    }
    switch (Place)
    {
        case Stop::Entrance:return L(TEXT("Odsunúť dvere"),TEXT("Slide open the door"));
        case Stop::Case:return R.has(Fact::Case)?L(TEXT("Prečítať pokyn"),TEXT("Read field order")):
            L(TEXT("Prevziať meračský kufor"),TEXT("Collect survey case"));
        case Stop::Tracks:return R.has(Fact::Heel)?L(TEXT("Prezrieť stopu"),TEXT("Examine the boot print")):
            L(TEXT("Obkresliť stopu"),TEXT("Trace the boot print"));
        case Stop::Phone:return L(TEXT("Zdvihnúť slúchadlo"),TEXT("Pick up the receiver"));
        case Stop::Stove:return L(TEXT("Priložiť do pece"),TEXT("Stoke the stove"));
        case Stop::Store:return L(TEXT("Otvoriť dielňu"),TEXT("Check the workshop"));
        case Stop::A:case Stop::B:case Stop::C:
            return FString(L(TEXT("Postaviť teodolit na "),TEXT("Mount instrument at ")))+FString::Chr(TCHAR('A'+tripod(Place)));
        case Stop::Valve:return L(TEXT("Skontrolovať prítok"),TEXT("Inspect the intake"));
        case Stop::Motor:return L(TEXT("Západná stanica"),TEXT("West terminal"));
        case Stop::East:return L(TEXT("Východná stanica"),TEXT("East terminal"));
        case Stop::Pump:return L(TEXT("Odberné miesto"),TEXT("Sampling point"));
        case Stop::Stone:return R.has(Fact::Original)?L(TEXT("Prezrieť starú raznicu"),TEXT("Examine the old stamp")):
            L(TEXT("Nadvihnúť plochý kameň"),TEXT("Lift the flat rock"));
        case Stop::Stake:return R.verdict==Ending::Spur?
            L(TEXT("Prezrieť vytiahnutý stĺpik"),TEXT("Inspect the uprooted post")):
            L(TEXT("Preskúmať nový stĺpik"),TEXT("Inspect the new post"));
        case Stop::Archive:return R.has(Fact::CarbonCopy) && R.power()?
            L(TEXT("Zdvihnúť slúchadlo"),TEXT("Pick up the receiver")):
            L(TEXT("Otvoriť spis v archíve"),TEXT("Open the survey file"));
        case Stop::Blind:return L(TEXT("Prehľadať pozorovateľňu"),TEXT("Search the hide"));
        case Stop::Cairn:return L(TEXT("Prečítať odkaz pod mohylou"),TEXT("Read the cairn note"));
        case Stop::Lens:return L(TEXT("Skontrolovať skrinku"),TEXT("Inspect the locker"));
        case Stop::Slip:return L(TEXT("Prečítať dodací list"),TEXT("Read the dispatch slip"));
        default:return {};
    }
}
FString FPressroom::AlertText() const
{
    using namespace basin;
    switch (G.notice)
    {
        case Alert::Outside:return L(TEXT("Koniec vymeranej doliny"),TEXT("Edge of the surveyed valley"));
        case Alert::Fall:
            if (R.at.x>59 && R.at.x<113 && R.at.y>-18 && R.at.y<45)
                return L(TEXT("Nad brehom je sedlo. Na mape hľadaj čiarkovaný chodník."),
                    TEXT("A saddle crosses this bank. Look for a dashed trail on the map."));
            return L(TEXT("Príliš prudký svah. Skús chodník."),TEXT("Too steep. Try the trail."));
        case Alert::Wet:return R.at.y>94?
            L(TEXT("Potok prekročíš pri stavidle."),TEXT("Cross the stream near the sluice.")):
            L(TEXT("Drž sa brehu. Chodníky vedú okolo plesa."),TEXT("Stay on shore. Trails circle the lake."));
        case Alert::Blocked:return !R.has(Fact::Door)?
            L(TEXT("Obíď chatu k lampe pri zelených dverách."),TEXT("Walk around to the lamp by the green door.")):
            L(TEXT("Prekážka. Ustúp bokom."),TEXT("Obstacle. Step sideways."));
        case Alert::Key:return Pad?L(TEXT("Dvere otvoríš tlačidlom A"),TEXT("Press A to open the door")):
            L(TEXT("Dvere otvoríš klávesom E"),TEXT("Press E to open the door"));
        case Alert::DoorOpen:return L(TEXT("Kufor leží pri okne vpravo."),TEXT("The case is by the window on the right."));
        case Alert::MissingCase:return !R.has(Fact::Door)?
            L(TEXT("Najprv otvor zelené dvere pri lampe."),TEXT("Open the green door by the lamp first.")):
            L(TEXT("Vezmi zelený kufor zo stola pri okne."),TEXT("Take the green case from the window desk."));
        case Alert::NeedStation:return L(TEXT("Smer sa zapisuje iba z bodov A, B a C."),TEXT("Record bearings only from A, B or C."));
        case Alert::NeedZoom:return Pad?L(TEXT("Priblíž tlačidlom RB."),TEXT("Zoom with RB.")):
            L(TEXT("Priblíž kolieskom alebo klávesom +."),TEXT("Zoom in with the wheel or +."));
        case Alert::Miss:return L(TEXT("V zámere chýba terč"),TEXT("No vane in sight"));
        case Alert::Skim:return L(TEXT("Zacieľ bližšie k stredu terča"),TEXT("Aim closer to the centre of the vane"));
        case Alert::Reading:return L(TEXT("Smer zapísaný"),TEXT("Bearing recorded"));
        case Alert::Replaced:return L(TEXT("Meranie opravené"),TEXT("Reading revised"));
        case Alert::Crossed:return L(TEXT("Priesečník na mape"),TEXT("Intersection plotted"));
        case Alert::Sighted:return R.has(Fact::Amber)?
            L(TEXT("Oba kamzíky. Jantárový filter získaný."),TEXT("Both chamois logged. Amber filter unlocked.")):
            L(TEXT("Kamzík zapísaný"),TEXT("Chamois sighting recorded"));
        case Alert::NoSample:return L(TEXT("Nie je uložená žiadna výprava."),TEXT("No expedition saved yet."));
        case Alert::NoPower:return L(TEXT("Najprv spusti pohon"),TEXT("Start the drive first"));
        case Alert::NeedTools:return L(TEXT("Vezmi náradie z dielne pri chate."),TEXT("Collect tools from the workshop beside the lodge."));
        case Alert::NeedValve:return L(TEXT("Otvor prítok pri južnom moste."),TEXT("Open the intake by the south bridge."));
        case Alert::LampOn:return L(TEXT("Svietidlo zapnuté"),TEXT("Lamp on"));
        case Alert::LampOff:return L(TEXT("Svietidlo vypnuté"),TEXT("Lamp off"));
        case Alert::ResetView:return L(TEXT("Vodorovný zámer"),TEXT("Level sight"));
        case Alert::MarkFound:return L(TEXT("Pôvodný medzník 24. Hlásenie môžeš podať v chate."),
            TEXT("Original marker 24. You can now file a report at the lodge."));
        case Alert::Rubbing:return R.matchingHeel()?
            L(TEXT("Rovnaký odlomený podpätok ako v chate."),TEXT("The same broken heel as at the lodge.")):
            L(TEXT("Odtlačok novej raznice je v denníku."),TEXT("The new stamp is in the field notes."));
        case Alert::GaugeOff:return L(TEXT("Značky ešte nesedia"),TEXT("The marks do not align yet"));
        case Alert::LookBack:return L(TEXT("Otoč raznicu a prečítaj dátum."),TEXT("Turn the stamp over to read the date."));
        case Alert::AwaitProof:
            if (G.page==Page::Title) return L(TEXT("Zimný premer sa otvorí po prvom hlásení."),
                TEXT("Finish one report to unlock the winter survey."));
            if (G.page==Page::Switchboard) return L(TEXT("Chýba pôvodná raznica 24."),TEXT("Find the original stamp 24 first."));
            return L(TEXT("K tomuto návrhu chýbajú podklady."),TEXT("More evidence needed for this proposal."));
        case Alert::Unsaved:return L(TEXT("Zápis zlyhal. Skontroluj miesto a priečinok hry."),
            TEXT("Saving failed. Check free space and the save folder."));
        case Alert::Filed:return L(TEXT("O trase je už rozhodnuté."),TEXT("The route has already been decided."));
        case Alert::Reached:return L(TEXT("Klietka je v stanici"),TEXT("Cage docked"));
        case Alert::Already:return L(TEXT("Pohon už prešiel skúškou."),TEXT("Drive already tested."));
        case Alert::Help:return Pad?L(TEXT("View  mapa    D ^  zápisník    D >  výstroj"),TEXT("View  map    D ^  notes    D >  kit")):
            L(TEXT("Mapa M    Zápisník J    Výstroj I"),TEXT("Map M    Field notes J    Equipment I"));
        default:return {};
    }
}

void FPressroom::Trail()
{
    using namespace basin;
    if (G.captionLeft>0 && O.subtitles)
    {
        const auto Caption=[&]()
        {
            switch (G.caption)
            {
            case Effect::Door:return L(TEXT("[ Posun dverí ]"),TEXT("[ Door slides ]"));
            case Effect::Bird:return L(TEXT("[ Vtáčí hlas ]"),TEXT("[ Bird calls ]"));
            case Effect::Chamois:return L(TEXT("[ Písknutie kamzíka ]"),TEXT("[ Chamois whistles ]"));
            case Effect::Lock:return L(TEXT("[ Západka klietky ]"),TEXT("[ Cage latch clicks ]"));
            case Effect::Gear:return L(TEXT("[ Chod kladky ]"),TEXT("[ Pulley turning ]"));
            case Effect::Relay:return L(TEXT("[ Zopnutie relé ]"),TEXT("[ Relay engages ]"));
            default:return TEXT("");
            }
        };
        const float VoiceY=G.page==Page::Ride?H-185:H-42;
        Glow(136,VoiceY-9,941,207,.91f);
        Word(Sans,Em(24),51,VoiceY,Light,Caption(),Left,314,0,true);
    }
    if (G.page==Page::Ride)
    {
        const float Progress=FMath::Clamp(float(G.transit()/Expedition::TravelSeconds),0.f,1.f);
        Image(TEXT("Corner_Ink"),0,H-333,916,333,Thin(Black,.87f),0,0,1,1,-1);
        const auto Where=G.transit()<0?L(TEXT("Čakanie na prázdnu klietku"),TEXT("Calling the empty cage")):
            G.toEast()?L(TEXT("Na východnú stanicu"),TEXT("To the east terminal")):
            L(TEXT("Na západnú stanicu"),TEXT("To the west terminal"));
        Word(Heavy,Em(30),53,H-103,Light,Where,Left,490,0,true);
        Stroke(53,H-82,445,H-82,Thin(Light,.6f),2);
        Stroke(53,H-82,53+392*Progress,H-82,Signal,4);
        Hint(53,H-42,TEXT("E"),L(TEXT("Dokončiť jazdu"),TEXT("Finish crossing")),Light,420);
        if (G.transit()>=3.2 && G.transit()<11.)
        {
            Glow(W-128,H-51,788,199,.88f);
            Hint(W-325,H-42,Pad?TEXT("RS"):L(TEXT("Myš"),TEXT("Mouse")),
                L(TEXT("Rozhliadnuť sa"),TEXT("Look around")),Light,285);
        }
        return;
    }
    const auto Place=G.stop();
    const bool Expanded=G.help;
    const bool Memo=Expanded || (O.guide>0 && G.memoLeft()>0);
    if (Memo)
    {
        Image(TEXT("Corner_Ink"),0,0,1017,Expanded?417:338,Thin(Black,High?.94f:.78f));
        const auto Aim=Task(Expanded);
        const float Depth=Lines(Heavy,Em(30),51,42,583,154,Light,Aim,1.12f,Left,true);
        const float Tail=80+Depth;
        if (!R.has(Fact::Case))
            Hint(52,Tail,TEXT("WASD"),Pad?L(TEXT("Chôdza     RS   Pohľad"),TEXT("Walk     RS   Look")):
                L(TEXT("Chôdza     Myš   Rozhliadnuť sa"),TEXT("Move     Mouse   Look around")),Muted,555);
        else if (Expanded && R.goal()==Goal::FindStone && R.at.y>19 && R.at.x>15)
            Hint(52,Tail,TEXT("M"),L(TEXT("Od B cez sedlo alebo popri prameni."),TEXT("From B, cross the saddle or pass the spring.")),Light,556);
        else if (Expanded && R.goal()==Goal::CallIn && R.at.x>22 && !R.has(Fact::CarbonCopy))
            Hint(52,Tail,TEXT("M"),L(TEXT("K chate cez C alebo po južnom brehu."),TEXT("Return via C or along the south shore.")),Light,556);
        else Hint(52,Tail,TEXT("M"),Pad?L(TEXT("Mapa     D ^   Zápisník     D >   Výstroj"),TEXT("Map     D ^   Notes     D >   Field kit")):
            L(TEXT("Mapa     J   Zápisník     I   Výstroj"),TEXT("Map     J   Field notes     I   Equipment")),Muted,555);
        if (Expanded)
        {
            // Moving five-degree marks on a short vernier. These show the
            // observer's bearing only. There is no arrow to an objective.
            const float Hub=W-182;
            Image(TEXT("Corner_Ink"),W-711,0,711,G.pinned?429:296,Thin(Black,High?.96f:.85f),0,1,0,-1,1);
            const int Mark=FMath::FloorToInt32(R.aim.bearing/5.);
            for (int TickIndex=Mark-7;TickIndex<=Mark+7;++TickIndex)
            {
                const float Offset=float(TickIndex*5-R.aim.bearing)*4.1f;
                const float Alpha=FMath::Clamp((129.f-FMath::Abs(Offset))/39.f,0.f,1.f);
                if (Alpha<=0) continue;
                const int DegreeMark=(TickIndex*5+360)%360;
                const float Length=DegreeMark%30==0?18.f:DegreeMark%10==0?11.f:5.f;
                Stroke(Hub+Offset,49-Length,Hub+Offset,49,Thin(Light,.93f*Alpha),1.6f);
            }
            Stroke(Hub-119,52,Hub+119,52,Thin(Light,.67f),1.3f);
            Stroke(Hub,34,Hub,61,Signal,3.f);
            Word(Mono,Em(29),Hub,95,Signal,FString::Printf(TEXT("%03d°"),
                FMath::RoundToInt32(R.aim.bearing)%360),Centre,0,1.4f,true);
            if (G.pinned)
            {
                Word(Sans,Em(21),Hub,133,Light,L(TEXT("Moja značka"),TEXT("My pin")),Centre,238,0,true);
                if ((G.pin-R.at).length()<2.3)
                    Word(Sans,Em(24),Hub,165,Signal,L(TEXT("Na mieste"),TEXT("Arrived")),Centre,238,0,true);
                else Word(Mono,Em(24),Hub,165,Light,Direction(G.pin),Centre,253,0,true);
            }
        }
    }
    if (Place!=Stop::None)
    {
        const auto Label=Finding(Place);
        const float Size=Em(31);
        const float Span=FMath::Min(660.f,WidthOf(Heavy,Size,Label));
        const float X=CX-Span*.5f-26.f,Y=H-78;
        Glow(CX,Y-10,(Span+182)*2.1f,198,.96f);
        Word(Mono,Size,X,Y,Signal,Pad?TEXT("A"):TEXT("E"),Left,0,0,true);
        Stroke(X+34,Y-26,X+34,Y+4,Signal,2);
        Word(Heavy,Size,X+55,Y,Light,Label,Left,660,0,true);
    }
    else if (Memo && G.notice==Alert::None)
    {
        Glow(W-144,H-50,746,227,.84f);
        Hint(W-285,H-47,TEXT("H"),G.help?L(TEXT("Skryť pomôcku"),TEXT("Hide bearings")):
            L(TEXT("Pomôcka"),TEXT("Field hint")),Light,244);
    }
}

void FPressroom::Notice()
{
    const FString Phrase=AlertText();
    if (Phrase.IsEmpty()) return;
    const bool Meter=G.page==Sheet::Scope;
    const bool Walking=G.page==Sheet::Walk;
    const float Y=Meter?91.f:Walking?H-156:G.page==Sheet::Title?H-29:77.f;
    const float Size=Em(28);
    const float Span=FMath::Min(W-106,WidthOf(Heavy,Size,Phrase));
    Glow(CX,Y-9,(Span+98)*2.16f,136,.95f);
    Word(Heavy,Size,CX,Y,Signal,Phrase,Centre,W-106,0,true);
}

void FPressroom::Inspection()
{
    const float X=CX+46,Y=CY-279,Span=FMath::Min(518.f,CX-93);
    Image(TEXT("Shade_Ink"),CX-272,0,CX+272,H,Thin(Deep,.96f),180);
    Image(TEXT("Shade_Ink"),CX-114,0,CX+114,H,Thin(Black,.71f),180);
    Cap(X,Y+17,Signal,L(TEXT("Medzník 24   /   raznica"),TEXT("Marker 24   /   stamp")),Span);
    const bool Back=FMath::Abs(basin::delta(180,G.turnAngle()))<=31.;
    const auto Heading=Back?(G.isSeal()?L(TEXT("Október 1978"),TEXT("October 1978")):
        L(TEXT("Jún 1954"),TEXT("June 1954"))):L(TEXT("Čo je na rube?"),TEXT("On the reverse"));
    Word(Strong,Em(50),X,Y+100,Light,Heading,Left,Span,0,true);
    const auto Story=Back?(G.isSeal()?
        L(TEXT("Zinkový odliatok nesie značku M / 12 z dielne. Stratený medzník je o generáciu starší."),
          TEXT("The zinc casting carries workshop mark M / 12. The missing stone is a generation older.")):
        L(TEXT("Mosadzná raznica K / 07 sedí so starým náčrtom. Tu sa končila povolená trasa."),
          TEXT("Brass stamp K / 07 matches the early field sketch. This is where the permitted route ended."))):
        L(TEXT("Otoč raznicu o pol obrátky. Odpíš mesiac, rok a značku dielne."),
          TEXT("Turn the stamp through half a revolution. Read the month, year and maker’s mark."));
    Lines(Sans,Em(30),X,Y+144,Span,203,Light,Story,1.22f,Left,true);
    Accent(X,Y+375,Span,Thin(Light,.63f));
    Word(Mono,Em(22),X,Y+426,Signal,Pad?L(TEXT("<   Vľavo"),TEXT("<   Left")):L(TEXT("A   Vľavo"),TEXT("A   Left")),Left,Span*.39f,0,true);
    Word(Mono,Em(22),X+Span*.5f,Y+426,Light,FString::Printf(TEXT("%03d°"),FMath::RoundToInt32(G.turnAngle())),Centre,0,0,true);
    Word(Mono,Em(22),X+Span,Y+426,Signal,Pad?L(TEXT("Vpravo   >"),TEXT("Right   >")):L(TEXT("Vpravo   D"),TEXT("Right   D")),Right,Span*.39f,0,true);
    Hit(X,Y+390,Span*.49f,56,Action::Left);
    Hit(X+Span*.51f,Y+390,Span*.49f,56,Action::Right);
    Hint(X,Y+493,TEXT("E"),L(TEXT("Obkresliť raznicu"),TEXT("Take a rubbing")),G.canRead()?Light:Muted,Span);
    Hit(X,Y+455,Span,51);
    Hint(X,Y+552,TEXT("ESC"),L(TEXT("Vrátiť bez zápisu"),TEXT("Put it back")),Muted,Span);
    Hit(X,Y+512,Span,54,Action::Back);
}
}

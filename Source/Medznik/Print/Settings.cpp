#include "Print/Folio.h"

namespace SurveyPrint
{
void FPressroom::Binder()
{
    Rect(0,0,W,H,Thin(Black,.71f));
    Image(TEXT("Binder_Ink"),CX-570,CY-426,1140,852);
    if (High)
    {
        Rect(CX-541,CY-398,492,796,Thin(Note,.87f));
        Rect(CX+49,CY-398,492,796,Thin(Note,.87f));
    }
}

void FPressroom::Settings()
{
    Binder();
    const float LeftX=CX-512,RightX=CX+61,Span=451;
    Cap(LeftX,CY-343,Red,L(TEXT("01   Terén a obraz"),TEXT("01   Field and display")),Span);
    Cap(RightX,CY-343,Red,L(TEXT("02   Zvuk a ovládanie"),TEXT("02   Sound and controls")),Span);
    Accent(LeftX,CY-322,Span,Ink);
    Accent(RightX,CY-322,Span,Ink);
    const auto Toggle=[&](bool Enabled)
    {
        return Enabled?L(TEXT("Zap."),TEXT("On")):L(TEXT("Vyp."),TEXT("Off"));
    };
    const auto Hold=[&](bool Latch)
    {
        return Latch?L(TEXT("Prepínať"),TEXT("Toggle")):L(TEXT("Držať"),TEXT("Hold"));
    };
    const auto Percent=[](int N){return FString::FromInt(N)+TEXT(" %");};
    const auto Choice=[&](int Index)->FString
    {
        switch (Index)
        {
            case 0:return L(TEXT("Slovenčina"),TEXT("English"));
            case 1:return O.guide==0?L(TEXT("Bez rád"),TEXT("Minimal")):
                O.guide==1?L(TEXT("Poznámky"),TEXT("Field notes")):L(TEXT("Číselné"),TEXT("Bearings"));
            case 2:return FString::FromInt(O.sensitivity)+TEXT(" / 12");
            case 3:return FString::FromInt(O.fov)+TEXT("°");
            case 4:return O.quality==0?L(TEXT("Nízka"),TEXT("Low")):
                O.quality==1?L(TEXT("Stredná"),TEXT("Medium")):
                O.quality==2?L(TEXT("Vysoká"),TEXT("High")):L(TEXT("Najvyššia"),TEXT("Very high"));
            case 5:return Percent(O.scale);
            case 6:return O.window==0?TEXT("1600 × 900"):O.window==1?TEXT("1920 × 1080"):
                L(TEXT("Celá plocha"),TEXT("Borderless"));
            case 7:return FString::FromInt(30*(O.limit+1))+TEXT(" fps");
            case 8:return Toggle(O.verticalSync);
            case 9:return Percent(O.volume);
            case 10:return Percent(O.ambient);
            case 11:return Toggle(O.subtitles);
            case 12:return Percent(90+O.text*10);
            case 13:return Toggle(O.contrast);
            case 14:return Toggle(O.reduced);
            case 15:return Toggle(O.invert);
            case 16:return Hold(O.walkToggle);
            case 17:return Hold(O.toolToggle);
            default:return {};
        }
    };
    struct FRow { const TCHAR* Name; const TCHAR* Detail; };
    const FRow Options[]={
        {L(TEXT("Jazyk"),TEXT("Language")),
         Pad?L(TEXT("View prepína jazyk v úvode aj počas prestávky."),TEXT("View changes language on the title and pause screens.")):
         L(TEXT("Aj počas hry zmeníš jazyk klávesom F2."),TEXT("Press F2 to switch languages during play."))},
        {L(TEXT("Pomôcky"),TEXT("Guidance")),
         Pad?L(TEXT("Číselný režim pridáva smer a vzdialenosť. RS zapne pomôcku na požiadanie."),TEXT("Bearings add direction and distance. Press RS for hints on demand.")):
         L(TEXT("Číselný režim pridáva smer a vzdialenosť. H zobrazí pomôcky aj ručne."),TEXT("Bearings add direction and distance. H also reveals hints on demand."))},
        {L(TEXT("Citlivosť pohľadu"),TEXT("Look speed")),
         L(TEXT("Pri väčšom priblížení sa pohyb sám spomalí."),TEXT("Aiming automatically slows down as magnification increases."))},
        {L(TEXT("Zorný uhol"),TEXT("Field of view")),
         L(TEXT("Vodorovný uhol pri pomere 16 ku 9. Výška obrazu zostáva rovnaká."),TEXT("Horizontal angle at 16 by 9. Vertical coverage stays constant."))},
        {L(TEXT("Kvalita obrazu"),TEXT("Graphics quality")),
         L(TEXT("Mení tiene, odrazy, osvetlenie, porast a vzdialené detaily."),TEXT("Adjusts shadows, reflections, lighting, foliage and distant detail."))},
        {L(TEXT("Rozlíšenie scény"),TEXT("Render scale")),
         L(TEXT("Menší obraz scény ušetrí výkon. Písmo zostane ostré."),TEXT("A lower scale can improve frame rate. Type stays sharp."))},
        {L(TEXT("Veľkosť okna"),TEXT("Window size")),
         L(TEXT("Okno sa prispôsobí menšej obrazovke. Celá plocha je bez rámu."),TEXT("The window shrinks to fit smaller displays. Borderless fills the desktop."))},
        {L(TEXT("Limit snímok"),TEXT("Frame limit")),
         L(TEXT("Určuje hornú hranicu snímok za sekundu."),TEXT("Sets the maximum number of frames per second."))},
        {L(TEXT("Synchronizácia"),TEXT("Vertical sync")),
         L(TEXT("Zosúladí obnovovanie s monitorom. Môže spomaliť odozvu."),TEXT("Matches display refresh. May add a little input delay."))},
        {L(TEXT("Hlasitosť hry"),TEXT("Game volume")),
         L(TEXT("Spoločné nastavenie pre okolie aj blízke zvuky."),TEXT("Master level for ambience and nearby objects."))},
        {L(TEXT("Zvuky okolia"),TEXT("Ambience")),
         L(TEXT("Pomer vody, vetra a pece k ostatným zvukom."),TEXT("Balance the water, wind and stove against other sounds."))},
        {L(TEXT("Popis zvukov"),TEXT("Sound captions")),
         L(TEXT("Označí pohyb zvieraťa a zmeny stroja. Rozhovory ostanú čitateľné."),TEXT("Labels wildlife and machinery sounds. All dialogue remains readable."))},
        {L(TEXT("Veľkosť písma"),TEXT("Text size")),
         L(TEXT("Mení veľkosť textu na papieri aj pri zameriavaní."),TEXT("Adjusts text in the field book and the sight."))},
        {L(TEXT("Vyšší kontrast"),TEXT("High contrast")),
         L(TEXT("Zosilní zámerný kríž a stmaví písmo."),TEXT("Strengthens the reticle and darkens printed labels."))},
        {L(TEXT("Menej pohybu"),TEXT("Reduced motion")),
         L(TEXT("Ustáli krok, plameň a výber. Jazdu možno preskočiť."),TEXT("Steadies the camera, fire and selector. The crossing can be skipped."))},
        {L(TEXT("Obrátiť os Y"),TEXT("Invert look Y")),
         L(TEXT("Obráti zvislý pohľad myšou a pravou páčkou."),TEXT("Reverses vertical look with the mouse and right stick."))},
        {L(TEXT("Rýchla chôdza"),TEXT("Fast walk")),
         Pad?L(TEXT("Stlač ľavú páčku. Pri prepínaní ju netreba držať."),TEXT("Press the left stick to walk fast. Toggle avoids holding it down.")):
         L(TEXT("Shift počas chôdze. Prepínanie nevyžaduje držanie klávesu."),TEXT("Shift while walking. Toggle avoids holding the key."))},
        {L(TEXT("Jemný zámer"),TEXT("Fine aim")),
         Pad?L(TEXT("LB s teodolitom. Jemný režim uľahčí presný odpočet."),TEXT("LB with the instrument. Fine mode makes small corrections easier.")):
         L(TEXT("Shift s teodolitom. Jemný režim uľahčí presný odpočet."),TEXT("Shift with the instrument. Fine mode makes small corrections easier."))},
        {L(TEXT("Návrat"),TEXT("Return")),
         L(TEXT("Zápis na disk potvrdí značka vpravo hore. Počas zápisu nevypínaj počítač."),TEXT("The top-right tick confirms a local save. Keep the computer on while saving."))}
    };
    static_assert(int(UE_ARRAY_COUNT(Options))==basin::Preferences::Rows);
    for (int I=0;I<18;++I)
    {
        const float X=I<9?LeftX:RightX;
        const float Base=CY-262+(I%9)*53;
        const bool Select=I==G.pick;
        if (Select) Rect(X-6,Base-33,Span+12,49,Blue);
        Word(Select?Heavy:Sans,Em(25),X+3,Base,Select?Light:Ink,Options[I].Name,Left,211);
        Word(Mono,Em(24),X+235,Base,Select?Signal:Red,TEXT("<"),Centre);
        Word(Heavy,Em(23),X+332,Base,Select?Light:Blue,Choice(I),Centre,141);
        Word(Mono,Em(24),X+431,Base,Select?Signal:Red,TEXT(">"),Centre);
        if (!Select) Stroke(X,Base+18,X+Span,Base+18,Thin(Ink,.21f));
        Hit(X-5,Base-34,Span+10,51,Action::Right,I);
        Hit(X+206,Base-34,51,51,Action::Left,I);
    }
    const float Foot=CY+226;
    Stroke(LeftX,Foot,LeftX+Span,Foot,Ink,1.8f);
    Stroke(RightX,Foot,RightX+Span,Foot,Ink,1.8f);
    Hint(LeftX,Foot+53,TEXT("A  D"),L(TEXT("Zmeniť hodnotu"),TEXT("Adjust")),Ink,Span,true);
    Hint(LeftX,Foot+108,TEXT("ESC"),Options[18].Name,G.pick==18?Red:Blue,Span,true);
    if (G.pick==18) Stroke(LeftX,Foot+119,LeftX+159,Foot+119,Red,3.8f);
    Hit(LeftX,Foot+71,Span,57,Action::Back,18);
    Lines(Body,Em(24),RightX,Foot+26,Span,122,Ink,Options[G.pick].Detail,1.14f);
}

void FPressroom::Guide()
{
    Binder();
    const float A=CX-512,B=CX+61,Span=451;
    const auto Pane=G.pick;
    Cap(A,CY-342,Red,L(TEXT("Malá príručka"),TEXT("Survey handbook")),Span);
    Word(Mono,Em(20),B+Span,CY-342,Red,FString::Printf(TEXT("0%d / 04"),Pane+1),Right);
    Accent(A,CY-321,Span,Ink);
    Accent(B,CY-321,Span,Ink);
    auto Text=[&](float Y,const TCHAR* Key,const TCHAR* Description)
    {
        Hint(A,CY+Y,Key,Description,Ink,Span,true);
    };
    const auto Heading=Pane==0?L(TEXT("V doline"),TEXT("In the valley")):
        Pane==1?L(TEXT("Zámerný kríž"),TEXT("The reticle")):Pane==2?L(TEXT("Porovnaj mapy"),TEXT("Compare plans")):
        L(TEXT("Ovládač"),TEXT("Controller"));
    Word(Strong,Em(45),A,CY-241,Ink,Heading,Left,Span);
    const auto Write=[&](float Y,const TCHAR* Content)
    {
        Lines(Body,Em(26),B,CY+Y,Span,235,Ink,Content,1.18f);
    };
    if (Pane==0)
    {
        Text(-159,TEXT("WASD"),L(TEXT("Chôdza"),TEXT("Walk")));
        Text(-104,L(TEXT("Myš"),TEXT("Mouse")),L(TEXT("Pohľad alebo použi šípky"),TEXT("Look or use arrow keys")));
        Text(-49,TEXT("Shift"),L(TEXT("Rýchla chôdza"),TEXT("Fast walk")));
        Text(6,TEXT("E"),L(TEXT("Použiť, zobrať, potvrdiť"),TEXT("Use, take, confirm")));
        Text(61,TEXT("M  J  I"),L(TEXT("Mapa, zápisník, výstroj"),TEXT("Map, field notes, kit")));
        Text(116,TEXT("H  L"),L(TEXT("Pomôcka, svietidlo"),TEXT("Hint, lamp")));
        Text(171,TEXT("R"),L(TEXT("Vyrovnať pohľad"),TEXT("Level the view")));
        Text(226,TEXT("ESC"),L(TEXT("Návrat alebo prestávka"),TEXT("Go back or pause")));
        Sketch(basin::Paper::Case,B+90,CY-307,264,-4);
        Write(-19,L(TEXT("Na stole v chate je kufor s prístrojom. V dielni nad chatou nájdeš svetlo aj poistku do pohonu. K stavidlu vedie chodník okolo južného brehu."),
            TEXT("The instrument case is on the lodge desk. Check the workshop for a lamp and drive fuse. The path along the south shore leads to the sluice.")));
    }
    else if (Pane==1)
    {
        Text(-159,TEXT("E"),L(TEXT("Pri A, B alebo C postaví statív"),TEXT("Mount at A, B or C")));
        Text(-104,TEXT("T"),L(TEXT("Optika z ruky alebo zložiť"),TEXT("Handheld or pack up")));
        Text(-49,TEXT("±"),L(TEXT("Priblíženie aj kolieskom"),TEXT("Zoom or use the wheel")));
        Text(6,TEXT("Shift"),L(TEXT("Jemný pohyb"),TEXT("Fine adjustment")));
        Text(61,TEXT("E"),L(TEXT("Zapísať smer alebo kamzíka"),TEXT("Log a vane or chamois")));
        Text(116,TEXT("H"),L(TEXT("Približný smer a sklon"),TEXT("Approximate aim")));
        Text(171,TEXT("F"),L(TEXT("Jantárový filter po sčítaní"),TEXT("Amber after both sightings")));
        Text(226,TEXT("M"),L(TEXT("Skontrolovať priesečník"),TEXT("Check the intersection")));
        Sketch(basin::Paper::Instructions,B+90,CY-307,264);
        Write(-19,L(TEXT("Daj čierny pruh terča do stredu kríža. Zápis z rovnakého bodu nahradí predošlý. Meraj rovnaký terč aj odinakiaľ. V zime potrebuješ tri smery na bielu mohylu."),
            TEXT("Centre the black band. Another reading from the same station replaces the first. Sight the same vane from a different station. In winter, take all three readings on the white cairn.")));
    }
    else if (Pane==2)
    {
        Text(-159,TEXT("F"),L(TEXT("Zámery, náčrt, červený plán"),TEXT("Sight lines, sketch, permit")));
        Text(-104,TEXT("Q"),L(TEXT("Sledovať iný terč"),TEXT("Track another vane")));
        Text(-49,TEXT("±"),L(TEXT("Priblížiť mapu"),TEXT("Zoom the map")));
        Text(6,TEXT("WASD"),L(TEXT("Posun pri priblížení"),TEXT("Pan while zoomed")));
        Text(61,TEXT("N"),L(TEXT("Ceruzkou označiť stred"),TEXT("Mark the centre")));
        Text(116,TEXT("N"),L(TEXT("Zrušiť dočasnú značku"),TEXT("Clear the temporary mark")));
        Text(171,TEXT("R"),L(TEXT("Celá dolina"),TEXT("Whole valley")));
        Text(226,TEXT("A  D"),L(TEXT("Otáčať raznicu či ventil"),TEXT("Turn a stamp or valve")));
        Sketch(basin::Paper::Index,B+90,CY-307,264,-5);
        Write(-19,L(TEXT("Všetky smery vznikajú z tvojich meraní. Modrý kruh označuje oblasť pátrania. Prečítaj dátum na rubovej strane raznice. Až potom môžeš podať hlásenie telefónom."),
            TEXT("Your observations determine the lines. A blue ring marks the search area. Read the date on the back of the stamp before you file a report by phone.")));
    }
    else
    {
        Text(-171,TEXT("LS  RS"),L(TEXT("Chôdza a pohľad"),TEXT("Walk and look")));
        Text(-120,TEXT("LS"),L(TEXT("Stlač pre rýchlu chôdzu"),TEXT("Press for fast walk")));
        Text(-69,TEXT("RS"),L(TEXT("Stlač pre pomôcku"),TEXT("Press for field hints")));
        Text(-18,TEXT("A  B"),L(TEXT("Použiť a späť"),TEXT("Interact and return")));
        Text(33,TEXT("Y"),L(TEXT("Zdvihnúť či zložiť optiku"),TEXT("Raise or put away optics")));
        Text(84,TEXT("RB  X"),L(TEXT("Priblížiť a oddialiť"),TEXT("Zoom in and out")));
        Text(135,TEXT("LB  LT"),L(TEXT("Jemný pohyb a filter"),TEXT("Fine aim and filter")));
        Text(186,TEXT("View"),L(TEXT("Mapa, na úvode jazyk"),TEXT("Map, language on title")));
        Text(237,TEXT("Menu"),L(TEXT("Prestávka"),TEXT("Pause")));

        // Compass-style key diagram. The four directions are the physical pad.
        const float Hub=B+Span*.5f,Level=CY-154;
        const float Pitch=46;
        for (const int I:{-1,1})
        {
            Stroke(Hub+I*18,Level-18,Hub+I*18,Level-65,Blue,3);
            Stroke(Hub+I*18,Level+18,Hub+I*18,Level+65,Blue,3);
            Stroke(Hub-18,Level+I*18,Hub-65,Level+I*18,Blue,3);
            Stroke(Hub+18,Level+I*18,Hub+65,Level+I*18,Blue,3);
            Stroke(Hub-18,Level+I*65,Hub+18,Level+I*65,Blue,3);
            Stroke(Hub+I*65,Level-18,Hub+I*65,Level+18,Blue,3);
            Loop(Hub+I*Pitch,Level,4.4f,Red,2.4f,12);
            Loop(Hub,Level+I*Pitch,4.4f,Red,2.4f,12);
        }
        Word(Mono,Em(21),Hub,Level+7,Red,TEXT("D"),Centre);
        Word(Heavy,Em(25),Hub,Level-87,Ink,L(TEXT("Zápisník"),TEXT("Field notes")),Centre,256);
        Word(Heavy,Em(25),Hub,Level+101,Ink,L(TEXT("Vyrovnať"),TEXT("Level sight")),Centre,256);
        Word(Heavy,Em(25),Hub-84,Level+9,Ink,L(TEXT("Svetlo"),TEXT("Lamp")),Right,136);
        Word(Heavy,Em(25),Hub+84,Level+9,Ink,L(TEXT("Výstroj"),TEXT("Field kit")),Left,136);
        Stroke(B,CY-9,B+Span,CY-9,Thin(Ink,.49f));
        Cap(B,CY+32,Red,L(TEXT("Na mape"),TEXT("On the map")),Span);
        Hint(B,CY+86,TEXT("LS"),L(TEXT("Posun pri priblížení"),TEXT("Pan while zoomed")),Ink,Span,true);
        Hint(B,CY+136,TEXT("LT"),L(TEXT("Položiť či zrušiť značku"),TEXT("Place or clear pin")),Ink,Span,true);
        Hint(B,CY+186,TEXT("LB  Y"),L(TEXT("Terč a vrstva mapy"),TEXT("Vane and map layer")),Ink,Span,true);
        Hint(B,CY+236,TEXT("D v"),L(TEXT("Celá dolina"),TEXT("Whole valley")),Ink,Span,true);
    }
    Footer(A,CY+342,Span,L(TEXT("Zavrieť"),TEXT("Close")));
    Stroke(B,CY+310,B+Span,CY+310,Thin(Ink,.49f));
    Hint(B,CY+342,TEXT("A"),L(TEXT("Späť"),TEXT("Previous")),Ink,175,true);
    Hint(B+231,CY+342,TEXT("D"),L(TEXT("Ďalej"),TEXT("Next")),Ink,188,true);
    Hit(B,CY+313,210,48,Action::Left);
    Hit(B+221,CY+313,229,48,Action::Right);
}
void FPressroom::Credits()
{
    const float X=CX-524,Y=CY-379;
    Rect(0,0,W,H,Thin(Black,.79f));
    Leaf(X,Y,1048,758);
    Image(TEXT("Medznik_Ink"),X+55,Y+44,358,101,Ink);
    Image(TEXT("Badge_Ink"),X+874,Y+33,124,124,Red,9);
    Cap(X+568,Y+101,Blue,L(TEXT("Tiráž"),TEXT("Credits")));
    Accent(X+57,Y+177,931,Ink);
    const auto Portfolio=L(TEXT("Portfólio Ivana Benedu"),TEXT("Ivan Beneda’s portfolio"));
    Word(Heavy,Em(27),X+58,Y+235,Red,Portfolio,Left,416);
    Lines(Sans,Em(24),X+58,Y+262,419,137,Ink,L(
        TEXT("Príbeh, program, modely a kresby vznikali s pomocou OpenAI Codex. Zvukové prostredia vytvoril OpenAI Sound. Postavy aj dolina sú vymyslené."),
        TEXT("Story, programming, models and drawings developed with OpenAI Codex. Ambiences by OpenAI Sound. The valley and its characters are fictional.")));
    Lines(Sans,Em(23),X+58,Y+422,419,110,Blue,L(
        TEXT("Upravený výrez DMR 5.0 © ÚGKK SR, CC BY 4.0. Mapa neslúži na navigáciu."),
        TEXT("Modified DMR 5.0 crop © ÚGKK SR, CC BY 4.0. Not for navigation.")));
    Word(Heavy,Em(27),X+552,Y+235,Red,TEXT("Poly Haven  ·  CC0"));
    Lines(Sans,Em(23),X+552,Y+262,428,148,Ink,
        TEXT("Charlotte Baglioni, eye-candy.xyz, Dimitrios Savva, Rico Cilliers, Rob Tuytel, Dario Barresi, Jenelle van Heerden, Amal Kumar, Greg Zaal, Jarod Guest"));
    Lines(Sans,Em(23),X+552,Y+422,428,95,Blue,
        TEXT("Fira Sans Condensed, Fira Mono, PT Serif, Caveat  ·  SIL OFL 1.1"));
    Stroke(X+58,Y+533,X+990,Y+533,Thin(Blue,.52f));
    Lines(Sans,Em(21),X+58,Y+556,932,114,Ink,
        TEXT("MEDZNÍK uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere.\n")
        TEXT("Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved."));
    Footer(X+58,Y+702,932,L(TEXT("Návrat"),TEXT("Return")));
}
}

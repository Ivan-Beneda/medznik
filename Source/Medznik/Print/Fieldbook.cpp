#include "Print/Folio.h"

namespace SurveyPrint
{
void FPressroom::Book()
{
    using namespace basin;
    using P=basin::Paper;
    Binder();
    const float X=CX-512,B=CX+61,Y=CY-342,D=451;
    Cap(X,Y,Red,L(TEXT("Denník   /   Šeré pleso"),TEXT("Journal   /   Šeré pleso")),D);
    const TCHAR* Index[]={
        L(TEXT("Zadanie"),TEXT("Field order")),L(TEXT("Zámery"),TEXT("Sight lines")),
        L(TEXT("Fyzické dôkazy"),TEXT("Physical evidence")),L(TEXT("Výpovede"),TEXT("Testimony")),
        L(TEXT("Možné rozhodnutia"),TEXT("Possible rulings"))
    };
    Accent(X,Y+17,D,Ink);
    Accent(B,Y+17,D,Ink);
    Word(Strong,Em(43),X,Y+88,Ink,L(TEXT("Spis číslo 24"),TEXT("File no. 24")),Left,D);
    for (int I=0;I<5;++I)
    {
        const float Top=Y+140+I*56;
        const bool Chosen=G.chapter==I;
        if (Chosen) Rect(X-4,Top-29,6,36,Red);
        Word(Mono,Em(21),X+20,Top,Chosen?Red:Blue,FString::Printf(TEXT("%02d"),I+1));
        Word(Chosen?Heavy:Sans,Em(28),X+74,Top,Chosen?Red:Ink,Index[I],Left,D-80);
        Stroke(X+16,Top+16,X+D,Top+16,Thin(Blue,.27f));
        Hit(X-7,Top-34,D+10,50,Action::Point,I);
    }
    const TCHAR* Metrics[]={
        L(TEXT("Merania"),TEXT("Readings")),L(TEXT("Ďalšie nálezy"),TEXT("Other finds")),
        L(TEXT("Prejdené pešo"),TEXT("On foot"))
    };
    const FString Counts[]={
        FString::Printf(TEXT("%02d / 12"),R.book.total()),
        FString::Printf(TEXT("%02d / 16"),G.extraProof()),
        FString::Printf(TEXT("%.2f km"),R.steps/1000.)
    };
    for (int I=0;I<3;++I)
    {
        Word(Sans,Em(23),X,Y+452+I*48,Ink,Metrics[I],Left,D*.58f);
        Word(Mono,Em(22),X+D,Y+452+I*48,Blue,Counts[I],Right,D*.40f);
    }
    Hint(X,Y+616,TEXT("W S"),L(TEXT("Listovať"),TEXT("Browse")),Blue,211,true);
    Hint(X+237,Y+616,TEXT("I"),L(TEXT("Výstroj"),TEXT("Field kit")),Blue,197,true);
    Hit(X+232,Y+584,205,44,Action::Pack);
    Footer(X,Y+681,D,L(TEXT("Zavrieť"),TEXT("Close")));
    Word(Mono,Em(20),B,Y,Red,FString::Printf(TEXT("%02d"),G.chapter+1));
    Cap(B+54,Y,Red,Index[G.chapter],D-55);
    if (G.chapter==0)
    {
        const bool Found=R.has(Fact::Original);
        Sketch(Found?P::Index:R.has(Fact::Case)?P::Instructions:P::Case,B+119,Y+36,212,-3.f);
        Lines(Strong,Em(31),B,Y+255,D,124,Ink,Task(),1.1f);
        Stroke(B,Y+397,B+D,Y+397,Thin(Blue,.41f));
        const auto Detail=!R.current()?Rationale(R.verdict):Found?
            L(TEXT("Rozhodni, či spíšeš základné hlásenie už teraz. Na piatom liste nájdeš podmienky ďalších návrhov."),
              TEXT("You can file the basic report now. Sheet five lists the evidence for other proposals.")):
            !R.has(Fact::Case)?
            L(TEXT("Dva náčrty ukazujú inú hranicu. Začni prístrojom pri okne. V chate je aj telefón do archívu."),
              TEXT("Two plans disagree on the boundary. Start with the instrument by the window. The lodge phone reaches the archive.")):
            R.winter?
            L(TEXT("Biela mohyla zo stanovíšť A, B aj C. Od priesečníka choď 76 m na východ a 61 m na juh."),
              TEXT("White cairn from A, B and C. Walk 76 m east and 61 m south of the intersection.")):
            L(TEXT("Oranžový signál z dvoch stanovíšť. Od priesečníka choď 14 m na východ a 14 m na juh. Začni bodom A pri plese."),
              TEXT("Orange signal from two stations. Walk 14 m east and 14 m south of the intersection. Start at A by the lake."));
        Lines(Body,Em(25),B,Y+423,D,192,Blue,Detail);
    }
    if (G.chapter==1)
    {
        Word(Sans,Em(21),B+238,Y+67,Ink,L(TEXT("Azimut"),TEXT("Azimuth")),Right,135);
        Word(Sans,Em(21),B+D,Y+67,Ink,L(TEXT("Výškový uhol"),TEXT("Elevation")),Right,169);
        for (int I=0;I<SightCount;++I)
        {
            const auto SignalName=basin::Beacon(I);
            const auto Fix=R.book.fix(SignalName);
            const auto& Data=R.book.rows[std::size_t(I)];
            const float Top=Y+109+127*I;
            Tick(B+10,Top-9,19,Fix.valid?Blue:Red,Fix.valid);
            Word(Heavy,Em(23),B+34,Top,Ink,Beacon(SignalName),Left,D-172);
            Word(Mono,Em(19),B+D,Top,Fix.valid?Blue:Red,FString::Printf(TEXT("%d / 3"),Fix.count),Right,107);
            for (int K=0;K<StandCount;++K)
            {
                const auto& Entry=Data[std::size_t(K)];
                const float Base=Top+29+K*26;
                Word(Mono,Em(20),B+36,Base,Ink,FString::Chr(TCHAR('A'+K)));
                Word(Mono,Em(20),B+238,Base,Blue,Entry.valid()?
                    FString::Printf(TEXT("%06.2f°"),Entry.bearing*.01):TEXT("—"),Right,151);
                Word(Mono,Em(20),B+D,Base,Blue,Entry.valid()?
                    FString::Printf(TEXT("%+.2f°"),Entry.altitude*.01):TEXT("—"),Right,164);
            }
            Stroke(B,Top+94,B+D,Top+94,Thin(Blue,.28f));
        }
        Word(Sans,Em(19),B,Y+619,Ink,L(TEXT("Zaškrtnuté terče majú priesečník."),TEXT("A tick marks a valid intersection.")),Left,D);
    }
    if (G.chapter==2)
    {
        const Fact Proofs[]={Fact::Original,Fact::Replica,Fact::Heel,Fact::Slip,Fact::Sample,Fact::CarbonCopy};
        const TCHAR* Marks[]={
            L(TEXT("Pod plochým kameňom"),TEXT("Under the flat stone")),
            L(TEXT("Červený stĺpik"),TEXT("The red post")),
            L(TEXT("Dezén pri dverách"),TEXT("Tread by the door")),
            L(TEXT("Zásielka z móla"),TEXT("Cargo from the pier")),
            L(TEXT("Vzorka z prameňa"),TEXT("Spring sample")),
            L(TEXT("Kópia z dozornej"),TEXT("Watch office copy"))
        };
        const TCHAR* Findings[]={
            L(TEXT("Mosadz K / 07   ·   VI. 1954"),TEXT("Brass K / 07   ·   VI. 1954")),
            L(TEXT("Značka M / 12   ·   X. 1978"),TEXT("Stamp M / 12   ·   X. 1978")),
            R.matchingHeel()?L(TEXT("Rovnaká chyba pri stĺpiku"),TEXT("Same defect at the post")):
                L(TEXT("Chýba ľavý roh podpätku"),TEXT("Left heel corner missing")),
            L(TEXT("12. október   ·   Julo Hanák"),TEXT("12 October   ·   Julo Hanák")),
            L(TEXT("Usadenina podobná vzorke z vrtu"),TEXT("Silt like the bore sample")),
            L(TEXT("Posun o 27 m na východ"),TEXT("Line shifted 27 m east"))
        };
        for (int I=0;I<6;++I)
        {
            const float Top=Y+72+85*I;
            const bool Found=R.has(Proofs[I]);
            Tick(B+11,Top-8,20,Found?Blue:Red,Found);
            Word(Heavy,Em(24),B+41,Top,Ink,Marks[I],Left,D-45);
            Word(Body,Em(21),B+41,Top+30,Found?Blue:Red,Found?Findings[I]:
                L(TEXT("Bez záznamu"),TEXT("No entry")),Left,D-45);
            Stroke(B,Top+48,B+D,Top+48,Thin(Blue,.28f));
        }
        Lines(Sans,Em(21),B,Y+550,D,80,Blue,
            R.matchingHeel()&&R.has(Fact::Slip)?
            L(TEXT("Stopa a list spolu nahradia zameranie žltej podpery. Meno nositeľa ostáva neisté."),
              TEXT("Tread and slip together replace a fix on the yellow trestle. The wearer is still unknown.")):
            L(TEXT("Porovnaj odtlačky pri oboch miestach a skontroluj podpis na zásielke."),
              TEXT("Compare the prints at both sites and check the signature on the dispatch slip.")));
    }
    if (G.chapter==3)
    {
        const auto Speaker=Witness(G.speaker);
        const auto Choice=R.answers[std::size_t(G.speaker)];
        const TCHAR* Place[]={
            L(TEXT("Archív  /  telefón v chate"),TEXT("Archive  /  lodge phone")),
            L(TEXT("Stavba  /  telefón v chate"),TEXT("Foreman  /  lodge phone")),
            L(TEXT("Mechanik  /  stanica lanovky"),TEXT("Mechanic  /  cableway terminal")),
            L(TEXT("Hydrológia  /  prameň"),TEXT("Hydrology  /  spring"))
        };
        Word(Strong,Em(35),B,Y+94,Ink,Owner(Speaker),Left,D);
        Word(Sans,Em(23),B,Y+140,Red,Place[G.speaker],Left,D);
        if (Choice)
        {
            Word(Body,Em(72),B-1,Y+191,Thin(Blue,.62f),EN?TEXT("“"):TEXT("„"));
            Lines(Body,Em(26),B+9,Y+224,D-9,310,Ink,Quote(Speaker,Choice),1.27f);
        }
        else
        {
            Sketch(G.speaker==3?P::Hydrology:G.speaker==2?P::Motor:P::Archive,B+123,Y+171,204);
            Lines(Body,Em(25),B,Y+400,D,121,Blue,
                L(TEXT("Zatiaľ bez výpovede. Zavolaj poľným telefónom na uvedenom mieste."),
                  TEXT("No testimony yet. Use the field telephone at the location above.")));
        }
        Word(Sans,Em(21),B,Y+560,Ink,
            L(TEXT("Záznam poslednej odpovede"),TEXT("Latest answer on record")),Left,D);
        Hint(B,Y+612,TEXT("Q"),L(TEXT("Ďalšia výpoveď"),TEXT("Next witness")),Ink,D-90,true);
        Hit(B,Y+577,D,53,Action::Next);
        Word(Mono,Em(20),B+D,Y+612,Blue,FString::Printf(TEXT("%d / 4"),G.speaker+1),Right);
    }
    if (G.chapter==4)
    {
        const auto Option=Ending(G.proposal+1);
        const bool Valid=R.eligible(Option);
        Word(Strong,Em(35),B,Y+94,Ink,Verdict(Option),Left,D);
        Lines(Body,Em(26),B,Y+137,D,192,Ink,Rationale(Option));
        Stroke(B,Y+343,B+D,Y+343,Thin(Blue,.55f));
        Tick(B+12,Y+383,23,Valid?Blue:Red,Valid);
        Cap(B+48,Y+391,Valid?Blue:Red,!R.current()?
            L(TEXT("Spis uzavretý"),TEXT("File closed")):Valid?
            L(TEXT("Pripravené na podanie"),TEXT("Ready to file")):
            L(TEXT("Čo treba doplniť"),TEXT("What to collect")),D-49);
        Lines(Heavy,Em(25),B,Y+422,D,129,Blue,Evidence(Option));
        Hint(B,Y+612,TEXT("Q"),L(TEXT("Ďalší návrh"),TEXT("Next proposal")),Ink,D-90,true);
        Hit(B,Y+577,D,53,Action::Next);
        Word(Mono,Em(20),B+D,Y+612,Blue,FString::Printf(TEXT("%d / 4"),G.proposal+1),Right);
    }
    Stroke(B,Y+649,B+D,Y+649,Thin(Ink,.49f),1.2f);
    Hint(B,Y+681,TEXT("M"),L(TEXT("Mapa"),TEXT("Map")),Ink,146,true);
    Hint(B+171,Y+681,TEXT("N"),L(TEXT("Označiť cieľ"),TEXT("Pin objective")),Ink,D-171,true);
    Hit(B,Y+655,146,43,Action::Map);
    Hit(B+165,Y+655,D-165,43,Action::Mark);
}
}

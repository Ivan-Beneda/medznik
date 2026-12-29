# MEDZNÍK

**Posledné meranie pred snehom** · Windows x64 · Unreal Engine 5.9.0 · SK / EN

![Meranie v Sklenej doline. V popredí je optický teodolit, za plesom je vidieť oranžový terč.](Docs/Plates/survey.sk.webp)

*24. október 1978, Sklená dolina.* Podľa starého náčrtu má byť medzník číslo 24 pod skalou. Červený plán ho kladie bližšie k prameňu. Kým dolinu uzavrie sneh, musíš odovzdať správu o poslednom úseku lanovky. Od tvojho merania závisí aj to, kadiaľ pôjdu zimné zásoby.

**Vo verzii 1.0.1** môžeš pokračovať v rozohranej výprave z 1.0.0. Krúžok vpravo hore ukazuje prebiehajúci zápis. Začiarknutie sa objaví až po jeho overení. Pri probléme môžeš zápis zopakovať. [Ako hra chráni pozíciu](Docs/Saves.md)

## Prvých päť minút

1. V sekcii Releases nájdi `Medznik-1.0.1-Windows-x64.zip`. Rozbaľ celý archív do nového priečinka, prečítaj si `ENGINE.txt` a spusti `Medznik.exe`. Hra je bez účtu. Postup a nastavenia ukladá lokálne.
2. Choď k chate s červenou strechou. Dvere sú od plesa. Zober zelený kufrík, prezri podlahu pri dverách a zavolaj do archívu.
3. Na stanovisku A stlač **E** a postav statív. V ďalekohľade priblíž oranžový terč. Zameraj jeho stred a zapíš smer.
4. Odmeraj ten istý terč aj z iného stanoviska. V mape **M** sa smery pretnú. Klávesom **F** porovnaj plány. V zápisníku **J** nájdeš ďalší krok.

[Ovládanie a nastavenia](Docs/Play.txt) · [Vývoj a zdroje](Docs/FieldNotes.md) · [Overenie vydania](Docs/Tests.md) · [Prvé meranie v 1.0.0](Docs/Checkpoint.md) · [Štart, návrat do menu a ukončenie](Docs/Pipeline.md)

| Zámer v optike | Priesečník v mape |
| --- | --- |
| ![Terč videný zo západného stanoviska pri dvanásťnásobnom priblížení](Docs/Plates/optics.sk.webp) | ![Mapa s dvoma smermi meranými z rôznych stanovíšť](Docs/Plates/map.sk.webp) |

V doline môžeš opraviť pohon nákladnej lanovky, odobrať vodu pri prameni, sledovať kamzíky, doplniť výstroj a porovnať výpovede so stopami v teréne. V zozname výstroja sa dá dohľadať pôvod každej z desiatich položiek. Zistenia rozhodnú o tom, ktoré zo štyroch odporúčaní môžeš predložiť komisii. Po podpise správy sa dá vrátiť a pozrieť si následky. Ďalšiu výpravu môžeš začať za sneženia s novým cieľom a meraním z troch bodov.

---

## The last survey before snowfall

*24 October 1978, Sklená valley.* Two plans disagree about the position of post 24. Across the lake a cable crew is waiting. The spring below the proposed support has turned cloudy. Your report will decide which work can continue before the valley closes for winter.

Start `Medznik.exe` from a fully extracted Windows release. Press **F2** for English. Follow the track to the red roof, take the case and sight the same signal from two different stations. Open **M** to compare the sight lines, the old sketch and the permit. Use the field telephone to check what the archive and the construction crew remember.

| The field telephone | Comparing samples |
| --- | --- |
| ![Original field telephone with the archive selected](Docs/Plates/telephone.en.webp) | ![Three measuring cylinders as the water samples settle](Docs/Plates/assay.en.webp) |

There are three stations, four survey targets, four people to question, an equipment inventory and four possible recommendations. Evidence changes what can be filed. Each outcome leaves a different scene to revisit. Completing a case unlocks a winter survey with a different target and a third required bearing.

![Winter survey, looking at the trail and snow on the lodge roof](Docs/Plates/winter.en.webp)

**Version 1.0.1** accepts existing expeditions from 1.0.0. An open ring marks work in progress. A tick confirms that the saved page has been read back. If a check fails, you can retry in the game. [Saving and recovery](Docs/Saves.md)

### For developers

The Windows game runs locally. The repository includes prepared assets, original modelling and graphics tools, an editor-only import commandlet, standalone C++ tests and an input-driven replay harness for the packaged build.

| Start here | What to look for |
| --- | --- |
| [Survey geometry](Source/Medznik/World/Sight.cpp) | Crossed-board hits, line of sight, bearing storage and multi-station fitting |
| [Decisions](Source/Medznik/World/Record.cpp) | Evidence prerequisites and completed-case state. Contains story details. |
| [Field journal](Source/Medznik/Print/Fieldbook.cpp) | Paper layout, actual case state and language handling |
| [Build](Docs/Build.md) | Windows toolchain, prepared assets, optional Blender and print workshop |
| [Release tests](Docs/Tests.md) | Replays from the extracted game, input coverage, recovery and capture |
| [Release comparison](Docs/Saves.md) | Checkpoint recovery and paired measurements for 1.0.0 and 1.0.1 |
| [Graphics pipeline](Docs/Pipeline.md) | First use, pause, resume and shutdown in a separate diagnostic comparison |
| [Frame pacing](Docs/Timing.md) | Two matched 30 fps runs and their limitations |
| [Timing a checkpoint](Docs/Checkpoint.md) | Six additional runs, an instrumented copy and a long interval with no file write |
| [Design sources](Docs/FieldNotes.md) | Topography, instrument, light, animation, controls and sound |

**Release checksum** · `Medznik-1.0.1-Windows-x64.zip` · 457,866,636 bytes

```text
f6e5269814ddb2da6cb8745f120e2dc398598488225b3ae8f185764e8194e241
```

### Credits

A project in Ivan Beneda’s portfolio. OpenAI Codex assisted with the story, software, art tools, writing and tests. Four synthetic ambience recordings were generated through OpenAI Sound. The game uses modified [DMR 5.0 © ÚGKK SR](https://www.skgeodesy.sk/geoportal/inspire/udaje-stiahnutie/) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The fictional valley changes the relief and scale. Do not use it for navigation. The story, characters and expedition are fictional.

[Player notices](Notices/Players.txt) · [Surfaces and skies](Art/SurfaceSources.csv) · [Typefaces](Art/Type/Sources.csv) · [Sound](Art/Ambience/Ambience.md) · [Bundled engine terms](Docs/Engine.txt)

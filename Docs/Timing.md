# Čas medzi snímkami / Frame pacing

## Čo sa meria

Pri každej snímke v zábere volá herné vlákno `FFieldwork::Expose`. Dve po sebe idúce hodnoty `FPlatformTime::Seconds()` určia dĺžku intervalu. Rozdiel sa prevedie na milisekundy. Výsledok **zahŕňa čakanie pri limite 30 fps** aj prípadné čakanie na zvyšok enginu. Z hodnoty nemožno vyčítať vlastnú dĺžku práce CPU, čas GPU ani maximálnu snímkovú frekvenciu.

Obe merania prešli rovnakých šestnásť úsekov hry pri DX12, bez čítania obrazu späť z grafiky, s rovnakým ovládaním a zvukom. V jednom prípade sa použilo rozlíšenie 1024 × 576 a stredná kvalita, v druhom 1440 × 810 a vysoká kvalita. Menia sa naraz dve nastavenia. Rozdiel sa preto nedá pripísať výlučne rozlíšeniu alebo výlučne kvalite. Jedna dvojica behov na tom istom počítači nepredstavuje štatistický odhad výkonu na inom hardvéri.

[Prvý súbor](Timing/pacing-1024x576-q1.csv) a [druhý súbor](Timing/pacing-1440x810-q2.csv) obsahujú vždy 1 679 pozorovaní. Po 23 krokoch ustálenia obrazu sa začne samotný záber. Prvé štyri snímky každej sekvencie, načítanie, presuny medzi zábermi a ukončenie hry sú mimo záznamu. Zábery idú v poradí nameranej trasy. Verejná upútavka používa iný strih a aj zábery zo zimného premeru.

| Stĺpec | Význam |
| --- | --- |
| `take_id` | Poradie záberu 1 až 16. |
| `frame` | Pôvodný index snímky od nuly v rámci záberu. Prvý uložený index je 4. |
| `ms` | Nameraný čas od predošlej pozície v hernom cykle, vrátane čakania. Päť desatinných miest zachováva zápis enginu, neudáva presnosť merania. |

## Interpretation

These measurements record monotonic elapsed intervals between consecutive game-thread observations **including waits at the 30 fps cap**. They are unsuitable for estimating CPU execution time, GPU time or uncapped throughput. Both runs use the same release, scripted gameplay, DX12 and the same audio path. The medium run uses 1024 × 576 and the high run uses 1440 × 810, both at 100% scene scale. The experiment changes quality and resolution together. It cannot isolate either effect.

The files contain the numeric take identifier, zero-based frame number within that take and measured interval in milliseconds. There is no global clock, player identity or profile data. The renderer has 23 settling updates before each take. The first four frames of each take, loading, movement between takes and exit are excluded. The 1,679 retained intervals are a matched subset of 1,743 frames. Compare by both ID and frame. The final trailer reorders and trims these shots, then adds a winter sequence.

### Zábery / Takes

| ID | Slovensky | English | N |
| ---: | --- | --- | ---: |
| 1 | Titulná obrazovka s teodolitom | Title and instrument | 95 |
| 2 | Príchod po chodníku k chate | Approach to the lodge | 95 |
| 3 | Odsunutie dverí a vstup do chaty | Opening the door and entering the lodge | 87 |
| 4 | Prevzatie meračského kufríka | Taking the survey case | 92 |
| 5 | Stopy na podlahe pri dverách | Examining the tread by the door | 89 |
| 6 | Poľný telefón a spojenie s archívom | Calling the archive | 119 |
| 7 | Sledovanie pohybujúceho sa kamzíka | Tracking a moving chamois | 95 |
| 8 | Výber filtra vo výstroji | Selecting an optical attachment | 83 |
| 9 | Zameranie z bodu A s priblížením | Station A with optical zoom | 181 |
| 10 | Nastavenie prietoku na stavidle | Operating the sluice | 91 |
| 11 | Druhé meranie a prepínanie plánov | Second sight and map layers | 205 |
| 12 | Pristavenie kabíny a nástup | Calling and boarding the cable car | 112 |
| 13 | Pohľad z kabíny ponad pleso | Crossing above the lake | 124 |
| 14 | Napúšťanie odmerného valca | Filling a sample cylinder | 63 |
| 15 | Porovnanie meraní a dôkazov | Reviewing bearings and evidence | 96 |
| 16 | Otáčanie raznice s číslom 24 | Turning stamp 24 | 52 |

[Postup / Procedure](Tests.md) · [Merací kód / Capture code](../Source/Medznik/Trial.cpp) · [Párovanie / Pair check](../Tests/Pacing.py)

## Výsledky / Results

**29. 12. 2026 · Windows x64 · Shipping 1.0.0 · DX12 · SK · 30 fps**

| Režim / Mode | Priemer / Mean (ms) | Medián / Median (ms) | p95 (ms) | p99 (ms) | Max (ms) |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1024 × 576 · Q1 | 33.34 | 33.33 | 33.53 | 33.75 | 52.66 |
| 1440 × 810 · Q2 | 33.36 | 33.33 | 33.55 | 34.16 | 51.88 |

| Režim / Mode | >34 ms | >1000/24 ms | >50 ms | >1000/15 ms |
| --- | ---: | ---: | ---: | ---: |
| 1024 × 576 · Q1 | 10 | 6 | 3 | 0 |
| 1440 × 810 · Q2 | 17 | 8 | 2 | 0 |

V druhej tabuľke je počet intervalov nad každou hranicou. Dlhý interval môže prekročiť viac hraníc. Pre p95 a p99 sa pri zoraďovaní od najkratšieho berie prvok na pozícii ⌈N × p / 100⌉ od jednotky. Najdlhší interval pri Q1 pripadol na záber 9, snímku 158. Pri Q2 to bol záber 11, snímka 44.

Both tables use the same retained observations per run. Each threshold count includes every interval strictly above it. Percentiles use nearest rank. Q1 was measured first. The complete event counts, simulated route, take offsets and stereo PCM matched across runs. Frame timings are captured separately from the movie. Only gameplay state advances at a simulated 1/30 second per recorded step. The measured intervals come from the engine's monotonic clock.

No other graphics test was deliberately run alongside either trial. Background operating-system activity, warm shader state and thermal conditions were not controlled. The measurements do not sample the monitor or establish a minimum hardware specification.

### Čo vidieť v jednotlivých riadkoch / Reading individual rows

Šesť dvojíc prekročilo hranicu 1000/24 ms v oboch meraniach. V každej z nich herný scenár vyvoláva akciu E. Nasledujúci riadok má kratší interval. V Q2 sú nad touto hranicou aj dve ďalšie pozície, záber 6 snímka 120 a záber 7 snímka 79. Jednotlivý interval neukazuje, ako dlho trvalo samotné ukladanie hry.

| take_id | frame | Q1 (ms) | Q2 (ms) | Udalosť / Event |
| ---: | ---: | ---: | ---: | --- |
| 3 | 10 | 41.67330 | 42.55830 | Otvorenie dverí / Open door |
| 4 | 33 | 42.40620 | 47.99130 | Prevzatie kufríka / Take case |
| 5 | 32 | 51.72150 | 47.57850 | Zápis stopy / Record tread |
| 7 | 82 | 51.43650 | 48.39290 | Zápis kamzíka / Log sighting |
| 9 | 158 | 52.65850 | 50.23840 | Zápis smeru A / Record bearing A |
| 11 | 44 | 42.94750 | 51.88450 | Zápis smeru B / Record bearing B |

The [input script](../Source/Medznik/World/LocationReel.cpp) specifies a Use action at these six common positions. A row is labelled with the frame that ends the interval. Within that iteration the test controller injects E, calls [the update](../Source/Medznik/Controls.cpp) including the [checkpoint check](../Source/Medznik/FieldSave.cpp), produces audio and then takes the timestamp. This identifies the matching action in the scripted sequence. The CSV does not contain a separate key log or independent timers for those functions. Coincident longer intervals provide a reason to instrument the path. They do not establish which function took the time.

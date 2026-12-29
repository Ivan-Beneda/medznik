# Medzník 1.0.1 · Od prvého záberu po ukončenie hry

*Unreal Engine 5.9.0 · Windows x64 · 29. 12. 2026*

## Dve rôzne otázky

Pri zameriavaní terča nás zaujímalo, či zápis výsledku narúša rytmus obrazu. Túto skúšku sme urobili s oboma bežnými verziami hry. [Merania ukladania a ochrana postupu](Saves.md) obsahujú aj návod na jej zopakovanie.

Tu skúmame inú situáciu. Hráč sa vrátil z terénu do ponuky, uložil pozíciu a ukončil hru. Na skúšanom počítači mohol proces pracovať ešte dlho po zatvorení zápisníka. Overili sme vplyv nastavenia grafického systému na ukončenie aj jeho možné nevýhody pri prvom použití efektov. Merali sme v samostatnej testovacej kópii.

## Čo sa podarilo zopakovať

A používa pôvodné nastavenie prípravy grafických stavov. B ponecháva prípravu všeobecných grafických stavov na chvíľu, keď ich hra potrebuje. V každej porovnávanej dvojici boli voľby A aj B spustené tým istým meracím programom.

V prvom behu každého z dvoch meracích programov s pôvodným nastavením A ostali pri poslednom odčítaní tisíce aktívnych požiadaviek na prípravu grafických stavov. Od značky na konci zatvorenia zápisníka a meracej stopy po zistenie konca procesu prešlo v oboch prípadoch vyše 66 sekúnd. V prvých behoch B so zmeneným nastavením trval tento úsek 1,713 a 1,017 sekundy. Pri opakovaní v opačnom poradí skončili obe možnosti približne za sekundu.

Ide o **súbeh pozorovaní na jednom počítači**. V oboch meracích programoch šlo najskôr A. Stav vyrovnávacej pamäte ovládača sme nemenili ani nemerali. Z údajov nevieme určiť, koľko času ušetrí iné zariadenie. Možnosť nepríjemného zdržania pri prvom použití grafického efektu zostáva.

V jednej skúške B sme po návrate do ponuky dvakrát zaznamenali dlhšie medzery medzi krokmi hry a tretiu pri potvrdení odchodu. Trvali približne 160, 141 a 104 ms. Pri opakovaní aj pri štyroch doplňujúcich meraniach boli v rovnakých okamihoch medzery okolo 33 ms. Príčinu prvých troch zdržaní nepoznáme.

Čas zápisu do súboru a čas ukončenia procesu sú rôzne veličiny. Hra pri odchode cez ponuku čaká na potvrdenie pozície. Ak zápis zlyhá, ponúka opakovanie. Pri vynútenom ukončení počas ukladania môžu zmeny od posledného úspešného overenia chýbať.

## One graphics setting under test

A pipeline state object, or PSO, tells the graphics API how to run a drawing or compute operation. Preparing likely states in advance can avoid an interruption when something appears for the first time. It can also leave background work to finish. Epic describes [which states the engine prepares at startup](https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine).

The setting under test is `r.PSOPrecache.GlobalShaders`. Only this project changes it. Component precaching remains available. No system or driver setting was changed.

| Label | Project configuration | Runtime value |
|---|---|---:|
| A | 1.0.0 package, engine default | 1 |
| B | 1.0.1 package, request global states as needed | 0 |

Both columns here use the **same 1.0.1 executable with additional counters**. That keeps the save writer, menu code and the measurement calls the same. We applied the counter overlay to isolated copies of both packages. Each had 79 files. Only the main pak, play instructions, notices and checksum list differed within each pair. The two main paks contained 1,948 files apiece. All but two extracted files matched by hash. Removing the global shader line in `DefaultEngine.ini` and reversing `ProjectVersion` in `DefaultGame.ini` made the configuration text identical.

The main diagnostic executable had SHA-256 `52732aa5acdab8c499b4dfbf7802f476b3c4d6b40daddc218eae649fb68ee619`. The [additional timing pass](#a-closer-look-at-saving) used a second diagnostic executable, again identical across A and B. Neither instrument is in the game download. The tables expose relative times, counters and test labels. They contain no machine identifiers, save contents, absolute clock times or local paths.

## Protocol

All observations came from one computer in two sessions. Each variant used a new local profile, offscreen DX12 at 1,024 × 576, quality level 1, a 30 fps cap and the same game code. No driver caches were cleared. Prior activity, file system scheduling, operating system activity and instrumentation can all affect these times. There were no desktop keystrokes.

1. For the **menu**, open a new expedition, accept the field order, pause and return to the title. Immediately continue the saved expedition. Pause again, return to the title and select Quit. The built-in controller received a press and a release at each step. The sound device was disabled.
2. For the **route**, run the 16-take itinerary from [the timing protocol](Timing.md). The measured executable recorded its stereo mix locally and omitted image readback. The route includes the title, lodge, telephone, optics, wildlife, sluice, map, cable car, water and field book. Checks cover the input trajectory, 25,344 events, 1,743 movie steps, game result, two save pages and matching PCM.
3. Main menu and route runs each followed **A1, B1, B2, A2**. The first pair was followed by the reverse order in the next session. Each label represents separate processes for menu and route. Other functional checks happened between these tests. The route figures include startup after the menu trials. These are observations with uncontrolled caches.

### Reading a menu tick

| Input at tick | Action | First following observation |
|---:|---|---:|
| 125 | E · New game | 126 |
| 126 | Enter · Accept | 127 |
| 137, 138, 139 | Escape · Up · Enter to title | 140 |
| 140 | Enter · Continue | 141 |
| 150, 151, 152 | Escape · Up · Enter to title | 153 |
| 153, 154 | Escape · Enter to quit | 155 |

The probe observes the start of `FFieldwork::Tick` before handling that tick's input. Row 140 measures 139 → 140. The command at 139 is included in that interval. At 140 the title is already open and the command to continue will run next. An ending tick number refers to a controller observation. It is independent of the zero-based frame within a take used in `Docs/Measurements`.

### Which clock measures exit?

[exit.csv](Pipeline/exit.csv) uses elapsed milliseconds from a UTC reading immediately before starting the game launcher. Marker offsets use the [last write times](https://learn.microsoft.com/en-us/windows/win32/sysinfo/file-times) of private marker files after the process has exited. Relative times are rounded to milliseconds. The final observation comes from [waiting for the launcher](https://learn.microsoft.com/en-us/dotnet/api/system.diagnostics.process.waitforexit) and includes polling overhead. A wall clock adjustment could affect these observations.

| Column | Event |
|---|---|
| `menu_start_ms` | Menu test armed in game setup, before the first tick |
| `restored_ms` | At tick 141 after Continue returned to walking |
| `quit_ms` | At tick 154 after the final forced save succeeded, immediately before starting the exit fade |
| `request_ms` | Immediately before requesting a normal engine exit after the fade |
| `close_begin_ms` | Entering the game's close routine |
| `close_end_ms` | After journal shutdown and writing and checking the diagnostic trace at the end of that routine |
| `process_end_ms` | The test launcher observed a successful process exit |
| `after_request_ms` | `process_end_ms − request_ms` |
| `after_close_ms` | `process_end_ms − close_end_ms` |

The main comparison uses **after_close_ms**. The observer waited on the launcher's process handle in slices of up to 4.8 seconds. A successful wait can return before the end of a slice. Collecting a local sample between waits can delay observation. The interval includes subsequent engine shutdown, launcher overhead and observer latency. It does not measure when a window vanished, how long the save alone took or the time from the physical press of a key. No window-close shortcut was tested.

## Main observations

| Menu run | Active requests, first → last | After request | After close | First interval | Intervals over 50 ms after first 60 |
|---|---:|---:|---:|---:|---:|
| A1 | 4,533 → 3,824 | 67.181 s | 67.141 s | 10,660.55 ms | 2 |
| B1 | 318 → 0 | 1.745 s | 1.713 s | 5,935.02 ms | 5 |
| B2 | 0 → 0 | 1.074 s | 1.052 s | 115.86 ms | 0 |
| A2 | 0 → 0 | 1.258 s | 1.228 s | 113.32 ms | 0 |

A large remaining request count coincided with a long observed shutdown in A1. The repeat in the opposite order ended with no counted requests for either setting. The change in shutdown time from A1 to B1 cannot be treated as a repeatable saving. Both configurations had long initial intervals in the first pair. These early costs are included in [the full measurements](Pipeline/summary.csv).

### Why these three handovers?

The first pair suggested a trade-off. In A1, two menu intervals after the opening 60 exceeded 50 ms. In B1 there were five. Ticks 126 and 128 were long in both. The three additional crossings in B1 were the two returns to the title and the subsequent exit. We retained the first results and repeated the whole menu. The later instrumented follow-up was chosen **after** observing the first pair.

| Ending tick | Action nearby | A1 ms | B1 ms | B1 change in slow graphics / compute |
|---:|---|---:|---:|---:|
| 2 | First full observed interval, title | 10,660.55 | 5,935.02 | 31 / 166 |
| 7 | Early title | 44.22 | 58.42 | 0 / 1 |
| 126 | New game | 137.84 | 244.33 | 0 / 1 |
| 128 | Already in the field | 2,844.43 | 2,416.57 | 1 / 1 |
| 140 | First return to title | 33.31 | 159.73 | 0 / 0 |
| 141 | Immediate continuation | 33.37 | 33.41 | 0 / 0 |
| 153 | Second return to title | 33.40 | 141.16 | 0 / 0 |
| 155 | After selecting Quit | 33.20 | 104.11 | 0 / 0 |

All three highlighted intervals ended at the title. In B1 no new slow creation was counted inside those three gaps. Tick 7 was another threshold crossing earlier in the session. A narrow focus on the three handovers would miss the long first interval and the pause upon entering the field in both configurations.

The original menu trace recorded a timestamp at tick entry and no times inside its save calls. It cannot tell us whether a given part of the 159.73 ms was spent waiting for storage, the renderer or something else. We tested the hypothesis about saving in a fresh set of processes below.

### What happened on the longer route?

B2 and A2 had no interval above 50 ms after the opening 60 in their menu tests. Their three handovers were between 33.28850 and 33.34620 ms. The longer route uses different processes. Each includes all 2,433 consecutive gaps starting after tick 1. These are elapsed seconds in the accelerated rehearsal.

| Route | Span | P99 | Longest of 192 early exposures | Longest at 12 page arrivals and next eight ticks | Above 50 ms after opening 60 |
|---|---:|---:|---:|---:|---:|
| A1 | 81.333 s | 33.556 ms | 33.609 ms | 33.556 ms | 3 |
| B1 | 81.312 s | 33.545 ms | 33.735 ms | 33.661 ms | 3 |
| B2 | 81.317 s | 33.661 ms | 34.496 ms | 38.909 ms | 3 |
| A2 | 81.291 s | 33.519 ms | 33.571 ms | 33.489 ms | 2 |

B2's 38.90850 ms at tick 1,791 occurred on the first observation of the cable car view. None of the 48 page windows recorded an increase in the slow graphics or compute counters. Other intervals were longer. After the opening 60, all four routes crossed 1,000/24 ms at ticks 1,160, 2,331 and 2,427. The completed take counts there were 8, 15 and 16. Tick 2,427 came after all 1,743 movie steps. The counters alone cannot isolate the cause. The last of these three intervals ranged from 90.88200 to 104.33370 ms.

The early exposures and page arrivals are selected slices of the route. Their 192 and 108 intervals per process are disjoint in these four runs. These measurements do not cover a long unscripted game, an empty driver cache, another graphics API or a different device.

## A closer look at saving

A second diagnostic pass checks the three handovers at 140, 153 and 155. These later observations cannot tell us exactly what ran during the original three delays. We kept both configurations and the normal flush, close and verification operations. The game used no artificial storage delay. Additional marks observe entry and return on the game thread, and the stages of each write. Marks were buffered until journal shutdown. The same second binary was used throughout this pass. Its SHA-256 was `dc0e2c64c3ef46b7564c618679c263aa9451ddbcdcdce811f41391178635c9ed`.

- [handoffs.csv](Pipeline/handoffs.csv) gives the measured beginning and end of the three intervals in each run, relative to the in-game probe. The labels A3, B3, B4, A4 indicate separate processes in that order.
- [calls.csv](Pipeline/calls.csv) contains every `Journal::submit` entry and return on the three preceding ticks. It records confirmed generations, force and barrier flags and whether there was a pending write. These ticks can call the routine more than once.
- [writes.csv](Pipeline/writes.csv) gives all seven commit operations per run. `start_ms` precedes the call. `target_ms` follows the check of the surviving page. `write_ms` precedes replacement of the target. `flush_ms` is just before requesting the full flush. `closed_ms` is just after closing the file. `verify_ms` precedes reopening the file. `end_ms` follows the commit's return. `game_thread` is 1 for direct work on the game thread and 0 for the worker. `ok` is the write result.
- [waits.csv](Pipeline/waits.csv) combines these marks. `ms` is the full tick interval. `submit_ms` sums all submission calls inside that interval. `main_commit_ms` is the part of that sum spent directly in commits. `flush_close_ms` measures the section from just before flushing through the successful close. It includes the close call and minor code between marks. The three durations are nested. Adding them would double-count time. `other_ms` is `ms − submit_ms`. Worker duration is never added to game-thread duration.

The single outstanding write limit and synchronous waits at handovers protect already accepted progress. Storage or scheduling delays can still stall the game at those points. [The journal and recovery notes](Saves.md) explain the messages, retries and limits of protection when a process is forced to stop.

### What the additional clocks show

The second executable gave long and short observed exits with the same setting. The two A runs ended 66.009 and 0.985 seconds after the close marker. The two B runs took 1.017 and 1.098 seconds. As in the original comparison, A was the first process for this particular executable. The individual clocks and counters are in [extra-start.csv](Pipeline/extra-start.csv) and [extra-exit.csv](Pipeline/extra-exit.csv).

| Extra menu process | Active requests, first → last | After close | Submission at 139 | Submission at 152 | Submission at 154 |
|---|---:|---:|---:|---:|---:|
| [A3](Pipeline/menu-A3.csv) | 4,536 → 3,647 | 66.009 s | 9.1930 ms | 9.9965 ms | 17.1657 ms |
| [B3](Pipeline/menu-B3.csv) | 308 → 0 | 1.017 s | 8.4384 ms | 8.5922 ms | 13.5309 ms |
| [B4](Pipeline/menu-B4.csv) | 1 → 0 | 1.098 s | 8.8155 ms | 7.4192 ms | 15.2905 ms |
| [A4](Pipeline/menu-A4.csv) | 40 → 0 | 0.985 s | 8.3324 ms | 7.8431 ms | 13.0327 ms |

All 28 writes succeeded. Each process reached generation 7. Generations 2 and 4 used the worker. The returns to the title committed 3 and 5 on the game thread. The exit committed 6 and 7 synchronously. The [input handler](../Source/Medznik/Controls.cpp) checks the change across a menu boundary. The [quit path](../Source/Medznik/AlpineMode.cpp) then forces a final save. In all eight menu tests the final two 162-byte pages matched outside the generation number and checksum. This particular exit paid for two full writes of the same expedition state. The ordinary on-trail intervals in the [checkpoint experiment](Saves.md) do not include these handovers.

Across these twelve targeted intervals, submission calls occupied 7.41920 to 17.16570 ms in total per tick. The included flush-through-close portions ranged from 2.75730 to 5.44830 ms. The full intervals ranged from 33.24220 to 33.37850 ms. None reproduced the original long gaps. A call can occupy several milliseconds of a capped frame without increasing the tick spacing. These marks give direct evidence of work at the handovers, but leave the original B1 spikes unexplained.

## Čítanie tabuliek / Reading the tables

[Prvý bod každého behu / Starting counters](Pipeline/start.csv) obsahuje aj hodnotu nastavenia a prah pomalých grafických operácií v ms. Čas prvého bodu vznikol od zapnutia merania v hre. Do štatistík medzier vstupujú až riadky od čísla 2.

| Trial | A1 | B1 | B2 | A2 |
|---|---|---|---|---|
| Ponuka / Menu | [A1](Pipeline/menu-A1.csv) | [B1](Pipeline/menu-B1.csv) | [B2](Pipeline/menu-B2.csv) | [A2](Pipeline/menu-A2.csv) |
| Trasa / Route | [A1](Pipeline/route-A1.csv) | [B1](Pipeline/route-B1.csv) | [B2](Pipeline/route-B2.csv) | [A2](Pipeline/route-A2.csv) |

| Column | Slovensky | English |
|---|---|---|
| `frame` | Číslo koncového odčítania | Ending tick, one-based |
| `ms` | Odstup od predošlého odčítania vrátane čakania | Elapsed time since previous observation, including waiting and frame limiting |
| `page_id` | Obrazovka pri odčítaní | Page before handling the next input |
| `input_count` | Počet udalostí ovládača | Cumulative controller event count |
| `takes_completed` | Počet dokončených záberov | Number of finished takes |
| `movie_frame` | Počet zachytených krokov filmu | Cumulative movie steps |
| `active_requests` | Aktívne požiadavky podľa priority | Active requests counted by the engine's priority rule |
| `compile_jobs` | Úlohy samostatnej fronty predkompilácie | Engine's separate count of pipeline precompile tasks in flight |
| `runtime_pso` | Počet vytvorených stavov počas behu | Cumulative runtime creations reported by the engine |
| `slow_graphics` | Grafické operácie vytvorenia nad 20 ms | Cumulative graphics creations exceeding 20 ms |
| `slow_compute` | Výpočtové operácie vytvorenia nad 20 ms | Cumulative compute creations exceeding 20 ms |

The times in the eight sequence files are differences of two `FPlatformTime::Seconds` readings. The origin is the first row in [start.csv](Pipeline/start.csv), where `ms` means time since the in-game probe started. The observation occurs before reading the other counters. Arithmetic uses the stored precision of five decimal places in milliseconds. This is file precision. It makes no claim about sensor accuracy.

To check the engine semantics against Unreal 5.9.0, see `PipelineStateCache.cpp` in Runtime RHI. The probe reads `NumActivePrecacheRequests` for qualifying graphics and compute requests, `GetNumActivePipelinePrecompileTasks` for a separate queue and `GetPSORuntimeCreationStats` for creations. The engine increments its slow counters when runtime creation takes strictly longer than `r.PSO.RuntimeCreationHitchThreshold`, observed at 20 ms. Separate atomic counters can be updated by different threads. A zero delta cannot rule out overlapping work, and a rise does not by itself prove a visible stall. The data are wall-clock observations on the game thread. They contain no GPU timestamp or display presentation trace.

- [summary.csv](Pipeline/summary.csv) groups all intervals, the first 60, the rest and the first 12 after each take begins. Medians use the mean of the middle two observations for an even count. P99 uses nearest rank and ties for the peak use the first occurrence. Counts use strict comparisons with 1,000/24 ms and 50 ms.
- [transitions.csv](Pipeline/transitions.csv) selects eight menu observations. Columns beginning with `extra_` show changes since the previous observation. A menu command contributes two input events.
- [cuts.csv](Pipeline/cuts.csv) lists 16 takes per process. The first rise in `movie_frame` while `takes_completed` is unchanged marks each cut's first exposure. The leading 12 include this interval and the next 11. The [replay controller](../Source/Medznik/Trial.cpp) waits 23 ticks after arming each take. Between takes it can process up to 40 scripted instructions per tick. The route and its first 12 exposures therefore measure a controlled sequence. An effect could already appear during its lead-in. `first_movie_frame` is the zero-based movie index. `take_id` matches the [shot list](Timing.md). The two slow counters cover this 12-interval window.
- [pages.csv](Pipeline/pages.csv) looks earlier than the first exposure of a take. For each page after the title, it records the first tick in the new state, the maximum across that interval and the next eight, and changes in creation counters across the same nine intervals. A state can disappear again during the window. This test catches arrivals at a new screen in the controlled route. It cannot locate the exact first use of a specific shader.
- [The page enumeration](../Source/Medznik/World/Expedition.h) begins at zero. The menu uses 0 title, 1 brief, 2 walk and 4 pause. During play the route also visits 3 optics, 8 map, 9 field book, 10 kit, 11 note, 12 telephone, 13 conversation, 15 sluice, 16 inspection, 21 cable car and 22 water sampling.

## Independent recalculation

From the repository root with Python 3.12 or newer, run the following. Both checks are read-only and use only the standard library.

```powershell
python -I -B .\Tests\PipelineRead.py --tables .\Docs\Pipeline
if ($LASTEXITCODE) { throw 'Menu and route comparison' }
python -I -B .\Tests\BoundaryRead.py --tables .\Docs\Pipeline
if ($LASTEXITCODE) { throw 'Critical handovers' }
```

[PipelineRead.py](../Tests/PipelineRead.py) checks the mode, threshold, page sequence, input counts, all route positions, movie offsets, exit arithmetic, distribution summaries and detailed transitions. [BoundaryRead.py](../Tests/BoundaryRead.py) checks owner calls, write order, clock containment and the arithmetic for twelve later intervals. These commands reproduce the analysis from the public tables. They cannot reconstruct a measurement from a different PC. The experimental executable, process observer and raw machine reports are outside the public files. The [ordinary release comparison](Saves.md) can be recorded afresh without either diagnostic executable.

The observations and interpretation are specific to this computer, date, run order and the stated settings. Neither card model nor physical device performance is inferred from these captures. All code and writing received OpenAI Codex assistance. Engine behaviour was reviewed against the locally installed 5.9.0 source and the [Epic PSO guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine) on 29 December 2026.

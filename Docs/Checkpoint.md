# Keď zameriaš terč / Timing a checkpoint

*MEDZNÍK 1.0.0 · Windows x64 · 29. 12. 2026 · DX12 · 1024 × 576 · Q1 · 30 fps*

Stlačenie E pri zameraní uloží do zápisníka smer. Zápis na disk prebehne ešte v tom istom kroku hry. Koľko času zaberie práca so súborom priamo na hernom vlákne? Snímkový priemer z veľkej časti odráža limit 30 fps. Pri skúmaní jednotlivých úkonov je dôležitý čas strávený priamo v ich kóde.

**Čo sa nameralo.** V troch meracích behoch vzniklo osem párov stlačení a uvoľnení E na každý beh. Všetky sa dostali do hry ako akcia Use. Šesť z nich zmenilo práve ukladaný stav. Pri spojení s archívom a otvorení prítoku vody hra prijala E bez potreby zápisu na disk. Každý z 18 dokončených zápisov zahŕňal úplné vyprázdnenie vyrovnávacej pamäte súboru a spätnú kontrolu obsahu. Čas strávený ukladaním bol 3,539 až 15,438 ms, medián 5,219 ms. Najdlhšou časťou bolo 16-krát volanie `Flush(true)`, dvakrát opätovné čítanie a porovnanie.

**Čo naznačuje iba súvislosť.** Pôvodná [dvojica meraní](Timing.md) ukázala šesť spoločných dlhších intervalov pri rovnakých akciách. Vtedy sa čas jednotlivých volaní nemeral. Nové výsledky ukazujú, že overený zápis môže pri takom úkone zdržať herné vlákno o niekoľko milisekúnd. Konkrétne hodnoty ani príčinu každej odchýlky pôvodnej dvojice z nich spätne nedopočítame.

**Protipríklad.** Najdlhší interval doplnkovej série trval 63,9716 ms. V behu B2, záber 11, snímka 150, nevznikol zápis ani vstup E. Už pred spracovaním vstupu uplynulo 63,5854 ms. Kontrola potreby uložiť hru trvala 0,0002 ms. Tento interval samotný nevysvetľuje čakanie na zvyšok enginu, plánovanie vlákien ani čas grafickej karty.

## Šesť behov / Six runs

A je pôvodné vydanie. B používa oddelenú meraciu kópiu. V nej pribudli časové značky a počítadlá na hernom vlákne. Zaznamenávali sa iba simulačné vstupy skúšobnej trasy. Vydaná hra sa nezmenila. Všetkých šesť štartov malo samostatný prázdny profil. Zhodovali sa pôvodné polia výsledku, trasa, všetky posuny 16 záberov, stereo zvuk aj obidve konečné stránky uloženej hry.

V prvých sekundách B1 sa na počítači mohol spúšťať iný lokálny proces. Nepodarilo sa určiť, či zasiahol do meraných intervalov. Pôvodné štyri behy sme zachovali a doplnili B3 a A3. Zahŕňame aj tie merania, ktoré sa od ostatných líšili.

| Beh / Run | N | Mean (ms) | p95 (ms) | p99 (ms) | Max (ms) | >1000/24 ms | >50 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| A1 | 1679 | 33.34 | 33.59 | 33.88 | 54.61 | 4 | 1 |
| B1 | 1679 | 33.34 | 33.58 | 33.83 | 48.80 | 3 | 0 |
| B2 | 1679 | 33.40 | 33.58 | 35.57 | 63.97 | 6 | 1 |
| A2 | 1679 | 33.34 | 33.57 | 33.94 | 52.44 | 2 | 1 |
| B3 | 1679 | 33.34 | 33.55 | 33.75 | 47.85 | 4 | 0 |
| A3 | 1679 | 33.34 | 33.56 | 33.76 | 48.78 | 3 | 0 |

All timings below are in milliseconds. Each launch produced 1,679 retained intervals at a 30 fps cap. The intervals include waiting. The **A1, B1, B2, A2** sequence was followed by **B3, A3**. An unrelated local process may have started during seconds 5–12 of B1. The affected portion of the run, if any, is unknown. We kept B1 and included the additional pair. Across all six runs, 22 of 10,074 intervals exceeded 1000/24 ms. Seven of those occurred outside Use. Percentiles use nearest rank.

## Osem interakcií / Eight interactions

Čísla `ID / f` označujú záber a index jeho snímky od nuly. Riadok f končí časom odčítaným po vstupe, aktualizácii a zvuku v snímke f. E je v tej istej iterácii. V A poznáme polohu zo scenára. V B máme aj priamo namerané počty stlačení, uvoľnení a prijatých akcií.

| ID / f | E · Use | A1 | B1 | B2 | A2 | B3 | A3 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 3 / 10 | Otvorenie dverí / Open door | 44.05 | 38.83 | 38.28 | 37.46 | 42.21 | 47.68 |
| 4 / 33 | Prevzatie kufríka / Take case | 37.80 | 37.22 | 36.85 | 48.45 | 47.57 | 47.07 |
| 5 / 32 | Stopa pri vchode / Log tread | 38.43 | 47.95 | 37.49 | 37.60 | 37.73 | 37.77 |
| 6 / 35 | Spojenie s archívom / Call archive | 33.28 | 33.31 | 33.31 | 33.36 | 33.33 | 33.32 |
| 7 / 82 | Zápis kamzíka / Record chamois | 41.05 | 48.64 | 41.50 | 52.44 | 47.77 | 48.78 |
| 9 / 158 | Zápis z A / Log A | 42.92 | 48.80 | 38.03 | 39.45 | 38.22 | 37.82 |
| 11 / 44 | Zápis z B / Log B | 54.61 | 38.68 | 38.47 | 36.92 | 47.85 | 38.44 |
| 14 / 10 | Otvorenie prítoku / Start water | 33.23 | 33.33 | 33.33 | 33.41 | 33.45 | 33.32 |

The table gives the **whole interval** ending on each scripted interaction. The positions come from the original rehearsal command generator. An independent native check ran all 1,743 shot frames. In B, the added counters also verified the simulated E press, release and translated Use on those exact frames. The native check cannot measure the engine input path.

## Čas vnútri aktualizácie / Time inside the update

Čísla v stĺpcoch `save` zahŕňajú aj príslušné hodnoty `flush`. Sčítaním týchto dvoch stĺpcov by sme rovnaký čas započítali dvakrát.

| ID / f | B1 save | B2 save | B3 save | B1 flush | B2 flush | B3 flush |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 3 / 10 | 5.327 | 4.968 | 8.874 | 2.376 | 1.790 | 6.807 |
| 4 / 33 | 3.870 | 3.539 | 14.223 | 1.829 | 1.751 | 12.443 |
| 5 / 32 | 14.624 | 4.153 | 4.413 | 12.710 | 2.011 | 2.659 |
| 7 / 82 | 15.110 | 7.921 | 14.234 | 12.701 | 5.741 | 12.418 |
| 9 / 158 | 15.438 | 4.502 | 4.860 | 12.871 | 2.677 | 3.038 |
| 11 / 44 | 5.112 | 5.090 | 14.500 | 2.687 | 1.926 | 12.657 |

In B1, B2 and B3 the median time per completed checkpoint was 9.976, 4.735 and 11.548 ms respectively. The same six positions contained successful writes in all three trials. Across 18 checkpoints the median was 5.219 ms. Full flush was the longest timed save region in 16 cases. Reopening and checking the output took the longest in two cases. The elapsed time inside the instrumented call measures a real delay on that thread. It cannot isolate physical storage latency or exclude the cost of the probes.

The original pair of quality settings showed coincident long frames and scripted interactions. Those traces contain no per-call timers. No duration from these B runs should be attributed to an earlier run. In this series the slowest interval was B2 take 11 frame 150, at 63.972 ms. It had no Use action and no checkpoint write. A total of 63.585 ms elapsed before the input step began. These measurements do not identify the source of that earlier gap.

## Dáta / Data

| Súbor / File | Rozsah / Coverage | SHA-256 |
| --- | --- | --- |
| [Súhrn / Summary](Timing/checkpoint-summary.csv) | 6 runs | `e24cf0f163243c8493882dc27a7291f25961aed7307b565f9be089b1be98486e` |
| [Interakcie / Events](Timing/checkpoint-events.csv) | 48 Use positions | `6c2fc950c020172bc72024f305d2b59ef3b7b7fb6838a578c4be18fe145acac9` |
| [Prekročenia / Threshold](Timing/checkpoint-threshold.csv) | 22 intervals strictly above 1000/24 ms | `0c60b6ffc83e6d7864593ee997d4a2ea12e8e4ebe777b120039b642e24078265` |

[Overenie scenára / Action check](../Tests/CheckpointActions.cpp) · [Príprava kópie / Build](../Tests/CheckpointProbe.py) · [Počítadlá / Probe](../Tests/CheckpointMarks.h) · [Spracovanie / Reader](../Tests/ReadCheckpoint.py)

## Kontrola tabuliek bez enginu / Check the tables without the engine

Z koreňa repozitára stačí Python 3.12 alebo novší. Skript v tomto režime iba číta tri verejné tabuľky. Kontroluje poradie behov a udalostí, súčet čiastkových časov, vzťah uloženia k aktualizácii, prázdne polia v kontrolných behoch a opakovane vypočíta mediány pre dohľadateľné skupiny. Úplné rozdelenie zo všetkých 1 679 intervalov jednej trasy sa z ôsmich riadkov nedá obnoviť. Na jeho kontrolu slúži protokol nižšie.

```powershell
python -I -B .\Tests\ReadCheckpoint.py .\Docs\Timing --review
if ($LASTEXITCODE) { throw 'Check the published timing rows' }
```

This read-only command verifies all 48 event positions, the visible timing sums, published event medians and the complete threshold table against the summary. It does not reconstruct the unexported frames. Full-distribution checks require fresh replays. In the summary, the first five timing columns after `samples` describe all 1,679 intervals. The two threshold counts are strict comparisons. The next three medians describe the six action positions that change state, the two other Use positions and every remaining frame. The final six columns are medians across the six changed positions for B only. Empty cells indicate that no internal timer was present. In the threshold table, `scripted_use` describes the command in the original sequence. Instrumented E input and checkpoint flags appear separately in the events table.

## Reading the timing regions

The original [timing pair](Timing.md) used two quality settings and two resolutions. A shared long interval at the first bearing did not establish what took the time. This follow-up holds the game mode and output size fixed and measures the time spent inside the individual calls. It does not remove a write, skip durability checks, change the save format or redirect saves to a RAM disk.

### Trial design

- Four independent copies of one verified package extraction with two binaries. Start with **A1, B1, B2, A2**. Repeat **B3, A3** using the B1 and A1 copies. All six launches get new empty profiles. A uses the original portable Shipping binary. B is a separate measurement build linked from the same object set with three instrumented translation units. B differs in its executable and its corresponding checksum entry.
- One session at a time, DX12 offscreen, 1024 × 576, 100% scene scale, Q1, Slovak. Use the same Rushes route, the same controller, stereo mix and a 30 fps cap. Run no other graphics test alongside the trial. The runs share a single host. The first four runs bracket two B observations with controls. The additional pair follows in B then A order. It cannot remove thermal drift, scheduler variation, driver effects or file caching.
- Identify actions from the C++ input sequence before examining intervals. Use every measured frame of each take. Exclude only the same first four frames as in the original publication. The timing mode bypasses screenshot readback. A simulated step of 1/30 s does not determine the measured wall time.
- Verify that every original result field, every take and audio offset, raw stereo PCM and both final save pages match across runs. Verify the 1,679 observation keys and original intervals against the in-memory probe readings. Keep the three uninstrumented runs free of extra counters. Report missing values as empty cells.
- Check each recorded interval against the original clock before export. Publish the aggregate table, a small set of matching interaction rows and every interval above 1000/24 ms. Each event has its preceding and following interval. The measurements do not identify a specific storage device or estimate performance on other hardware.

### Boundaries

Within frame `f`, the script dispatches a key or motion, performs the simulation update, produces the matching audio and calls `Expose`. The original `FPlatformTime::Seconds()` reading in `Expose` ends the interval for row `f`. It begins at the preceding reading, from `f−1`. The diagnostic build records the key only during the simulated input sequence of its own offscreen trial. It counts E down and up where the test dispatches the events to the controller and records the resulting Use action in the input handler. No keyboard hook, physical keyboard history or external audio recording is involved.

| Field in the event table | Interpretation |
| --- | --- |
| `prior_ms`, `interval_ms`, `next_ms` | Three consecutive game-thread observation intervals. These include the limiter and any waiting. They are not frame-present or GPU timestamps. |
| `e_down`, `e_up`, `use` | Simulated E key down, release and translated Use counts for that frame in B. |
| `checks`, `saved` | Calls to the checkpoint check, and fully flushed, reopened and verified pages. |
| `gap_ms` | Time after the previous observation until the input step begins. This includes other engine work, scheduling and waiting. |
| `input_ms`, `update_ms`, `audio_ms`, `tail_ms` | From the beginning of input dispatch to the start of the update, time inside the update, audio generation, and the remaining work before observation. Together with the gap, these account for the original interval. |
| `save_ms` | The entire save check **inside** the update. A no-change check can finish without storage access. |
| `preflight_ms` | From entering the check until just before opening the destination. Includes encoding and validation of the candidate and the previous slot. |
| `open_ms`, `write_ms`, `flush_ms`, `close_ms` | Elapsed time in the open, write, full flush and handle-release regions, respectively. A measured call can include OS waits and pre-emption. |
| `verify_ms`, `return_ms` | Read-back with byte comparison, followed by updating the in-memory revision and returning. |

The five outer regions sum to `interval_ms`. The seven inner regions from `preflight_ms` through `return_ms` sum to `save_ms` on frames with a successful write. Adding `save_ms` to `update_ms` would count the save twice. Timestamps are sampled on the game thread, buffered in fixed-size memory and written once after the last shot. The five decimal places in the raw interval match the engine text representation. They are not a precision guarantee. The instrumented binary and timer reads can change timings.

### Clock and file semantics

The probe reads the same engine clock as the original capture. In the installed Windows UE 5.9.0 source, `WindowsPlatformTime.h` uses QueryPerformanceCounter. The difference between two reads is elapsed time, which can include periods when this thread was not running. [Microsoft’s guide to high-resolution timestamps](https://learn.microsoft.com/en-us/windows/win32/sysinfo/acquiring-high-resolution-time-stamps)

The file boundary is [Unreal’s IFileHandle](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/IFileHandle). The test keeps `Flush(true)` followed by handle release and a separate read-back. The Windows implementation inspected in `WindowsPlatformFile.cpp` contains a call to FlushFileBuffers. Microsoft documents effects of caching and the cost of frequent flushes. Timing the engine call cannot distinguish device service time, filter drivers, scheduling or the specifics of the file-system cache. [Microsoft’s FlushFileBuffers documentation](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-flushfilebuffers)

The test leaves both save files active and keeps the original full flush. A successful read-back confirms the bytes that the game received in this session. No power interruption or actual storage fault was induced. [The separate recovery test](Tests.md) exercises the loader with intentionally empty or zeroed copies.

### Reproducing the trial

Start with your own trusted project, UBT outputs, MSVC developer shell and matching portable relink described in [Build](Build.md). Use a new work folder, a fully extracted local Windows ZIP made with the matching portable executable, and the same UE 5.9 Engine folder as the original build. The scripts need Python 3.12 or newer on Windows. Do not mix the public ZIP with a different local relink. No file in the release tree needs to be changed.

In PowerShell set these variables first. `$UE` points to the Engine directory. `$Built` is the project folder containing your Shipping build intermediates. `$Portable` contains the executable and the generated response files from `PortableBuild.py`. `$Windows` is the complete, untouched ZIP extraction. `$Out` is an unused path outside the source, engine, portable release and game folders. Start in the repository root.

```powershell
$ErrorActionPreference = 'Stop'
if (Test-Path -LiteralPath $Out) { throw 'Choose a new test folder' }
[IO.Directory]::CreateDirectory($Out) | Out-Null
$Probe = (Resolve-Path .\Tests\CheckpointProbe.py).Path
python -I -B $Probe build $UE $Built $Portable "$Out/Plan" --plan
if ($LASTEXITCODE) { throw 'Check toolchain layout and source hashes' }
python -I -B $Probe build $UE $Built $Portable "$Out/Diagnostic"
if ($LASTEXITCODE) { throw 'Diagnostic compilation failed' }
python -I -B $Probe stage $Windows "$Out/Diagnostic" $Portable "$Out/ABBA"
if ($LASTEXITCODE) { throw 'Verify matching stage artifacts' }
```

The build script checks the exact 1.0.0 source and the reversibility of the edits. It uses the project’s existing read-only PCH and complete local UBT response files. Only use these with your own trusted build. Compiler outputs, PDB files, link maps, response files, streams, profiles and diagnostic binaries belong outside the distribution.

```powershell
$Replay = (Resolve-Path .\Tests\Replay.ps1).Path
foreach ($Run in 'A1','B1','B2','A2','B3','A3') {
    $Copy = switch ($Run) { 'A3' { 'A1' } 'B3' { 'B1' } default { $Run } }
    & $Replay -Windows "$Out/ABBA/$Copy" -Output "$Out/Reports/$Run" `
        -Trial Rushes -Capture Timing -Width 1024 -Height 576 `
        -Renderer dx12 -Language sk -Quality 1 -Audio
}
python -I -B .\Tests\ReadCheckpoint.py "$Out/Reports" --output "$Out/ReportTables"
if ($LASTEXITCODE) { throw 'Check the six trials before comparing rows' }
```

The reader accepts an exact replay of the release itinerary. It refuses to combine a missing observation, altered visit order, incomplete input pair, changed saved page, different sound stream or mismatching original timestamp. Runtime values vary. Keep every accepted row, including short intervals following a long one.

### Independent C++ action check

The separate native program replays the release autumn command generator against the same three terrain grids. It records Use and the in-memory revision change at each zero-based shot frame. It has no renderer, controller driver or physical save operation. This check is useful on its own when a full game build is unavailable. For the verification against the actual game controller, use the six Shipping trials above.

Use an x64 MSVC developer shell at the repository root and an unused directory `$Native`. The test reuses the 15 world objects compiled by the original test suite, skipping the separate test entry points. Run the following in a fresh folder outside the game.

```powershell
$ErrorActionPreference = 'Stop'
& .\Tests\Native.ps1 -OutDirectory $Native -Case Expedition
$World = (Resolve-Path .\Source\Medznik\World).Path
$Land = (Resolve-Path .\Content\Survey\Land).Path
$Test = (Resolve-Path .\Tests\CheckpointActions.cpp).Path
$Objects = @(Get-ChildItem -LiteralPath $World -File -Filter '*.cpp' |
    Sort-Object Name | ForEach-Object { "$Native/$($_.BaseName).obj" })
$Flags = @('/nologo','/std:c++20','/EHsc','/utf-8','/permissive-','/W4','/WX','/O2',"/I$World")
& cl.exe @Flags $Test "/Fo$Native/CheckActions.obj" "/Fe$Native/CheckActions.exe" @Objects
if ($LASTEXITCODE) { throw 'Compile the action check' }
& "$Native/CheckActions.exe" $Land
if ($LASTEXITCODE) { throw 'Review the action sequence' }
```

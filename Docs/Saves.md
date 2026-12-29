# Medzník 1.0.1 · Návrat k uloženej výprave

*Windows x64 · Unreal Engine 5.9.0 · 29. 12. 2026*

## Kedy je pozícia uložená?

Po zapísaní smeru sleduj pravý horný roh. Otvorený krúžok označuje prebiehajúci zápis. Keď hra údaje zapíše, zatvorí súbor, znovu ho otvorí a overí obsah, objaví sa začiarknutie. Pri dlhšom čakaní sa zobrazí aj slovná výzva. Pri odchode sa cez prestávku vráť do hlavnej ponuky a tam hru ukonči. Zapisovanie nepokračuje v samostatnej aplikácii.

Ak sa niečo nepodarí, hra počká na tvoju voľbu. Skontroluj voľné miesto, oprávnenie na zápis a či nebeží ďalšia kópia hry. Klávesom **E** alebo tlačidlom **A** zopakuješ pokus. **F2** alebo **View** prepne jazyk výzvy. Odchod bez úspešnej kontroly vyžaduje samostatné potvrdenie.

- Súbory `North.sav` a `South.sav` chránia dve po sebe idúce revízie jednej výpravy. Bežne sú v `%LOCALAPPDATA%\Medznik\Saved\Fieldbook`. Pred zálohou hru ukonči a odlož obe stránky spolu.
- Rozpracovanú výpravu z 1.0.0 môžeš otvoriť priamo. Ak chceš hrať staršiu verziu, najprv novšiu riadne ukonči. Staršia verzia nerozpozná nový zámok.
- Pri násilnom ukončení alebo výpadku elektriny môžeš stratiť postup od posledného overeného zápisu. Ochrana jednej čakajúcej stránky nie je zárukou posledného pohybu postavy ani zálohou proti zlyhaniu celého disku.
- Ak je jedna revízia neúplná, hra dokáže pokračovať z predchádzajúcej platnej stránky. Pri neznámom formáte alebo dvoch nečitateľných stránkach ich sama nenahradí. Ponechaj ich na mieste a skontroluj verziu alebo zálohu.

## When can I quit?

An open ring in the upper right means a write is in progress. A tick means the game has written the page, closed it and verified it on readback. A longer operation gets a text reminder. To quit, use the pause screen to return to the title, then exit there. A failed operation interrupts the action. Check disk space, folder permissions and whether another copy is running. Press **E** or **A** to retry. **F2** or **View** switches languages. Quitting with an unresolved problem needs a separate confirmation.

The two local pages hold consecutive revisions of one expedition. Quit before backing up both files together. Existing 1.0.0 saves remain readable. Close the other version before switching. A forced exit can lose unverified progress. If no valid page remains, the game refuses to replace unknown files automatically. More controls and the local path are in the [player guide](Play.txt).

## What happens at a checkpoint

1. The game thread serialises an immutable copy and decodes it against the current terrain and route rules. The two filenames and 162-byte version 1 format are unchanged. The worker receives only paths, expected page bytes, revision and serialised data. It has no reference to actors, world state, UI or UObjects.
2. [The journal](../Source/Medznik/FieldPages.h) permits one accepted snapshot to await confirmation. The next revision waits for the previous one to complete. The player can still have other changes in memory. A test version with eight slots lost seven or eight queued entries when its owner exited abruptly. That observation motivated the tighter bound.
3. [The Windows writer](../Source/Medznik/FieldShelf.h) takes an in-session lease per resolved local folder. A cooperating second instance cannot write. The writer compares each file with the exact bytes it observed. It holds the surviving page for reading and opens the destination without truncation. An absent destination has to be created new. A changed target, changed survivor or unrecognised format blocks the operation.
4. The destination is written, flushed with `FlushFileBuffers`, closed and reopened. Both pages must match expectations. The last confirmed revision changes only after success. An eligible retry uses the bytes this writer itself observed while holding the target. An unexpected third-party edit cannot become a trusted baseline by clicking Retry.
5. [The Unreal adapter](../Source/Medznik/FieldSave.cpp) owns a single worker. Handovers such as confirming a new case or filing, returning to the title and quitting explicitly drain work. Without the worker, the same writer runs synchronously. A slow or stalled device can delay a second change or exit. A timeout never declares an unverified write successful.

File sharing protects the handles while they are open. Older software can still replace data after the handles close. The game checks again on readback. This is a local coordination scheme. Network shares, concurrent edits by other tools, hardware failure, sudden power loss and a broken operating system remain outside its guarantees. The checksum detects accidental damage.

## Reproducing the storage checks

Use an x64 MSVC developer shell and a fresh absolute `$Out` outside the project. Run from the repository root. The [build guide](Build.md) lists the tools.

```powershell
$ErrorActionPreference = 'Stop'
& .\Tests\Native.ps1 -OutDirectory "$Out/Native" -Case BookChecks
if ($LASTEXITCODE) { throw 'Journal tests' }
python -I -B .\Tests\JournalLayout.py
if ($LASTEXITCODE) { throw 'Warning layout' }
```

[BookChecks.cpp](../Tests/BookChecks.cpp) uses fresh, synthetic pages in its own output folder. [Interrupted.h](../Tests/Interrupted.h) pauses a real worker at selected boundaries. A child exits itself without running its destructors. There is no termination of a running player's game or change to a physical device.

| Trial | Observed result |
|---|---|
| Sequential changes | 53 in revision order, at most one awaiting write or confirmation |
| Expeditions | 13 itineraries matched both pages from a synchronous in-memory reference, including all four rulings, their visits and winter |
| Slow storage | A 750 ms hold before flush produced a 766 ms wait for an orderly boundary. A separate burst reached revision 10 after 792 ms |
| Unexpected exit | At five delayed boundaries the next launch read 2, 2, 3, 3 and 3. Revision 2 stayed byte-identical throughout. Six other exits covered the write path and final acknowledgement |
| Interrupted pages | 162 prefix lengths, 162 mixed old tails and 162 refusals of a lone incomplete page. Thirty real test-file repairs kept the other slot intact |
| Parallel instances | A second cooperating process was denied. Five controlled races also covered a legacy writer before, during and after the protected operation |
| Failure policy | Open, write, flush, close and readback errors, retry, a later conflicting input, four restarts and an unknown future format |
| Warning geometry | 1,188 checks of font advances, word wrapping and button bounds on 12 layout sizes and three text settings |

These timings are local observations. The waiting interval was induced in software. A complete new page happened to remain visible even when the owner exited between writing and flushing. That observation cannot establish persistence after power loss. The production writer still requires flush and readback.

## Windows release checks

Two intact extractions launched through `Medznik.exe` in separate profiles. Version 1.0.1 read a copy of the position saved by 1.0.0 at station A. The reverse check used the same route. Results from both matched the control runs that stayed on one version. Both save files were 162 bytes long and matched by hash. Game reports, PCM fingerprints and lists of image names agreed at equivalent stages. This last comparison checks scene coverage only.

The [replay procedure](Tests.md) drives the game's own controls. It does not generate desktop input. It covered both languages, the four rulings and all four visits, the winter route, 4∶3, 16∶9 and 21∶9 viewports, four quality presets, DirectX 11 and 12, enlarged text, and recovery from a zero-filled or empty newest page. Each case used separate synthetic saves. There were no game crash reports in these profiles.

Nineteen 1.0.1 runs exercised 290,982 controller events including repeated inputs. All 267 PNGs passed CRC, resolution and image-decoding checks. All 19 stereo output files were present with 333,393,920 bytes of PCM in total. The reverse-compatibility check was a twentieth, separate 1.0.0 launch. It loaded a 1.0.1 copy and reached ruling 1. The matched timing comparison used four additional processes.

| Selection | Actual viewport | Preset |
|---|---|---|
| Full case, winter, fourth visit in Slovak and English | 1,440 × 810 | 2 |
| English controls, Slovak guide | 960 × 720, 1,120 × 480 | 0 |
| First observation and continuation | 1,024 × 576, 960 × 720 | 1 throughout, extra run at 3 for the first observation |
| Other rulings and return visits | 960 × 720, 1,024 × 576 | 1 |

A separate instrumented build exercised a held file, a changed page, a deliberately delayed write and a successful retry. Eight screenshots showed Slovak and English messages, controller prompts, a pending indicator and the return to play. Those diagnostic inputs and delay switches are absent from the regular game. There was no physical controller, power interruption, system shutdown, volume change, real monitor mode switch, screen-reader test, player study or manual Alt+F4 during these measurements.

### Checking a transfer without using a player profile

Set `$Old` and `$New` to the roots of freshly extracted 1.0.0 and 1.0.1 packages. Keep both versions separate and choose a new absolute `$Out` outside the project. Run in PowerShell from the 1.0.1 source directory. Use a single test at a time. These four runs create their own copies in `$Out`.

```powershell
$Replay = (Resolve-Path .\Tests\Replay.ps1).Path
$Test = @{ Width=1024; Height=576; Renderer='dx12'; Quality=1; Language='sk'; Audio=$true }
& $Replay @Test -Windows $Old -Output "$Out/Old" -Trial SaveAtA
& $Replay @Test -Windows $New -Output "$Out/New" -Trial SaveAtA
& $Replay @Test -Windows $New -Output "$Out/ToNew" -Trial ContinueA -Previous "$Out/Old"
& $Replay @Test -Windows $Old -Output "$Out/ToOld" -Trial ContinueA -Previous "$Out/New"
foreach ($File in 'North.sav','South.sav') {
    $First = (Get-FileHash -LiteralPath "$Out/ToNew/Profile/Saved/Fieldbook/$File").Hash
    $Other = (Get-FileHash -LiteralPath "$Out/ToOld/Profile/Saved/Fieldbook/$File").Hash
    if ($First -ne $Other) { throw 'Saved pages differ' }
}
```

## Four matched runs

A is the unmodified 1.0.0 Windows game. B is 1.0.1. Both use the normal launcher and built-in replay option. The order was A1, B1, B2, A2. Each process used a new local profile, DX12, Slovak, 1,024 × 576, quality level 1 and 100% render scale. The game used its own stereo mixer without the physical sound device. It ran offscreen at 30 fps. There were no desktop input events, image readbacks, artificial storage delays or additional internal timers in these runs.

[Each of the sixteen takes](Timing.md) repeats the same movement, audio offsets and input. The first four frames of each take, travel between takes, launch and shutdown are outside these numbers. Each row is wall time between two game-thread observations, including waiting and frame limiting. Values cannot be used to infer GPU time, time-to-photon, uncapped throughput, or how every player perceives a hitch.

The [six revision-changing actions](Checkpoint.md) were identified before recording. They are at shot/frame 3/10, 4/33, 5/32, 7/82, 9/158 and 11/44. Two comparison E inputs at 6/35 and 14/10 leave the revision unchanged. In these files the shot is numbered from one and the frame from zero. The observation after the action closes the labelled interval. The nine-interval window from two earlier to six later checks whether a delay moves to an adjacent frame. Its total shows elapsed time, the peak shows the largest gap, and the sum of absolute deviations from 1,000/30 ms shows irregularity.

A1 is paired with B1, A2 with B2. The median of differences can differ from the difference of medians. Medians use the mean of both central entries where necessary. Percentiles use nearest rank. Counts use strict thresholds. The four captures came from one system with uncontrolled driver caches. These two builds differ in feedback, storage and shader scheduling. This comparison measures the combined effect along a selected route.

| Numeric captures | Summaries |
|---|---|
| [A1](Measurements/A1.csv) · [B1](Measurements/B1.csv) · [B2](Measurements/B2.csv) · [A2](Measurements/A2.csv) | [Distribution](Measurements/intervals.csv) · [Action windows](Measurements/events.csv) · [Paired differences](Measurements/pairs.csv) |

## Čo sa zmenilo pri chôdzi a zameraní

Na jednom počítači sa pri dvanástich porovnateľných zápisoch zmenšil medián medzery medzi odčítaniami z 48,54 na 33,35 ms. Nasledujúci krok sa predtým často skracoval. V novom vydaní sú obe medzery bližšie k rytmu 30 snímok za sekundu. Čas celého deväťkrokového úseku zostal okolo 300 ms. Tento výsledok opisuje rovnomernosť zobrazenia z pohľadu hernej slučky. Hra v skúške mala obmedzenú frekvenciu.

Zmenu pri štarte, návrate do ponuky a ukončení hry sme posudzovali v [samostatnej skúške prípravy grafických stavov](Pipeline.md). Tá používa merací program a kontroluje aj nepriaznivé výsledky. Nasledujúce čísla z hrania pochádzajú priamo z bežných spustiteľných súborov verzií 1.0.0 a 1.0.1.

| Across both runs of each version | 1.0.0 (A) | 1.0.1 (B) |
|---|---:|---:|
| Intervals in 16 takes × 2 | 3,358 | 3,358 |
| Median at the 12 checkpoint inputs | 48.54090 ms | 33.34940 ms |
| Median of the next interval | 18.21755 ms | 33.32155 ms |
| Median at the four E inputs with no revision change | 33.34330 ms | 33.36410 ms |
| Median at the remaining 3,342 positions | 33.33400 ms | 33.33390 ms |
| Maximum in either run | 52.30180 ms | 35.42690 ms |
| Above 1,000/24 ms, all positions | 12 | 0 |
| Above 1,000/24 ms, at checkpoint inputs | 10 | 0 |
| Median peak within the nine-interval window | 48.54090 ms | 33.60005 ms |
| Median total of those nine intervals | 300.00275 ms | 300.02640 ms |
| Median total absolute deviation in the window | 31.24712 ms | 0.82155 ms |

All twelve matched checkpoint intervals were shorter in B. The median paired reduction was 15.17705 ms, ranging from 5.29890 to 19.04540 ms. The median reduction of a window peak was 15.02725 ms. The difference in the total duration of each window ranged from −0.20080 to +0.24040 ms. The observations support a steadier cadence at these inputs on this computer. They provide no estimate of increased frame rate. The two other threshold crossings occurred in A1 at 2/41 and 3/26.

## Independent timing check

Use Python 3.12 or newer from the project root. With the published numeric tables, this command recalculates the summaries without opening a game, recording or profile.

```powershell
python -I -B .\Tests\AcrossVersions.py --tables .\Docs\Measurements
if ($LASTEXITCODE) { throw 'Recheck the comparison' }
```

To record new measurements, use two intact extractions of the Windows releases. Set `$Old` and `$New` to the 1.0.0 and 1.0.1 directories containing `Medznik.exe`. Keep the two folders separate. Use a fresh `$Out` outside the games. The harness writes only test profiles there. This is a sequence of potentially demanding DX12 runs.

```powershell
$Replay = (Resolve-Path .\Tests\Replay.ps1).Path
$Capture = @{ Trial='Rushes'; Capture='Timing'; Language='sk'; Quality=1; Audio=$true
              Renderer='dx12'; Width=1024; Height=576 }
foreach ($Label in 'A1','B1','B2','A2') {
    $Folder = if ($Label.StartsWith('A')) { $Old } else { $New }
    & $Replay @Capture -Windows $Folder -Output "$Out/Runs/$Label"
}
python -I -B .\Tests\AcrossVersions.py --old $Old --new $New `
    --replays "$Out/Runs" --export "$Out/Measures"
if ($LASTEXITCODE) { throw 'Compare the captures' }
```

The comparison recognises the supplied release manifests. It checks all four controller summaries, the frame and audio offsets of all 16 cuts, recorded PCM bytes and both save pages before exporting numeric intervals and summaries. Fresh measurements will vary. Existing folders are not replaced.

The earlier [checkpoint study](Checkpoint.md) belongs to 1.0.0. Its extra diagnostic build expects the older game source. For exact reproduction use [the source and study at that revision](https://github.com/Ivan-Beneda/medznik/tree/dadf07440f63d25df6179f734f99d9cade651643). The published 1.0.1 comparison instead runs the ordinary packaged executables using the timing option.

## References

The design, implementation, tests and analysis were developed with OpenAI Codex assistance. Original credits and licences are in [the player notices](../Notices/Players.txt). Reference material was consulted on 29 December 2026.

- Epic documents [game-state persistence](https://dev.epicgames.com/documentation/en-us/unreal-engine/saving-and-loading-your-game-in-unreal-engine), [thread pools](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FQueuedThreadPool) and [PSO precaching](https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine). The integration uses a custom versioned writer.
- Microsoft documents the behaviour of [named mutexes](https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-createmutexw), [file sharing and creation](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew), [writes](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-writefile) and [full buffer flushes](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-flushfilebuffers).

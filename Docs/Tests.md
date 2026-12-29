# Overenie vydania / Release verification

**Windows x64 · 1.0.1** · [Ochrana pozície a aktuálne výsledky](Saves.md) / [Saving and current build checks](Saves.md)

[Príprava grafických stavov a ukončenie](Pipeline.md) / [Graphics and shutdown observations](Pipeline.md)

Nižšie je pôvodný protokol vydania 1.0.0 vrátane starších zistení z editora. Príkazy na skúšanie trás platia aj pre 1.0.1. Aktuálny príkaz `Tests/Native.ps1` spúšťa navyše skúšku `BookChecks` s vlastnými dočasnými pozíciami.

The observations below belong to **1.0.0**. Its replay commands also work with the current release. The current native suite adds a separate `BookChecks` executable, which creates fresh local test profiles next to the executable.

*Windows x64 · 1.0.0 · 29 December 2026*

## Čo presne sa skúšalo

Kontrola mala tri úrovne. Najprv bežali samostatné programy v C++ priamo proti výškovým údajom, pravidlám hry a zvukovému modulu. Potom nasledovali dve prejdenia vedené obrazom z editora. Pri nich agent čítal skutočné snímky a zadával postupnosť klávesov alebo ovládacích prvkov virtuálneho gamepadu. Presné súradnice riešenia pri navigácii nepoužíval. Záverečné skúšky používali spúšťač `Medznik.exe` z čerstvo rozbaleného archívu. Každý beh mal vlastný profil.

Tieto skúšky sú automatizované. Nezahŕňajú nezávislý test s hráčmi, fyzický gamepad, prístupnosť s čítačkou obrazovky, skutočný zvukový výstup konkrétnych reproduktorov ani výmenu grafickej karty. Pri snímaní zostalo okno hry skryté a všetok zvuk pochádza z herného mixu. Prepnutie režimu celoobrazovkového okna na skutočnom monitore sa týmto postupom neoveruje.

## 1. Inputs and standalone checks

From the repository root in PowerShell, set `$Out` to a **new directory outside the source and game**. Set `$Windows` to a fresh, complete extraction with `Medznik.exe` at its root. Set `$ArtPython` to a Python with NumPy and SciPy installed if running the optional geometry tests. See [Build](Build.md) for the developer toolchain.

```powershell
$ErrorActionPreference = 'Stop'
if (Test-Path -LiteralPath $Out) { throw 'Choose a new test folder' }
[IO.Directory]::CreateDirectory($Out) | Out-Null
python -I -B .\Tests\Assets.py
if ($LASTEXITCODE) { throw 'Asset check' }
& .\Tests\Native.ps1 -OutDirectory "$Out/Native" -Contacts
& $ArtPython -B .\Tests\Approaches.py
if ($LASTEXITCODE) { throw 'Route check' }
```

After the optional art pass in [Build](Build.md), the actual geometry may be combined with the native placement export. `$Work` must point at that workshop.

```powershell
& $ArtPython -B .\Tests\Contacts.py "$Work/Land" "$Work/Meshes" "$Out/Native/Contacts.csv"
if ($LASTEXITCODE) { throw 'Ground contact check' }
```

The standalone executables compile the same C++ world rules used by Unreal. Native itinerary input counts differ from the engine's controller events.

| Check | Release observations |
| --- | --- |
| Footing and ground contact | 144,088 scattering instances, 13,611 unobstructed trail samples. A separate mesh vertex check found ground contact on 15,195 stone placements. |
| Approaches | 68,840 dry shoulder samples. Twenty-four marked centrelines with a combined 2,256.7 m including shared sections, plus 20 checked foundations. |
| Plot and Traverse | 100,000 chart transforms, 27,307 clipped lines, 60 projection checks, 1,063 edge observations across 432 combinations. Sixteen centre-aim survey combinations intersected within 8 cm. Edge hits can move the estimated point by up to 4.46 m in these tests. |
| Suspension | 352 sediment comparisons over 498,872 simulation frames, both seasons, all eight stored progress combinations, manual and assisted modes at 10–240 Hz. |
| Listening | 2,697,600 stereo PCM frames, 26 event sounds, no queue overflow. Peak value 13,996 out of 32,767 in the test set. |
| Expedition | All four rulings and four subsequent visits, first save and restart, winter, both reel routes, 10,980 freight motion steps, 36,000 animal poses and 155,712 continuous precipitation paths. |
| Walk | 8,653 variable-step motion checks, 389 low rocks, 1,054 higher obstacles and 95 deflections. |

## 2. Replaying a packaged game

`Tests/Replay.ps1` starts the actual launcher with an offscreen render target, a new profile and an explicit rehearsal route. It sends simulated input through the game controller. The itinerary knows the route and can aim at a target. It keeps movement collisions, sight tests, dialogue requirements, challenge rules and save checks active. It advances several simulation steps between photos, waits for the image to settle and writes the engine's frame. Reported simulation time and metres describe the character's route. They are not estimates of a first playthrough.

The replay overrides its display size and sets a 30 fps limit. The player's stored window and frame-rate preferences can still appear in the settings menu. The proof uses `-NoSound` to avoid a physical output device. `-Audio` captures the real stereo callback instead at 32 kHz, signed 16-bit little-endian. No desktop inputs or microphone are used.

```powershell
$Replay = (Resolve-Path .\Tests\Replay.ps1).Path
$Common = @{ Windows=$Windows; Audio=$true }
& $Replay @Common -Output "$Out/Menu" -Trial Menus -Width 960 -Height 720 `
    -Renderer dx11 -Quality 0 -Language en
& $Replay @Common -Output "$Out/Wide" -Trial Menus -Width 1120 -Height 480 -Quality 0
& $Replay @Common -Output "$Out/Save" -Trial SaveAtA
& $Replay @Common -Output "$Out/Restore" -Trial ContinueA -Previous "$Out/Save" `
    -Width 960 -Height 720 -Language en -LargeText
& $Replay @Common -Output "$Out/Visit1" -Trial Afterword -Previous "$Out/Restore"
& $Replay @Common -Output "$Out/Rescue" -Trial Rescue -Renderer dx11 `
    -Width 960 -Height 720 -Language en
& $Replay @Common -Output "$Out/Visit2" -Trial Afterword -Previous "$Out/Rescue" `
    -Renderer dx11 -Width 960 -Height 720 -Language en
& $Replay @Common -Output "$Out/Spur" -Trial Alternative -LargeText
& $Replay @Common -Output "$Out/Visit3" -Trial Afterword -Previous "$Out/Spur" -Language en

& $Replay @Common -Output "$Out/HighDetail" -Trial SaveAtA -Quality 3 -LargeText

foreach ($Language in 'sk','en') {
    $Full = @{ Windows=$Windows; Audio=$true; Quality=2; Width=1440; Height=810; Language=$Language }
    & $Replay @Full -Output "$Out/Full-$Language" -Trial Full
    & $Replay @Full -Output "$Out/Winter-$Language" -Trial Winter -Previous "$Out/Full-$Language"
    & $Replay @Full -Output "$Out/Visit4-$Language" -Trial Afterword -Previous "$Out/Full-$Language"
}
```

Each run reports `result PASS`, resolution and selected quality. Look under `Profile/Saved/SurveyProof/<trial>` below each output folder for the report and frames. Visits and seasonal runs copy just the two game pages from a previously completed trial and verify them before launching. The original profiles are kept separate.

### Recovery fault injection

The normal save alternates between `North.sav` and `South.sav`. Writes use a generation check, full flush and byte-for-byte readback. The following two isolated continuations keep the earlier page and simulate either an empty or a fully zeroed newest page **only in a freshly created copy**. The production loader must find the older page, restore the first sight and reach the usual outcome. The harness checks the original pair by hash and requires subsequent writes to advance both slots. It does not use a normal player's save directory.

```powershell
& $Replay @Common -Output "$Out/Zeroed" -Trial ContinueA -Previous "$Out/Save" `
    -Renderer dx11 -InterruptedWrite Zeroed
& $Replay @Common -Output "$Out/Empty" -Trial ContinueA -Previous "$Out/Save" `
    -Language en -InterruptedWrite Empty
```

## 3. Captures and the film

The two movie routes record the same game and controller as the stills. `World/LocationReel.cpp` defines walking, optical movement, mechanical inputs and the in-game pages visited between cuts. Each shot advances by exactly 1/30 simulated second per rendered frame, with a matching offset in the stereo recording. The warm-up and travel between shots do not appear in the film. Capturing all 2,031 PNGs per language requires free disk space. Use the default `Contacts` mode to inspect every fifteenth frame first.

```powershell
foreach ($Language in 'sk','en') {
    $Movie = @{ Windows=$Windows; Quality=2; Width=1440; Height=810; Language=$Language; Capture='Frames' }
    $Autumn = "$Out/Rushes-$Language"
    $Winter = "$Out/Flurries-$Language"
    & $Replay @Movie -Output $Autumn -Trial Rushes
    & $Replay @Movie -Output $Winter -Trial Flurries -Previous "$Out/Full-$Language"
    python -I -B .\Tests\FrameCheck.py $Autumn $Winter
    if ($LASTEXITCODE) { throw 'Check audio offsets and rendered frames' }
    foreach ($Trial in "$Out/Full-$Language","$Out/Winter-$Language",$Autumn) {
        python -I -B .\Tests\Plates.py $Trial "$Out/Media"
        if ($LASTEXITCODE) { throw 'Check gallery files' }
    }
    foreach ($Edition in 'film','small','preview') {
        python -I -B .\Tests\Film.py $Autumn $Winter "$Out/Work-$Language-$Edition" `
            "$Out/Media/Film/medznik-$Edition.$Language.mp4" --edition $Edition
        if ($LASTEXITCODE) { throw 'Check the cut and encoding' }
    }
}
```

These media commands use an installed FFmpeg with libwebp, libx264 and AAC. Provide `--ffmpeg` with its executable path when needed. The plates exporter checks the RIFF and VP8 lengths before decoding each WebP. The main and smaller videos have identical cut points. The silent preview has its own short edit. `Film.py` verifies frame counts, audio length, MP4 index placement and delivery size. The full trailer uses cuts, short gain ramps between audio clips, a common gain adjustment and encoding. The in-game text comes from the current language. The [Slovak](medznik.sk.vtt) and [English](medznik.en.vtt) sidecars are optional. To repeat the independent check, copy them beside the encoded movies, then run with a Python environment containing Pillow and WebP support.

```powershell
Copy-Item -LiteralPath .\Docs\medznik.sk.vtt,.\Docs\medznik.en.vtt -Destination "$Out/Media/Film"
python -I -B .\Tests\Review.py "$Out/Media"
if ($LASTEXITCODE) { throw 'Check pictures, caption timing and media streams' }
```

The review opens every WebP through Pillow and reads the full image. It also checks MP4 atom order, stream characteristics, decoded frame and audio sample counts and caption intervals. Use `--early` for stills before recording either film or `--pictures` after both sets of stills.

## 4. Reading the timing sample

```powershell
& $Replay -Windows $Windows -Output "$Out/Timing1" -Trial Rushes -Capture Timing
& $Replay -Windows $Windows -Output "$Out/Timing2" -Trial Rushes -Capture Timing `
    -Width 1440 -Height 810 -Quality 2
python -I -B .\Tests\FrameCheck.py "$Out/Timing1" "$Out/Timing2"
if ($LASTEXITCODE) { throw 'Check timing sequence' }
python -I -B .\Tests\Pacing.py "$Out/Timing1" "$Out/Timing2" "$Out/TimingTables"
if ($LASTEXITCODE) { throw 'Check alignment of the two trials' }
```

The timing mode records a monotonic interval on the game thread while rendering the 16 shots. It omits the first four frames of each shot and performs no picture readback. It includes game update, sound production, the engine and the 30 fps cap. The 1,679 retained intervals exclude loading, cold startup, accelerated travel between shots and the end of the session. This is a frame-pacing observation on one machine. It cannot establish uncapped GPU throughput or a hardware requirement. The CSV contains a take label, frame index and interval in milliseconds only. The script checks order and missing rows. It reports the median and nearest-rank percentiles. The [paired tables](Timing.md) keep only numeric take ID, original frame index in the take and measured milliseconds.

## 5. Checking a set of profiles

Run this after the test processes close. It reads only the trial outputs one directory below `$Out`, skips directories without a `Profile` subdirectory and does not change saves. For a smaller set, omit `--require-all`.

```powershell
python -I -B .\Tests\ReplaySet.py $Out --require-all
if ($LASTEXITCODE) { throw 'Review replay coverage' }
```

This checks successful completion, restoration flags, the number of input events and captures, and the dimensions and chunk CRCs of every PNG. The strict mode requires all four outcomes and return visits. It also compares controller counts, motion, distances and findings for the menus, full route and winter in both languages. These checks complement the media decoder. A valid PNG checksum alone cannot tell whether a sign is legible or a foot touches the ground.

## 6. What was checked in this release

The following observations refer to the extracted Windows build unless explicitly marked as development work.

| Test | Result |
| --- | --- |
| Display and settings | English DX11 at 960 × 720, Slovak DX12 at 1120 × 480. Both opened the illustrated handbook, controller page, high contrast, 110% text and reduced motion. |
| First save | Slovak DX12 at 1024 × 576, medium settings. Logged a bearing at A, photographed the map and exited after 112.968 m. A separate highest-quality run also logged the first sight with enlarged text. |
| Reload in English | A fresh process resumed the Slovak save at 960 × 720, large text, completed the second sight and reached credits for the first ruling. |
| Three more decisions | The DX11 rescue route, DX12 alternate route and full DX12 evidence route reached three different rulings. Each of the four rulings was subsequently opened from a separate process to verify its own follow-up scene, dialogue or object. |
| Full route in both languages | Each DX12 run at 1440 × 810 used 35,782 controller events, 8,721 motion steps, 1,633.520 m, 12 observations and 16 finds. Sixty-four stills per language. |
| Winter in both languages | Two fresh processes loaded the completed cases. Each run recorded 31,930 events, 1,480.703 m, six readings and a three-station fix. Eleven stills per language. |
| Interrupted writes | Both synthetic faults restored the first observation, reached credits, advanced both pages through revision 16 and left the original two page hashes unchanged. |
| Clean art run | A new isolated workshop reproduced 124 mesh streams, one skin and 127 source textures byte-for-byte against the latest local source files, including the 60 pinned surface inputs. Grids, type metrics, loading image and icon also matched. Editor discovery retained 270 labels plus the associated skeleton. |
| Containers and ZIP | Cook completed with zero reported errors or warnings. The project pak and IoStore expanded to 1,948 and 1,832 items. All 271 project packages had a header/export pair and all seven loose game input hashes matched. The ZIP contained 79 files, with no findings in the configured pattern checks. |

### Development observations

Two earlier runs used the editor in game mode. An agent read actual rendered frames and supplied successive batches of keyboard or controller input without navigating from waypoint coordinates. The Slovak route reached credits after 1,244.535 m, including recovery from a real interrupted development session. The English route used simulated gamepad input and reached another ruling after 1,218.053 m, five observations and 15 finds. These guided UI checks are separate from physical device testing or an independent playtest.

A cold DX12 launch during development exposed a shadow-culling issue. The project now disables that batched culling mode. An early Windows archive also had a lighting inconsistency at the lodge. Replacing the one-time sky capture with two blended cubemaps improved the porch frame's whole-image Pillow L median from 7 to 41 on the 0–255 scale at 1024 × 576. The final editor comparison also measured 41. The first DX12 launch or exit can take longer while the engine and graphics driver prepare rendering pipelines.

The release was exercised on one Windows machine. Hardware diversity, a completely clean OS install, long-term driver behaviour, physical controller vibration, physical sound devices, screen readers and real monitor mode changes are outside the verified scope. The executable has no signing certificate. A source rebuild can produce different archive hashes because toolchain and timestamps vary.

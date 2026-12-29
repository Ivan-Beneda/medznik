# Terénny zápisník vývoja

*MEDZNÍK 1.0.0 · návrh, zdroje a skutočné obmedzenia · 28. a 29. decembra 2026*

English notes follow the Slovak field record.

## Ako ukázať smer bez stálej šípky

Prvý pohľad vedie cez vychodenú stopu k červenej streche. Od okna v chate je vidieť svetlo na stole. Rám vchodu, stopa na podlahe a kužeľ lampy tvoria tri odlišné pomôcky pri hľadaní kufríka. Pri návrate cez vodu sa strecha mení na orientačný bod. Na južnom brehu poskytuje podobnú oporu žltá konštrukcia lanovky.

Východiskom bola [prednáška Davida Shavera a Roberta Yanga o vedení hráča priestorom a svetlom](https://gdcvault.com/play/1025529/Level-Design-Workshop-Invisible-Intuition). Skúšky vedené obrazom z hry viedli k úprave sklonu chodníkov, ďalšej stope od B a upozorneniam pri strmom zráze. Zápisník uchováva poslednú úlohu, mapa dovoľuje pridať vlastnú značku a H vyvolá pomôcku. Hráč si sám rozhodne, kedy ju potrebuje.

## Čo sa skutočne meria

Pri zameriavaní otáčaš prístroj a priblížením meníš zorné pole. Obe dosky terča sa pretínajú vo zvislej osi. Lúč musí trafiť plochu aspoň jednej z nich a mať voľný priebeh nad terénom. Test so samotnou uhlovou toleranciou by omylom prijal aj bod tesne vedľa hrany. Záznam obsahuje azimut aj výškový uhol zaokrúhlený na stotinu stupňa.

[Prehľad americkej geodetickej služby](https://ngs.noaa.gov/INFO/history/theodolite.shtml) a [zbierka Smithsonian](https://americanhistory.si.edu/collections/object/nmah_758795) pomohli odlíšiť úlohu ďalekohľadu, osi, kruhu a značiek. Herný T-7 má vlastnú mechaniku, tvary aj stupnicu. Tretie stanovisko umožní vyrovnať nepresné zásahy. Polomer v mape je herná pomôcka. Nie je to odhad presnosti pre prácu v teréne.

## Dolina medzi jeseňou a prvým snehom

Základ je upravený výrez **DMR 5.0 © ÚGKK SR**, [zdroj](https://www.skgeodesy.sk/geoportal/inspire/udaje-stiahnutie/) a [licencia CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). V projekte Kóta vznikol prehľad prevzorkovaný po ôsmich metroch. `Art/Crop.py` overí kontrolný súčet tejto verzie a vezme z nej 969 × 785 vzoriek od stĺpca 432. Hra mení mierku aj prevýšenie. K prírodnému tvaru pridáva vlastné bralá, sutinové jazyky, vzdialené plány, brehy, stavby a chodníky. Sklená dolina je fiktívna. Mapa je určená výhradne pre hru.

[Skladba tatranských lesov](https://www.tanap.sk/lesy/) bola podkladom pre prechod od smrečín a smrekovcov ku kosodrevine a riedkym ostrovom vegetácie pod bralami. Zemepisná poloha jednotlivých druhov je výtvarnou interpretáciou. [Jesenné pozorovania kamzíkov](https://www.tanap.sk/zrataju-kamziky/) dali námet na vedľajšiu úlohu s optikou. Pri tvorbe siluety zvieraťa bol ďalšou pomôckou aj [prehľad fauny poľského TPN](https://tpn.gov.pl/zwierzeta). V hre sa pozoruje z diaľky. Kostra s 19 kosťami riadi pohyb nôh, chrbtice a hlavy.

Pri návrhu chaty a technického vybavenia pomohli [metodika Pamiatkového úradu SR](https://www.pamiatky.sk/fileadmin/documents/PAMIS/metodiky/B/07_Stavebna_cast_-_typologicke_druhy/Ludove_stavitelstvo.pdf) a [dejiny tatranských stredísk](https://www.vt.sk/stredisko/strediska/region/historia). Červená strecha aj žltá nákladná kabína patria do príbehu. Fiktívna trasa a spor o výstavbu nemajú zobrazovať konkrétnu lanovku, skutočné povolenie ani skutočných ľudí.

## Prečo má voda tri valce

Hráč pri stavidle mení prietok podľa štítka. Pri prameni má inú úlohu. Napustí tri valce, sleduje hladinu voči červenej značke a porovná usadeniny s kontrolnou vzorkou. Čítanie [USGS o zákale](https://www.usgs.gov/water-science-school/science/turbidity-and-water) pomohlo oddeliť viditeľnosť častíc od objemu vody. Hra zjednodušuje čas usádzania a používa viditeľnú vrstvu sedimentu ako stopu v príbehu. Takáto skúška nemôže potvrdiť bezpečnosť vody ani sama určiť pôvod znečistenia.

## Survey design and technical references

The core interaction is a sight through a physical instrument. Walk to a station, centre a survey signal, record a bearing, take another reading elsewhere and compare the two rays on paper. The inventory, field telephone and evidence journal present different interactions. Selecting an item changes what can be done in the valley. The record of the survey changes what can be filed. After a decision the same paths lead back to a changed site. A second survey exchanges autumn for snow and introduces a different target and observation requirement.

### 1. Bearings, map and relief

In `Source/Medznik/World/Sight.cpp` the projection uses `2 atan(tan(horizontal FOV / 2) / power)` for 1×, 6×, 12× and the unlockable 18× attachment. A hit tests the two intersecting planes of each real signal, then checks terrain clearance. Each station stores one bearing and elevation per target. Repeating a sight replaces that observation. Both angles are rounded to hundredths of a degree.

For each bearing the solver forms a unit normal to the recorded line. It fits the least-squares intersection of the normal equations. It rejects a nearly singular system, a point behind any instrument and an intersection beyond the playable area. The map shows a bounded search region that expands with weak crossing geometry or an inconsistent third line. It is a game aid. The [National Geodetic Survey account](https://ngs.noaa.gov/INFO/history/theodolite.shtml) and [geodetic instrument collection](https://americanhistory.si.edu/collections/object/nmah_758795) informed the interaction. The T-7 is an original design.

The starting heights are a modified **DMR 5.0 © ÚGKK SR** [download](https://www.skgeodesy.sk/geoportal/inspire/udaje-stiahnutie/) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The 969 × 785 crop comes from Kóta's resampled 8 m overview. The game changes horizontal and vertical scale, the lake basin, trails, shoulders, cliffs, distant skyline and local details. Elevation data, printed contours and measurements here are for a fictional scenario only. The [Epic landscape guide](https://dev.epicgames.com/documentation/unreal-engine/landscape-technical-guide-in-unreal-engine) informed the study of grid dimensions. This scene uses generated mesh sections and a shared CPU elevation query so an instrument reading, walking surface and contour chart can be checked together.

### 2. Paper, metal and line of sight

The strongest cues at the trailhead are the converging path and red roof. Further along the shore the yellow cable cage and vertical signal boards serve as visible goals. [David Shaver and Robert Yang at GDC 2018](https://gdcvault.com/play/1025529/Level-Design-Workshop-Invisible-Intuition) informed this use of framing and lighting. Image-guided trials led to changes in the approach from station B, slope feedback, gamepad prompts and compass marks. The two-language field guide, a temporary hint, optional large print, high contrast, sound captions, aim assistance and reduced motion draw on [Xbox 101 on text](https://learn.microsoft.com/en-gb/xbox/accessibility/xbox-accessibility-guidelines/101) and [Xbox 117 on motion](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/117). No accessibility certification is claimed.

The HUD is a native Unreal Canvas pass. `Print/Folio.cpp` places text using the smaller of the vertical and horizontal scale factors with measured glyph advances. `Print/Atlas.cpp` draws bearings and marks on a generated paper chart. `Print/Finder.cpp` masks the scope and displays azimuth, elevation and optical power. The field journal and equipment use two separately typeset pages, while the sluice, sample cylinders, telephone and marker retain their own physical controls. The water puzzle deliberately distinguishes volume, settled material and visible clarity. [USGS on turbidity](https://www.usgs.gov/water-science-school/science/turbidity-and-water) informed the distinction. Its simplified settling comparison is a story clue, with no validity as a test of drinking water or pollutant origin.

### 3. Light, water and weather

The cast of the autumn sky comes from [Qwantani](https://polyhaven.com/a/qwantani_late_afternoon_puresky) and the weather front from [Kloofendal](https://polyhaven.com/a/kloofendal_misty_morning_puresky). `Art/Weather.py` builds the visible dome. `Source/MedznikWorkshop/SurveyPressCommandlet.cpp` derives two illumination cubemaps from those panoramas. The movable sky light blends between specified cubemaps. An earlier capture taken during a cold packaged launch left the porch far too dark. The final path keeps the light independent of that capture and coordinates the sunlight with the visible disc. See [Epic's sky light guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-lights-in-unreal-engine) and [SetCubemapBlend](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/USkyLightComponent/SetCubemapBlend).

The DX12 configuration enables [Lumen](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-global-illumination-and-reflections-in-unreal-engine), distance fields and [virtual shadow maps](https://dev.epicgames.com/documentation/en-us/unreal-engine/virtual-shadow-maps-in-unreal-engine). The active features depend on hardware, rendering API and quality. The game limits the [PSO preparation pool](https://dev.epicgames.com/documentation/unreal-engine/pso-precaching-for-unreal-engine) and disables batched non-Nanite virtual-shadow culling after a development device hang. These are project settings. The lake uses the [Single Layer Water model](https://dev.epicgames.com/documentation/en-us/unreal-engine/single-layer-water-shading-model-in-unreal-engine).

The silhouettes of spruce, larch and dwarf pine follow the transitions described by [TANAP](https://www.tanap.sk/lesy/). [Chamois observations](https://www.tanap.sk/zrataju-kamziky/) motivated a wildlife survey with a handheld scope. The model carries a 19-bone rig. The movement of a herd and the sky are artistic interpretations. `World/Flurry.cpp` wraps rain and snow in world-aligned cells with fading edges, adjusts the drift and fall speed and masks sheltered space beneath roofs and inside the moving cage. Frost also changes the roofing meshes, ground and vegetation.

### 4. Sound from the valley

The four [OpenAI Sound ambience loops](../Art/Ambience/Ambience.md) are synthetic stereo audio. Stove, forest, gust and shoreline levels respond to shelter, weather, the water and the instrument. The hoist, phone, instruments, steps and sampling rig produce additional sound in `World/Foley.cpp` and `World/Listening.cpp`. `FieldWave.cpp` feeds Unreal's [procedural sound wave](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/USoundWaveProcedural) and can render the same callback directly to a private test buffer. The film uses this game mix. There is no recorded dialogue or music track.

### Provenance

OpenAI Codex assisted with research, modelling scripts, original graphic work, code, writing, tests and documentation. [Player notices](../Notices/Players.txt), [material sources](../Art/SurfaceSources.csv) and [type sources](../Art/Type/Sources.csv) list the inputs and licences. The setting, people and 1978 case are fictional. The design references above are research links. Their images and text are not bundled in the game.

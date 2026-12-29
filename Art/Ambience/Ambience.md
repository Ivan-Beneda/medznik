# Medzník · Zvuky doliny / Valley ambience

28. 12. 2026 · Four original environments generated using OpenAI Sound. Sound design, editing and checks used AI assistance. These are synthetic takes. They do not document a real field session. No voice, score or sample library is used in the four layers.

Vietor v smrekovcoch, voda pri brehu, nárazy vetra v sedle a drevená izba pri kachliach vznikli samostatne. Každá vrstva sa môže opakovať nezávisle. Miesto opakovania leží uprostred súvislej nahrávky. Pôvodný koniec a začiatok spája prelínanie vnútri súboru.

| Stem | Sound direction | Source | Loop | RMS dBFS | Peak dBFS |
| --- | --- | ---: | ---: | ---: | ---: |
| Larch | A sheltered slope in late autumn. Wind brushes conifer branches at a distance. | 46 s | 41.5 s | −31.00 | −15.67 |
| Shore | A glacial lake from a low shore with clear ripples and isolated water drops. | 43 s | 37.5 s | −32.50 | −11.20 |
| Squall | A saddle above the tree line. Gusts pass between granite outcrops and tiny grains of sleet brush the stone. | 54 s | 47 s | −28.00 | −8.52 |
| Stove | A small timber room with an iron stove. Damped fire, cooling metal and a settling wooden floor. | 42 s | 37 s | −33.00 | −13.35 |

## Production

A fixed listening position, uneven movement and consistent opening and closing energy were requested for each layer. Source WAV files were 48 kHz stereo. The four finished files use little-endian 16-bit stereo PCM, 32,000 frames per second. Together they contain 163 seconds of sound.

`MakeAmbience.py` processes a stereo take with Python 3, NumPy and FFmpeg. Use a new destination, for example `python MakeAmbience.py Larch my-source.wav Larch.wav`. The inputs to this step are separate takes, not the finished loops. It does not call any service.

The filter removes DC drift and limits the top end before resampling. Processing combines mid and side channels with a per-scene gain. A stereo-linked envelope attenuates the closest water drops and metal impacts. An equal-power blend joins the two tails, then a short search around the middle finds a low-discontinuity wrap point. Both channels share the same cut. A final dither precedes PCM quantisation.

A listening pass checked the transition and the crossfade within each file. At the file wrap the largest jump in either channel was smaller than the median adjacent-sample change on that stem. Peak figures above are sample peaks before engine compression. None of these measurements describes the final mix at the listener.

## PCM WAV SHA-256

- `Larch.wav` · `ef782f79ab23410dc69c2ac44831f9ea7eb3a4f10f869a9a6c40fab3a92dd233`
- `Shore.wav` · `0d806fc71a4375368bfb3bbd9d7d47f590c61e4c04b268922c7653af936661b3`
- `Squall.wav` · `d0dec11bba98c4d224dd3b17e5ba0ec9dfa716a074806c601d4e679423b900e6`
- `Stove.wav` · `35e324215d0c685fd1678258e4c89a089265bbccd69254f45be1d487fbbbeb70`

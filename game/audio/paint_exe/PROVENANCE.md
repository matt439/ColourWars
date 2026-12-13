# Paint.exe audio provenance

The original set was produced on 2026-10-14 for POL#22. The runtime bank uses exports of the listed masters.
The game ships 99 accepted masters and 16 additional masters pending attended listening. On 2026-11-05 the author accepted the original set's in-game hooks and mix (POL#23) and waived the listening and release checks (ROAD#3), which were not performed.
[acceptance.json](acceptance.json) records the author's response and the exact accepted master hashes.
Every source is retained and hashed in [sources.json](sources.json). Every exported wave
has the record below and a hash in [cues.json](cues.json). No legacy audio was used.

The source recordings use CC0 1.0. Source redistribution and bundling in a release/bank
are permitted by each source's recorded licence. No attribution is required; voluntary
credits are retained here and in NOTICE. Original ColourWars arrangements and edit recipes
were authored with Codex; repository-original production code and arrangements use the
repository MIT licence. Source recordings retain their CC0 terms. No human recording
by the repository author is claimed.

Exports: PCM signed 16-bit, 44.1 kHz; music stereo, effects mono except room/ambient beds.
The bank build encodes music as MS-ADPCM (512-frame, 524-byte stereo blocks); full-file
loops add at most 511 derived boundary frames. Effects remain PCM. Runtime export hashes,
padding and decoded checks are in scripts/audio/runtime-bank.json. Each project retains source excerpts, pitches,
layer timings, filters, gains, fades and loop edits in its recipe and renderer.

## Recorded sources

### bsb_brush

- Creator: Joseph SARDIN.
- Source: [bsb_brush](https://bigsoundbank.com/brush-s1961.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_brush.wav](foley/sources/bsb_brush.wav).
- SHA-256: `0ed59df35ecd431cbf59be2388999fc3bb6823a71142ef220db68bf288851ffb`.

### bsb_bubbles

- Creator: Joseph SARDIN.
- Source: [bsb_bubbles](https://bigsoundbank.com/water-bubble-2-s0183.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_bubbles.wav](foley/sources/bsb_bubbles.wav).
- SHA-256: `d889b5024792c8f7abe1a4f3e3551f1e2a430baa6a221917b276d2abc11316eb`.

### bsb_chair

- Creator: Joseph SARDIN.
- Source: [bsb_chair](https://bigsoundbank.com/chair-s0666.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_chair.wav](foley/sources/bsb_chair.wav).
- SHA-256: `13abaf29fc0e189d760b9307a465a2f2f59ac898efa3693561d2bd1d65512988`.

### bsb_drips

- Creator: Joseph SARDIN.
- Source: [bsb_drips](https://bigsoundbank.com/drops-of-water-3-s1386.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_drips.wav](foley/sources/bsb_drips.wav).
- SHA-256: `7a269cae051356e33c6607b5e7b6ebc2af7ca1f0b559f3d1cb9f8df2c1c01c23`.

### bsb_extractor

- Creator: Joseph SARDIN.
- Source: [bsb_extractor](https://bigsoundbank.com/air-extractor-s1032.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_extractor.wav](foley/sources/bsb_extractor.wav).
- SHA-256: `ff230141810a7cabf4a5b84fef229d5c2387728a551707d92a815aee38425c7b`.

### bsb_fan

- Creator: Joseph SARDIN.
- Source: [bsb_fan](https://bigsoundbank.com/electric-fan-1-s0078.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_fan.wav](foley/sources/bsb_fan.wav).
- SHA-256: `719a268f568863167537c9ea4cd97601a0a0679ae7dd5f84082009ae8da80c94`.

### bsb_long_spray

- Creator: Joseph SARDIN.
- Source: [bsb_long_spray](https://bigsoundbank.com/long-spray-s0043.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_long_spray.wav](foley/sources/bsb_long_spray.wav).
- SHA-256: `a79a8a9d6175604781706fb1f2c9bc1b4f0980fc8ebd18c8e0519ba6dcf4f0a1`.

### bsb_marker

- Creator: Joseph SARDIN.
- Source: [bsb_marker](https://bigsoundbank.com/marker-indelible-marker-s0220.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_marker.wav](foley/sources/bsb_marker.wav).
- SHA-256: `5256ad0d4af87f5811edfb20176b28f5c54ba655c3b0f7c6e15a63b49cae5b21`.

### bsb_pc_fan

- Creator: Joseph SARDIN.
- Source: [bsb_pc_fan](https://bigsoundbank.com/computer-2-ventilation-s0126.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_pc_fan.wav](foley/sources/bsb_pc_fan.wav).
- SHA-256: `b65f8bc701b0f9115bb5fa1aa86d1b648e8d8e59c7792ec29aebec5b5c2988d2`.

### bsb_sigh

- Creator: Joseph SARDIN.
- Source: [bsb_sigh](https://lasonotheque.org/soupirer-par-la-bouche-s1405.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_sigh.wav](foley/sources/bsb_sigh.wav).
- SHA-256: `699be942133d491abebe231d8dd8e4f81d0b87cb5648aadd06817b22b084665f`.

### bsb_small_splash_1

- Creator: Joseph SARDIN.
- Source: [bsb_small_splash_1](https://bigsoundbank.com/splash-small-1-s1529.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_small_splash_1.wav](foley/sources/bsb_small_splash_1.wav).
- SHA-256: `fd7504403d6c176b598c0023cb7f6e5dcbbf6176b5ad9742fece4ef07237244f`.

### bsb_small_splash_3

- Creator: Joseph SARDIN.
- Source: [bsb_small_splash_3](https://bigsoundbank.com/splash-small-3-s1531.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_small_splash_3.wav](foley/sources/bsb_small_splash_3.wav).
- SHA-256: `ac3ccb7e910a71e7298f29eeb33166166b1e83ce1ba61861b2d07a1fcb4acc04`.

### bsb_small_splash_6

- Creator: Joseph SARDIN.
- Source: [bsb_small_splash_6](https://bigsoundbank.com/splash-small-6-s1534.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_small_splash_6.wav](foley/sources/bsb_small_splash_6.wav).
- SHA-256: `abc547867935109ae7e91e6d0b43f27b2427e749e4b90932532f1f57b8959c82`.

### bsb_sponge

- Creator: Joseph SARDIN.
- Source: [bsb_sponge](https://bigsoundbank.com/sponge-and-foam-s0778.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_sponge.wav](foley/sources/bsb_sponge.wav).
- SHA-256: `3836d02553490b3bc3bec055e083aeef4bf6768d2d5bf68ccff589226b01ab92`.

### bsb_spray

- Creator: Joseph SARDIN.
- Source: [bsb_spray](https://bigsoundbank.com/spray-s0048.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_spray.wav](foley/sources/bsb_spray.wav).
- SHA-256: `19b71d6507f8f8429a84746c2cb2f5f05de636368517612b063c753cae24fc82`.

### bsb_whiteboard

- Creator: Joseph SARDIN.
- Source: [bsb_whiteboard](https://bigsoundbank.com/whiteboard-marker-s0807.html).
- Licence: [CC0-1.0](https://bigsoundbank.com/licenses.html).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/bsb_whiteboard.wav](foley/sources/bsb_whiteboard.wav).
- SHA-256: `efb158108cc04873f4794053997e83a2f59e17644a13794bb352dab8612e6151`.

### interface.owlish.flip

- Creator: OwlishMedia (owlstorm).
- Source: [Impacts/flip.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [interface/sources/flip.wav](interface/sources/flip.wav).
- SHA-256: `6417ec2df1c35cc59b4da67af03b854d015165721e434e3afe2fb23db65cebd5`.

### interface.owlish.mouse

- Creator: OwlishMedia (owlstorm).
- Source: [Technology/mouse-clicks-scrolls.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [interface/sources/mouse.wav](interface/sources/mouse.wav).
- SHA-256: `dd77764a64af240e57f15a822f48704c961008cced14a531388768c6ba15f6a8`.

### music.ukulele.A4

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.A4](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/A4.wav](music/sources/ukulele/samples/A4.wav).
- SHA-256: `429f53c747c1ef547f7d5b802bb3ada653105f41504fd7192eb4912d772e3cd6`.

### music.ukulele.A5

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.A5](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/A5.wav](music/sources/ukulele/samples/A5.wav).
- SHA-256: `b5074361436e208b801a786397d936983954a599eb240bea6c707536f8bc3a09`.

### music.ukulele.B4

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.B4](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/B4.wav](music/sources/ukulele/samples/B4.wav).
- SHA-256: `f1f6e6d775473739089aa6aee00bbf498565c5572a0928b0c0bca75567273f53`.

### music.ukulele.C#5

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.C#5](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/C#5.wav](music/sources/ukulele/samples/C#5.wav).
- SHA-256: `2793bc5c66dedaf7397c48f11c8cbe25d60fcdbbf1821a84c3445cb0ce446df7`.

### music.ukulele.C4

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.C4](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/C4.wav](music/sources/ukulele/samples/C4.wav).
- SHA-256: `8e3417d3ce2e9cb9848f6d887669f5b259a4a261ade531bf5d437a6d510323f2`.

### music.ukulele.C6

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.C6](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/C6.wav](music/sources/ukulele/samples/C6.wav).
- SHA-256: `a13b5f4ea48508ebad9f0aef6ba44c9d9f8691273fdf4195d7bb0145d7320bd4`.

### music.ukulele.D#5

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.D#5](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/D#5.wav](music/sources/ukulele/samples/D#5.wav).
- SHA-256: `06a4a54c251ba43eab4f82618bae958907c7d8792bfee559a599cb56296eb114`.

### music.ukulele.D4

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.D4](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/D4.wav](music/sources/ukulele/samples/D4.wav).
- SHA-256: `02e3306ffec64c77367a433fa7349fb61ec86bc26fea2b8dcd738d65340f5f7b`.

### music.ukulele.E4

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.E4](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/E4.wav](music/sources/ukulele/samples/E4.wav).
- SHA-256: `0be6e08e7ff3ac9e16c5df9015f84007a981730bd4d1c13bb03ed36461bff608`.

### music.ukulele.F#4

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.F#4](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/F#4.wav](music/sources/ukulele/samples/F#4.wav).
- SHA-256: `1456e243f501205c59b3cebbb7a0d165c76889ecd231282bb27a2fd358c04165`.

### music.ukulele.F5

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.F5](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/F5.wav](music/sources/ukulele/samples/F5.wav).
- SHA-256: `bd0fe4813d71ef72501f64dbdd431a6ce01aa7f9a26228327d8477cc23d1decf`.

### music.ukulele.G4

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.G4](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/G4.wav](music/sources/ukulele/samples/G4.wav).
- SHA-256: `24879ab753503f06d76785620f2a5927543c455d521200aadc1e82646660003f`.

### music.ukulele.G5

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.G5](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/G5.wav](music/sources/ukulele/samples/G5.wav).
- SHA-256: `aa8143aa8f7af79b2316e0aa45ccb26e868570917c4f0ba690069958a52b5d49`.

### music.ukulele.body_tap

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.body_tap](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/body-tap.wav](music/sources/ukulele/samples/body-tap.wav).
- SHA-256: `679140f0ac65656b61abf25e84ee358ebe5712b36e8cd5c5f999f64f0418d8c4`.

### music.ukulele.chuck

- Creator: Mateusz Dąbrowski / FreePats.
- Source: [music.ukulele.chuck](https://github.com/freepats/ukulele1/releases/download/2026-08-11/Ukulele-SFZ%2BWAV-20260811.7z).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/ukulele/samples/chuck.wav](music/sources/ukulele/samples/chuck.wav).
- SHA-256: `f3359f5d170387d55d1ba48af7d3d47bb416b0d882f225968f3c274a43fe5971`.

### music.vcsl.bongo_1

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.bongo_1](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Membranophones/Struck%20Membranophones/Bongos/BongoH_Hit1_v2_rr1_Mid.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/BongoH_Hit1_v2_rr1_Mid.wav](music/sources/vcsl/BongoH_Hit1_v2_rr1_Mid.wav).
- SHA-256: `dd9b6239a151702966a995937f74ac022c9bb950c967277fbd16beaced0c9e1a`.

### music.vcsl.bongo_2

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.bongo_2](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Membranophones/Struck%20Membranophones/Bongos/BongoH_Hit1_v2_rr2_Mid.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/BongoH_Hit1_v2_rr2_Mid.wav](music/sources/vcsl/BongoH_Hit1_v2_rr2_Mid.wav).
- SHA-256: `03d4653d70e2180643872da4ebb94845f4da81b8d8f9ba2c7df3a611bd9d65ac`.

### music.vcsl.cajon_high_1

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.cajon_high_1](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Idiophones/Struck%20Idiophones/Cajon/Cajon_hit2_mp_rr1.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Cajon_hit2_mp_rr1.wav](music/sources/vcsl/Cajon_hit2_mp_rr1.wav).
- SHA-256: `aa8836ba7ff3f79a4e6ce82b8a42e0c17321fd44300403a05a47012a5173bfc9`.

### music.vcsl.cajon_high_2

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.cajon_high_2](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Idiophones/Struck%20Idiophones/Cajon/Cajon_hit2_mp_rr2.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Cajon_hit2_mp_rr2.wav](music/sources/vcsl/Cajon_hit2_mp_rr2.wav).
- SHA-256: `802697b43b68b32c37e717367871164c22508d0baa7310582abbd44ed168756c`.

### music.vcsl.cajon_low_1

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.cajon_low_1](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Idiophones/Struck%20Idiophones/Cajon/Cajon_hit1_mp_rr1.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Cajon_hit1_mp_rr1.wav](music/sources/vcsl/Cajon_hit1_mp_rr1.wav).
- SHA-256: `4103c4a847a8cc8860b9449ef26619b56825e972f1bfa0427bdd3f5e36ca81aa`.

### music.vcsl.cajon_low_2

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.cajon_low_2](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Idiophones/Struck%20Idiophones/Cajon/Cajon_hit1_mp_rr2.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Cajon_hit1_mp_rr2.wav](music/sources/vcsl/Cajon_hit1_mp_rr2.wav).
- SHA-256: `f28fcadf95557619fe9f8a1b8ad1af511fbccba67608960c7b2a78040f03f01e`.

### music.vcsl.clap_1

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.clap_1](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Idiophones/Struck%20Idiophones/Claps/Clap_rr1.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Clap_rr1.wav](music/sources/vcsl/Clap_rr1.wav).
- SHA-256: `4c9f3fe4a34733b9be6ed9ce5e5aad48b19c1029ae9c6dd1b96294a847539e3f`.

### music.vcsl.clap_2

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.clap_2](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Idiophones/Struck%20Idiophones/Claps/Clap_rr2.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Clap_rr2.wav](music/sources/vcsl/Clap_rr2.wav).
- SHA-256: `5ae64e838b76d0658cc541f07c3c7dcfd4b08815a915f32843a8279bf2c33b9a`.

### music.vcsl.clap_3

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.clap_3](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Idiophones/Struck%20Idiophones/Claps/Clap_rr3.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Clap_rr3.wav](music/sources/vcsl/Clap_rr3.wav).
- SHA-256: `e8c13dc41f31b479f8e3ec49e9dfc49c17d299cce36eedb657fe170f0e6fcb44`.

### music.vcsl.claves

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.claves](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Idiophones/Struck%20Idiophones/Claves/Claves1_Hit_v1_rr1_Mid.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Claves1_Hit_v1_rr1_Mid.wav](music/sources/vcsl/Claves1_Hit_v1_rr1_Mid.wav).
- SHA-256: `19379cc794b9e50d4dc55200238e27091bedab63b7370eb625490c7a96631b34`.

### music.vcsl.piano_C2

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.piano_C2](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Chordophones/Zithers/Upright%20Piano%2C%20Yamaha/Sustains/Upright1_Sus_C2_vl1_rr1.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Upright1_Sus_C2_vl1_rr1.wav](music/sources/vcsl/Upright1_Sus_C2_vl1_rr1.wav).
- SHA-256: `355a8143f827a30f58f1a5102b9f3b980bd743ab0e22009e016ff237781e8d01`.

### music.vcsl.piano_C3

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.piano_C3](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Chordophones/Zithers/Upright%20Piano%2C%20Yamaha/Sustains/Upright1_Sus_C3_vl1_rr1.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Upright1_Sus_C3_vl1_rr1.wav](music/sources/vcsl/Upright1_Sus_C3_vl1_rr1.wav).
- SHA-256: `a22976e015b2a4826bd67512eb9b62cc734cc6ef790255f37b683bf56cfe0256`.

### music.vcsl.piano_C4

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.piano_C4](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Chordophones/Zithers/Upright%20Piano%2C%20Yamaha/Sustains/Upright1_Sus_C4_vl1_rr1.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Upright1_Sus_C4_vl1_rr1.wav](music/sources/vcsl/Upright1_Sus_C4_vl1_rr1.wav).
- SHA-256: `4c8ae105fe25cee84c27b61a92a863bd0bb1ed05b40561d2c99557dd2cd598b5`.

### music.vcsl.piano_G1

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.piano_G1](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Chordophones/Zithers/Upright%20Piano%2C%20Yamaha/Sustains/Upright1_Sus_G1_vl1_rr1.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Upright1_Sus_G1_vl1_rr1.wav](music/sources/vcsl/Upright1_Sus_G1_vl1_rr1.wav).
- SHA-256: `0bebce51b44d51d1085c76da67e14a0118a386fa364bbc590e250ab4e3b8e188`.

### music.vcsl.piano_G2

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.piano_G2](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Chordophones/Zithers/Upright%20Piano%2C%20Yamaha/Sustains/Upright1_Sus_G2_vl1_rr1.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Upright1_Sus_G2_vl1_rr1.wav](music/sources/vcsl/Upright1_Sus_G2_vl1_rr1.wav).
- SHA-256: `9205ca35e2da43b3957b01c437294a24ab3c062ed9b58203b63ad95f4e15461f`.

### music.vcsl.piano_G3

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.piano_G3](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Chordophones/Zithers/Upright%20Piano%2C%20Yamaha/Sustains/Upright1_Sus_G3_vl1_rr1.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Upright1_Sus_G3_vl1_rr1.wav](music/sources/vcsl/Upright1_Sus_G3_vl1_rr1.wav).
- SHA-256: `1a261431459446c02407c810728e99787dba814c1c8ea4de3696a30b9d15facf`.

### music.vcsl.piano_G4

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.piano_G4](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Chordophones/Zithers/Upright%20Piano%2C%20Yamaha/Sustains/Upright1_Sus_G4_vl1_rr1.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Upright1_Sus_G4_vl1_rr1.wav](music/sources/vcsl/Upright1_Sus_G4_vl1_rr1.wav).
- SHA-256: `c826915b7d06f9a40f76e79f7038c05554260e964372c8cc47c4fbbb0b8e849f`.

### music.vcsl.shaker_down_1

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.shaker_down_1](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Idiophones/Struck%20Idiophones/Shaker%2C%20Small/Mid_ShakerDouble_Down_rr1.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Mid_ShakerDouble_Down_rr1.wav](music/sources/vcsl/Mid_ShakerDouble_Down_rr1.wav).
- SHA-256: `0df7c271e1dba4de7304f7df81886390dd9ae698bfdd6df570026af4f2223574`.

### music.vcsl.shaker_down_2

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.shaker_down_2](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Idiophones/Struck%20Idiophones/Shaker%2C%20Small/Mid_ShakerDouble_Down_rr2.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Mid_ShakerDouble_Down_rr2.wav](music/sources/vcsl/Mid_ShakerDouble_Down_rr2.wav).
- SHA-256: `1bf11b6a055ace8b6fbe2c158f7bea449c91e4d72f97b9464b4856184aaf186d`.

### music.vcsl.shaker_up_1

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.shaker_up_1](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Idiophones/Struck%20Idiophones/Shaker%2C%20Small/Mid_ShakerDouble_Up_rr1.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Mid_ShakerDouble_Up_rr1.wav](music/sources/vcsl/Mid_ShakerDouble_Up_rr1.wav).
- SHA-256: `69a10776db0b838bc6555be2dbdb41e1521bb28bba2e89963d1bf779bfb5b61f`.

### music.vcsl.shaker_up_2

- Creator: Versilian Studios LLC / Sam Gossner.
- Source: [music.vcsl.shaker_up_2](https://raw.githubusercontent.com/sgossner/VCSL/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/Idiophones/Struck%20Idiophones/Shaker%2C%20Small/Mid_ShakerDouble_Up_rr2.wav).
- Licence: [CC0-1.0](https://github.com/sgossner/VCSL/blob/c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e/LICENSE).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [music/sources/vcsl/Mid_ShakerDouble_Up_rr2.wav](music/sources/vcsl/Mid_ShakerDouble_Up_rr2.wav).
- SHA-256: `661f7591bf5fc77d8b69c61bd52425af20d0f5692bdd2f68c74a684c5f02d26d`.

### owlish_breath

- Creator: OwlishMedia (owlstorm).
- Source: [Human/breath-male.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_breath.wav](foley/sources/owlish_breath.wav).
- SHA-256: `c9ea7de66b81db868f6a42564c0b619d0d4e00d1a9df247b4dcf0ede17f0ede8`.

### owlish_footstep1

- Creator: OwlishMedia (owlstorm).
- Source: [Footsteps/step1.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_footstep1.wav](foley/sources/owlish_footstep1.wav).
- SHA-256: `8d8368cbd27d6e1c5972c6dba1f1f56ddeaa8756a01ce6d779c0ba23def3b702`.

### owlish_footstep2

- Creator: OwlishMedia (owlstorm).
- Source: [Footsteps/step2.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_footstep2.wav](foley/sources/owlish_footstep2.wav).
- SHA-256: `abc8c898d5ca6a2c76ae4b937e1947a4a08f3c5702d55d7dd7760628a15226f4`.

### owlish_fruit1

- Creator: OwlishMedia (owlstorm).
- Source: [Impacts/fruit1.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_fruit1.wav](foley/sources/owlish_fruit1.wav).
- SHA-256: `f48f9caf344bbfc58415f7255b0f1f99d6ec789352592ae9be9aa0797e9b1e5b`.

### owlish_fruit2

- Creator: OwlishMedia (owlstorm).
- Source: [Impacts/fruit2.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_fruit2.wav](foley/sources/owlish_fruit2.wav).
- SHA-256: `78a11d5c51ac87835b3d4ac05175a3024d57403af79a555960065f32443a5ef8`.

### owlish_fruit3

- Creator: OwlishMedia (owlstorm).
- Source: [Impacts/fruit3.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_fruit3.wav](foley/sources/owlish_fruit3.wav).
- SHA-256: `323f252f328b61b3361f5f51cf4f8c07bc59a0bab0060457a48b45556f8fb4ca`.

### owlish_metal_clank

- Creator: OwlishMedia (owlstorm).
- Source: [Impacts/clamour1.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_metal_clank.wav](foley/sources/owlish_metal_clank.wav).
- SHA-256: `b016d0ba5799758a4c987c67597b90f508ebe3a32e919ba5da2e7f05ce789d39`.

### owlish_paper_crumple1

- Creator: OwlishMedia (owlstorm).
- Source: [Paper/crumples1.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_paper_crumple1.wav](foley/sources/owlish_paper_crumple1.wav).
- SHA-256: `564f3538593a4d174517e2970637efa82584001aef3e8e1bf61595e4e2c3322f`.

### owlish_paper_crumple2

- Creator: OwlishMedia (owlstorm).
- Source: [Paper/crumples2.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_paper_crumple2.wav](foley/sources/owlish_paper_crumple2.wav).
- SHA-256: `520b0845971ba1ef115d6efbf91bf8edb2e3896ee8abeaf5d89743d196b2aef9`.

### owlish_paper_flips1

- Creator: OwlishMedia (owlstorm).
- Source: [Paper/paper-sketchbook-page-flips-1.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_paper_flips1.wav](foley/sources/owlish_paper_flips1.wav).
- SHA-256: `880a7342ca3e4e6e12260e0f64b1846e3e74618e4a10e2315b89243a505bbcdc`.

### owlish_paper_flips2

- Creator: OwlishMedia (owlstorm).
- Source: [Paper/paper-sketchbook-page-flips-2.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_paper_flips2.wav](foley/sources/owlish_paper_flips2.wav).
- SHA-256: `13a71add44b38991b2c15e6dee3308d169fab560df8a694af47f4723b63d8192`.

### owlish_paper_turn1

- Creator: OwlishMedia (owlstorm).
- Source: [Paper/pageturn1.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_paper_turn1.wav](foley/sources/owlish_paper_turn1.wav).
- SHA-256: `047b4e27c77e5f7afba041365b9cba4f2306c6dd913b488fcd8b896f8adc3271`.

### owlish_paper_turn2

- Creator: OwlishMedia (owlstorm).
- Source: [Paper/pageturn2.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_paper_turn2.wav](foley/sources/owlish_paper_turn2.wav).
- SHA-256: `0a1d9047a54158b43df61a20effa262f44b1639be62a419081f31f14cfca7a1f`.

### owlish_plug

- Creator: OwlishMedia (owlstorm).
- Source: [Technology/plugpull.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_plug.wav](foley/sources/owlish_plug.wav).
- SHA-256: `fa980264466ad8f7a7acf271104340a9f90d93a5c3559d93902c82bfdaf9b63c`.

### owlish_pump

- Creator: OwlishMedia (owlstorm).
- Source: [Water/spray-bottle.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_pump.wav](foley/sources/owlish_pump.wav).
- SHA-256: `acd9700d1352e85dc39c63d24b93832672e4f69d79ff6681e761087a47ee692b`.

### owlish_tap

- Creator: OwlishMedia (owlstorm).
- Source: [Impacts/tap.wav](https://opengameart.org/content/sound-effects-pack).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/owlish_tap.wav](foley/sources/owlish_tap.wav).
- SHA-256: `0802bdebc98e4c596bf0c1654e56f2f66d4d876b9123769525fcec7ff8b241cf`.

### unkleceeg_chair_creak

- Creator: unkleceeg.
- Source: [unkleceeg_chair_creak](https://freesound.org/people/unkleceeg/sounds/276473/).
- Licence: [CC0-1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- Release/bank use: yes. Editable-source redistribution: yes.
- Attribution: None required.
- Obtained: 2026-10-14. Original: [foley/sources/unkleceeg_chair_creak.mp3](foley/sources/unkleceeg_chair_creak.mp3).
- SHA-256: `e7652d394e6ef808f31590181a49ae3134bf170468ef3072cdcfc21ec295cb04`.

## One record per exported wave

### match.celebrate

- Bank name: `match.celebrate`; cue: `match.celebrate`; Tier 1.
- Export: [interface/waves/match.celebrate.wav](interface/waves/match.celebrate.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.C4`, `music.vcsl.clap_1`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Hand claps and cheerful acoustic strum after the person leaves. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.count_beat

- Bank name: `match.count_beat`; cue: `match.count_beat`; Tier 1.
- Export: [interface/waves/match.count_beat.wav](interface/waves/match.count_beat.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.C4`, `music.ukulele.body_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: A single wooden count beat with a muted acoustic pitch. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.glass_out

- Bank name: `match.glass_out`; cue: `match.glass_out`; Tier 1.
- Export: [interface/waves/match.glass_out.wav](interface/waves/match.glass_out.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.flip`, `music.ukulele.body_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Lowered paper flutter and muffled body knock pull through the glass. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.go

- Bank name: `match.go`; cue: `match.go`; Tier 1.
- Export: [interface/waves/match.go.wav](interface/waves/match.go.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.C4`, `music.vcsl.clap_1`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Clap and rising ukulele triad mark the playable edge. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.reveal_click

- Bank name: `match.reveal_click`; cue: `match.reveal_click`; Tier 1.
- Export: [interface/waves/match.reveal_click.wav](interface/waves/match.reveal_click.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.mouse`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Firm double mouse switch seals the chosen colour. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.reveal_hover

- Bank name: `match.reveal_hover`; cue: `match.reveal_hover`; Tier 1.
- Export: [interface/waves/match.reveal_hover.wav](interface/waves/match.reveal_hover.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.mouse`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Single tiny recorded switch distinct from menu motion. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.slump

- Bank name: `match.slump`; cue: `match.slump`; Tier 1.
- Export: [interface/waves/match.slump.wav](interface/waves/match.slump.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.flip`, `music.ukulele.C4`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Paper flump and a muted falling pluck, with no pain vocal. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.time_up

- Bank name: `match.time_up`; cue: `match.time_up`; Tier 1.
- Export: [interface/waves/match.time_up.wav](interface/waves/match.time_up.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.C4`, `music.vcsl.cajon_low_1`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Falling two-hit wooden punctuation; under two seconds. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### music.close_quarters

- Bank name: `music.close_quarters`; cue: `music.close_quarters`; Tier 1.
- Export: [music/waves/music_close_quarters.wav](music/waves/music_close_quarters.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `music.ukulele.A4`, `music.ukulele.B4`, `music.ukulele.C#5`, `music.ukulele.C4`, `music.ukulele.D#5`, `music.ukulele.D4`, `music.ukulele.E4`, `music.ukulele.F5`, `music.ukulele.G4`, `music.ukulele.G5`, `music.ukulele.chuck`, `music.vcsl.bongo_1`, `music.vcsl.bongo_2`, `music.vcsl.cajon_high_1`, `music.vcsl.cajon_high_2`, `music.vcsl.cajon_low_1`, `music.vcsl.cajon_low_2`, `music.vcsl.piano_C2`, `music.vcsl.piano_C3`, `music.vcsl.piano_C4`, `music.vcsl.piano_G1`, `music.vcsl.piano_G2`, `music.vcsl.piano_G3`, `music.vcsl.piano_G4`, `music.vcsl.shaker_down_1`, `music.vcsl.shaker_down_2`, `music.vcsl.shaker_up_1`, `music.vcsl.shaker_up_2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Quick syncopated upright-piano tune, damped ukulele strums and cajon; a minor detour, call-and-response middle and high-register final reprise. Exact trims, layer edits, gains and loop points in [music/score.json](music/score.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### music.menu

- Bank name: `music.menu`; cue: `music.menu`; Tier 1.
- Export: [music/waves/music_menu.wav](music/waves/music_menu.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `music.ukulele.A4`, `music.ukulele.A5`, `music.ukulele.B4`, `music.ukulele.C#5`, `music.ukulele.C6`, `music.ukulele.D#5`, `music.ukulele.D4`, `music.ukulele.E4`, `music.ukulele.F5`, `music.ukulele.G4`, `music.ukulele.G5`, `music.ukulele.body_tap`, `music.ukulele.chuck`, `music.vcsl.piano_C2`, `music.vcsl.piano_C3`, `music.vcsl.piano_C4`, `music.vcsl.piano_G1`, `music.vcsl.piano_G2`, `music.vcsl.piano_G3`, `music.vcsl.piano_G4`, `music.vcsl.shaker_up_1`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: A quiet bedroom-desk miniature: plucked tenor ukulele, warm upright piano answers, body taps; four distinct eight-bar phrases with space between gestures. Exact trims, layer edits, gains and loop points in [music/score.json](music/score.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### paint.splash.01

- Bank name: `paint.splash.01`; cue: `paint.splash`; Tier 1.
- Export: [foley/masters/paint_splash_01.wav](foley/masters/paint_splash_01.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_small_splash_1`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Short tactile wet impact; separate source take. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### paint.splash.02

- Bank name: `paint.splash.02`; cue: `paint.splash`; Tier 1.
- Export: [foley/masters/paint_splash_02.wav](foley/masters/paint_splash_02.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_small_splash_3`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Short tactile wet impact; separate source take. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### paint.splash.03

- Bank name: `paint.splash.03`; cue: `paint.splash`; Tier 1.
- Export: [foley/masters/paint_splash_03.wav](foley/masters/paint_splash_03.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_small_splash_6`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Short tactile wet impact; separate source take. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### paint.splash.04

- Bank name: `paint.splash.04`; cue: `paint.splash`; Tier 1.
- Export: [foley/masters/paint_splash_04.wav](foley/masters/paint_splash_04.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_sponge`, `owlish_fruit1`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Short tactile wet impact; separate source take. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### paint.splash.05

- Bank name: `paint.splash.05`; cue: `paint.splash`; Tier 1.
- Export: [foley/masters/paint_splash_05.wav](foley/masters/paint_splash_05.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_sponge`, `owlish_fruit2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Short tactile wet impact; separate source take. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### paint.splash.06

- Bank name: `paint.splash.06`; cue: `paint.splash`; Tier 1.
- Export: [foley/masters/paint_splash_06.wav](foley/masters/paint_splash_06.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_sponge`, `owlish_fruit3`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Short tactile wet impact; separate source take. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.hurt

- Bank name: `player.hurt`; cue: `player.hurt`; Tier 1.
- Export: [foley/masters/player_hurt.wav](foley/masters/player_hurt.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_small_splash_3`, `owlish_fruit1`, `owlish_fruit3`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Crisp wet paint slap with tight low-mid impact punch and urgent sting. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-12-13. Status: Shipped for attended listening.

### player.jump

- Bank name: `player.jump`; cue: `player.jump`; Tier 1.
- Export: [foley/masters/player_jump.wav](foley/masters/player_jump.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_whiteboard`, `owlish_paper_turn1`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Quick upward paper flick and nib release. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.land.01

- Bank name: `player.land.01`; cue: `player.land`; Tier 1.
- Export: [foley/masters/player_land_01.wav](foley/masters/player_land_01.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_paper_crumple1`, `owlish_paper_turn1`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Paper flump with a short low paper-body contact. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.land.02

- Bank name: `player.land.02`; cue: `player.land`; Tier 1.
- Export: [foley/masters/player_land_02.wav](foley/masters/player_land_02.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_paper_crumple1`, `owlish_paper_turn2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Paper flump with a short low paper-body contact. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.land.03

- Bank name: `player.land.03`; cue: `player.land`; Tier 1.
- Export: [foley/masters/player_land_03.wav](foley/masters/player_land_03.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_paper_crumple1`, `owlish_paper_flips1`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Paper flump with a short low paper-body contact. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.land.04

- Bank name: `player.land.04`; cue: `player.land`; Tier 1.
- Export: [foley/masters/player_land_04.wav](foley/masters/player_land_04.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_paper_crumple1`, `owlish_paper_flips2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Paper flump with a short low paper-body contact. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.pop

- Bank name: `player.pop`; cue: `player.pop`; Tier 1.
- Export: [foley/masters/player_pop.wav](foley/masters/player_pop.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_bubbles`, `bsb_small_splash_1`, `bsb_small_splash_6`, `owlish_fruit1`, `owlish_plug`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Juicy multi-layered wet paint splat-burst with sub impact and crisp celebratory chime pop. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-12-13. Status: Shipped for attended listening.

### player.respawn

- Bank name: `player.respawn`; cue: `player.respawn`; Tier 1.
- Export: [foley/masters/player_respawn.wav](foley/masters/player_respawn.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_whiteboard`, `owlish_paper_turn1`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Final marker flourish lands in a small paper contact. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.skid

- Bank name: `player.skid`; cue: `player.skid`; Tier 1.
- Export: [foley/masters/player_skid.wav](foley/masters/player_skid.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_whiteboard`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Brief dragged marker squeak for a committed reversal. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.step.01

- Bank name: `player.step.01`; cue: `player.step`; Tier 1.
- Export: [foley/masters/player_step_01.wav](foley/masters/player_step_01.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_marker`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Short marker contact on paper; separate recorded nib gesture. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.step.02

- Bank name: `player.step.02`; cue: `player.step`; Tier 1.
- Export: [foley/masters/player_step_02.wav](foley/masters/player_step_02.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_marker`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Short marker contact on paper; separate recorded nib gesture. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.step.03

- Bank name: `player.step.03`; cue: `player.step`; Tier 1.
- Export: [foley/masters/player_step_03.wav](foley/masters/player_step_03.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_marker`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Short marker contact on paper; separate recorded nib gesture. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.step.04

- Bank name: `player.step.04`; cue: `player.step`; Tier 1.
- Export: [foley/masters/player_step_04.wav](foley/masters/player_step_04.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_marker`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Short marker contact on paper; separate recorded nib gesture. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.step.05

- Bank name: `player.step.05`; cue: `player.step`; Tier 1.
- Export: [foley/masters/player_step_05.wav](foley/masters/player_step_05.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_marker`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Short marker contact on paper; separate recorded nib gesture. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.step.06

- Bank name: `player.step.06`; cue: `player.step`; Tier 1.
- Export: [foley/masters/player_step_06.wav](foley/masters/player_step_06.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_marker`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Short marker contact on paper; separate recorded nib gesture. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### roller.lift

- Bank name: `roller.lift`; cue: `roller.lift`; Tier 1.
- Export: [foley/masters/roller_lift.wav](foley/masters/roller_lift.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_sponge`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Tacky wet peel as the drum leaves a surface. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### roller.loop

- Bank name: `roller.loop`; cue: `roller.loop`; Tier 1.
- Export: [foley/masters/roller_loop.wav](foley/masters/roller_loop.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `bsb_brush`, `bsb_bubbles`, `bsb_sponge`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Tactile, tacky wet paint-roll texture with periodic wet suction and soft bubbling. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-12-13. Status: Shipped for attended listening.

### roller.settle

- Bank name: `roller.settle`; cue: `roller.settle`; Tier 1.
- Export: [foley/masters/roller_settle.wav](foley/masters/roller_settle.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_sponge`, `owlish_fruit3`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Soft wet drum contact with a low handle tap. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### roller.start

- Bank name: `roller.start`; cue: `roller.start`; Tier 1.
- Export: [foley/masters/roller_start.wav](foley/masters/roller_start.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_sponge`, `owlish_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Wet sponge grabs the floor with a small handle contact. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### roller.stop

- Bank name: `roller.stop`; cue: `roller.stop`; Tier 1.
- Export: [foley/masters/roller_stop.wav](foley/masters/roller_stop.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_sponge`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Wet drum releases pressure and settles. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### room.chair

- Bank name: `room.chair`; cue: `room.chair`; Tier 1.
- Export: [foley/masters/room_chair.wav](foley/masters/room_chair.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_chair`, `unkleceeg_chair_creak`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: A real chair creak plus a restrained chair movement contact. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### room.sigh

- Bank name: `room.sigh`; cue: `room.sigh`; Tier 1.
- Export: [foley/masters/room_sigh.wav](foley/masters/room_sigh.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_sigh`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: A close recorded human exhale, softened as heard outside the monitor. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### sprayer.loop

- Bank name: `sprayer.loop`; cue: `sprayer.loop`; Tier 1.
- Export: [foley/masters/sprayer_loop.wav](foley/masters/sprayer_loop.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `bsb_bubbles`, `bsb_drips`, `bsb_long_spray`, `bsb_small_splash_1`, `bsb_small_splash_3`, `bsb_small_splash_6`, `bsb_sponge`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Lively, rhythmic wet liquid-splatter stream with bubbling paint glob cadence. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-12-13. Status: Shipped for attended listening.

### sprayer.start

- Bank name: `sprayer.start`; cue: `sprayer.start`; Tier 1.
- Export: [foley/masters/sprayer_start.wav](foley/masters/sprayer_start.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_pump`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Pump squeeze and first wet valve opening. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### sprayer.stop

- Bank name: `sprayer.stop`; cue: `sprayer.stop`; Tier 1.
- Export: [foley/masters/sprayer_stop.wav](foley/masters/sprayer_stop.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_pump`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Pump return with a brief residual spray tail. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### sub.grenade.throw

- Bank name: `sub.grenade.throw`; cue: `sub.grenade.throw`; Tier 1.
- Export: [foley/masters/sub_grenade_throw.wav](foley/masters/sub_grenade_throw.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_sponge`, `owlish_metal_clank`, `owlish_paper_flips1`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: A lobbed paint bomb: a light cap tick over a short wet slosh and a breath of air as it leaves the hand. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-11-09. Status: Author accepted this cue on 2026-11-09; the game ships it.

### sub.sprinkler.throw

- Bank name: `sub.sprinkler.throw`; cue: `sub.sprinkler.throw`; Tier 1.
- Export: [foley/masters/sub_sprinkler_throw.wav](foley/masters/sub_sprinkler_throw.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_plug`, `owlish_pump`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: A sprinkler head tossed: a dry plastic click, then a short pressurised spritz. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-11-09. Status: Author accepted this cue on 2026-11-09; the game ships it.

### sub.wall.set

- Bank name: `sub.wall.set`; cue: `sub.wall.set`; Tier 1.
- Export: [foley/masters/sub_wall_set.wav](foley/masters/sub_wall_set.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_small_splash_6`, `owlish_fruit2`, `owlish_paper_crumple2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: A paint wall set down: a heavy, slowed wet slap with a low body thump and a paper crush. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-11-09. Status: Author accepted this cue on 2026-11-09; the game ships it.

### ui.cancel

- Bank name: `ui.cancel`; cue: `ui.cancel`; Tier 1.
- Export: [interface/waves/ui.cancel.wav](interface/waves/ui.cancel.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.mouse`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Lower double switch moving back; short and dry. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### ui.confirm

- Bank name: `ui.confirm`; cue: `ui.confirm`; Tier 1.
- Export: [interface/waves/ui.confirm.wav](interface/waves/ui.confirm.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.mouse`, `music.ukulele.C4`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Mouse switch and an upward two-note ukulele answer. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### ui.error

- Bank name: `ui.error`; cue: `ui.error`; Tier 1.
- Export: [interface/waves/ui.error.wav](interface/waves/ui.error.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.body_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Three muffled wooden taps; a refusal without a harsh alarm. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### ui.move

- Bank name: `ui.move`; cue: `ui.move`; Tier 1.
- Export: [interface/waves/ui.move.wav](interface/waves/ui.move.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.mouse`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: One dry mouse switch tick; restrained for repeated navigation. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### ui.pause_open

- Bank name: `ui.pause_open`; cue: `ui.pause_open`; Tier 1.
- Export: [interface/waves/ui.pause_open.wav](interface/waves/ui.pause_open.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.flip`, `music.ukulele.body_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Paper fold and damped wood tap, separate from confirm. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### ui.ready

- Bank name: `ui.ready`; cue: `ui.ready`; Tier 1.
- Export: [interface/waves/ui.ready.wav](interface/waves/ui.ready.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.mouse`, `music.ukulele.C4`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Physical switch followed by a bright three-note acoustic lift. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### weapon.empty

- Bank name: `weapon.empty`; cue: `weapon.empty`; Tier 1.
- Export: [foley/masters/weapon_empty.wav](foley/masters/weapon_empty.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_plug`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Dry pump mechanism: short double mechanical refusal. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### weapon.recovered

- Bank name: `weapon.recovered`; cue: `weapon.recovered`; Tier 1.
- Export: [foley/masters/weapon_recovered.wav](foley/masters/weapon_recovered.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_drips`, `owlish_plug`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: A clear valve catch followed by a tiny liquid plop. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### bucket.throw

- Bank name: `bucket.throw`; cue: `bucket.throw`; Tier 2.
- Export: [foley/masters/bucket_throw.wav](foley/masters/bucket_throw.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_small_splash_1`, `owlish_metal_clank`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: A swung tin contact over a wet bucket slosh. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.colour_in

- Bank name: `match.colour_in`; cue: `match.colour_in`; Tier 2.
- Export: [interface/waves/match.colour_in.wav](interface/waves/match.colour_in.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.flip`, `music.ukulele.C4`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Paper unfurls into a short bright acoustic chord. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.glass_in

- Bank name: `match.glass_in`; cue: `match.glass_in`; Tier 2.
- Export: [interface/waves/match.glass_in.wav](interface/waves/match.glass_in.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.flip`, `music.ukulele.body_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Reversed paper lift with a soft landing knock crosses into the picture. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.last_ten

- Bank name: `match.last_ten`; cue: `match.last_ten`; Tier 2.
- Export: [interface/waves/match.last_ten.wav](interface/waves/match.last_ten.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.body_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Short unpitched body tap; conveys time only, never team or score. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.reveal_close

- Bank name: `match.reveal_close`; cue: `match.reveal_close`; Tier 2.
- Export: [interface/waves/match.reveal_close.wav](interface/waves/match.reveal_close.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.flip`, `interface.owlish.mouse`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Downward paper fold and low releasing switch close a drawn match. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.skip

- Bank name: `match.skip`; cue: `match.skip`; Tier 2.
- Export: [interface/waves/match.skip.wav](interface/waves/match.skip.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.mouse`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Two crisp switch ticks for the skipped opening. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.undo

- Bank name: `match.undo`; cue: `match.undo`; Tier 2.
- Export: [interface/waves/match.undo.wav](interface/waves/match.undo.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.flip`, `interface.owlish.mouse`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Quiet reverse paper tick and mouse release for the person undoing colour. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### mister.loop

- Bank name: `mister.loop`; cue: `mister.loop`; Tier 2.
- Export: [foley/masters/mister_loop.wav](foley/masters/mister_loop.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `bsb_long_spray`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Fine atomiser fizz, higher and softer than the sprayer. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### mister.start

- Bank name: `mister.start`; cue: `mister.start`; Tier 2.
- Export: [foley/masters/mister_start.wav](foley/masters/mister_start.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_spray`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Fine atomiser opens with a fast spray hiss. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### mister.stop

- Bank name: `mister.stop`; cue: `mister.stop`; Tier 2.
- Export: [foley/masters/mister_stop.wav](foley/masters/mister_stop.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_spray`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Fine nozzle closes with a short remaining hiss. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### music.end_sting.close_quarters

- Bank name: `music.end_sting.close_quarters`; cue: `music.end_sting`; Tier 2.
- Export: [music/waves/music_end_sting_close_quarters.wav](music/waves/music_end_sting_close_quarters.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.C4`, `music.ukulele.E4`, `music.ukulele.G4`, `music.ukulele.body_tap`, `music.vcsl.piano_C3`, `music.vcsl.piano_C4`, `music.vcsl.piano_G3`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Acoustic cadence under two seconds in the close quarters track's home key; standalone one-shot, ending on its own decay. Exact trims, layer edits, gains and loop points in [music/score.json](music/score.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### music.end_sting.king_of_the_hill

- Bank name: `music.end_sting.king_of_the_hill`; cue: `music.end_sting`; Tier 2.
- Export: [music/waves/music_end_sting_king_of_the_hill.wav](music/waves/music_end_sting_king_of_the_hill.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.B4`, `music.ukulele.C#5`, `music.ukulele.G4`, `music.ukulele.body_tap`, `music.vcsl.piano_C4`, `music.vcsl.piano_G3`, `music.vcsl.piano_G4`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Acoustic cadence under two seconds in the king of the hill track's home key; standalone one-shot, ending on its own decay. Exact trims, layer edits, gains and loop points in [music/score.json](music/score.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### music.end_sting.turbulence

- Bank name: `music.end_sting.turbulence`; cue: `music.end_sting`; Tier 2.
- Export: [music/waves/music_end_sting_turbulence.wav](music/waves/music_end_sting_turbulence.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.A4`, `music.ukulele.D4`, `music.ukulele.E4`, `music.ukulele.body_tap`, `music.vcsl.piano_C3`, `music.vcsl.piano_G3`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Acoustic cadence under two seconds in the turbulence track's home key; standalone one-shot, ending on its own decay. Exact trims, layer edits, gains and loop points in [music/score.json](music/score.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### music.king_of_the_hill

- Bank name: `music.king_of_the_hill`; cue: `music.king_of_the_hill`; Tier 2.
- Export: [music/waves/music_king_of_the_hill.wav](music/waves/music_king_of_the_hill.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `music.ukulele.A4`, `music.ukulele.A5`, `music.ukulele.B4`, `music.ukulele.C#5`, `music.ukulele.C6`, `music.ukulele.D#5`, `music.ukulele.D4`, `music.ukulele.E4`, `music.ukulele.F#4`, `music.ukulele.F5`, `music.ukulele.G4`, `music.ukulele.G5`, `music.vcsl.bongo_1`, `music.vcsl.bongo_2`, `music.vcsl.cajon_low_1`, `music.vcsl.cajon_low_2`, `music.vcsl.clap_1`, `music.vcsl.clap_2`, `music.vcsl.clap_3`, `music.vcsl.piano_C2`, `music.vcsl.piano_C3`, `music.vcsl.piano_C4`, `music.vcsl.piano_G1`, `music.vcsl.piano_G2`, `music.vcsl.piano_G3`, `music.vcsl.piano_G4`, `music.vcsl.shaker_down_1`, `music.vcsl.shaker_down_2`, `music.vcsl.shaker_up_1`, `music.vcsl.shaker_up_2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Broad climbing ukulele melody with alternating upright bass and chords, handclaps and shaker; a contrasting minor passage rises back into the home theme. Exact trims, layer edits, gains and loop points in [music/score.json](music/score.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### music.results

- Bank name: `music.results`; cue: `music.results`; Tier 2.
- Export: [music/waves/music_results.wav](music/waves/music_results.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `music.ukulele.A4`, `music.ukulele.A5`, `music.ukulele.B4`, `music.ukulele.C#5`, `music.ukulele.D#5`, `music.ukulele.D4`, `music.ukulele.E4`, `music.ukulele.F5`, `music.ukulele.G4`, `music.ukulele.G5`, `music.vcsl.bongo_1`, `music.vcsl.bongo_2`, `music.vcsl.cajon_low_1`, `music.vcsl.cajon_low_2`, `music.vcsl.clap_1`, `music.vcsl.clap_2`, `music.vcsl.clap_3`, `music.vcsl.piano_C3`, `music.vcsl.piano_C4`, `music.vcsl.piano_G3`, `music.vcsl.piano_G4`, `music.vcsl.shaker_down_1`, `music.vcsl.shaker_down_2`, `music.vcsl.shaker_up_1`, `music.vcsl.shaker_up_2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Upbeat looping celebratory victory groove: champagne fanfare chord into bouncy funk bass, head-nodding drums, handclaps, ukulele skank, piano stabs and sunny synth-whistle lead. Exact trims, layer edits, gains and loop points in [music/score.json](music/score.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-12-13. Status: Shipped for attended listening.

### music.turbulence

- Bank name: `music.turbulence`; cue: `music.turbulence`; Tier 2.
- Export: [music/waves/music_turbulence.wav](music/waves/music_turbulence.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `music.ukulele.A4`, `music.ukulele.A5`, `music.ukulele.B4`, `music.ukulele.C#5`, `music.ukulele.C4`, `music.ukulele.C6`, `music.ukulele.D#5`, `music.ukulele.D4`, `music.ukulele.E4`, `music.ukulele.F5`, `music.ukulele.G4`, `music.ukulele.G5`, `music.vcsl.bongo_1`, `music.vcsl.bongo_2`, `music.vcsl.cajon_high_1`, `music.vcsl.cajon_high_2`, `music.vcsl.cajon_low_1`, `music.vcsl.cajon_low_2`, `music.vcsl.claves`, `music.vcsl.piano_C2`, `music.vcsl.piano_C3`, `music.vcsl.piano_C4`, `music.vcsl.piano_G1`, `music.vcsl.piano_G2`, `music.vcsl.piano_G3`, `music.vcsl.piano_G4`, `music.vcsl.shaker_down_1`, `music.vcsl.shaker_down_2`, `music.vcsl.shaker_up_1`, `music.vcsl.shaker_up_2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: D-dorian ukulele and piano exchange, irregular bongo accents and a two-bar clave; a brighter middle, quieter return and rising final phrase create 48 bars of movement. Exact trims, layer edits, gains and loop points in [music/score.json](music/score.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### paint.capture

- Bank name: `paint.capture`; cue: `paint.capture`; Tier 2.
- Export: [foley/masters/paint_capture.wav](foley/masters/paint_capture.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_bubbles`, `owlish_fruit2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Wet colour-change plop with a firm small contact. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### paint.dud

- Bank name: `paint.dud`; cue: `paint.dud`; Tier 2.
- Export: [foley/masters/paint_dud.wav](foley/masters/paint_dud.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Small dry impact where liquid cannot take. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### paint.impact.bucket

- Bank name: `paint.impact.bucket`; cue: `paint.impact.bucket`; Tier 2.
- Export: [foley/masters/paint_impact_bucket.wav](foley/masters/paint_impact_bucket.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_small_splash_1`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Tool-specific wet contact: bucket. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### paint.impact.mister

- Bank name: `paint.impact.mister`; cue: `paint.impact.mister`; Tier 2.
- Export: [foley/masters/paint_impact_mister.wav](foley/masters/paint_impact_mister.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_spray`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Tool-specific wet contact: mister. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### paint.impact.roller

- Bank name: `paint.impact.roller`; cue: `paint.impact.roller`; Tier 2.
- Export: [foley/masters/paint_impact_roller.wav](foley/masters/paint_impact_roller.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_sponge`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Tool-specific wet contact: roller. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### paint.impact.sniper

- Bank name: `paint.impact.sniper`; cue: `paint.impact.sniper`; Tier 2.
- Export: [foley/masters/paint_impact_sniper.wav](foley/masters/paint_impact_sniper.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_fruit3`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Tool-specific wet contact: sniper. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### paint.impact.sprayer

- Bank name: `paint.impact.sprayer`; cue: `paint.impact.sprayer`; Tier 2.
- Export: [foley/masters/paint_impact_sprayer.wav](foley/masters/paint_impact_sprayer.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_small_splash_3`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Tool-specific wet contact: sprayer. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.redraw

- Bank name: `player.redraw`; cue: `player.redraw`; Tier 2.
- Export: [foley/masters/player_redraw.wav](foley/masters/player_redraw.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `bsb_marker`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Fast marker scribble: a continuous cyclic drawing gesture. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.step_painted.01

- Bank name: `player.step_painted.01`; cue: `player.step_painted`; Tier 2.
- Export: [foley/masters/player_step_painted_01.wav](foley/masters/player_step_painted_01.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_marker`, `bsb_sponge`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Marker contact with a quiet foamy wet sole. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.step_painted.02

- Bank name: `player.step_painted.02`; cue: `player.step_painted`; Tier 2.
- Export: [foley/masters/player_step_painted_02.wav](foley/masters/player_step_painted_02.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_marker`, `bsb_sponge`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Marker contact with a quiet foamy wet sole. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.step_painted.03

- Bank name: `player.step_painted.03`; cue: `player.step_painted`; Tier 2.
- Export: [foley/masters/player_step_painted_03.wav](foley/masters/player_step_painted_03.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_marker`, `bsb_sponge`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Marker contact with a quiet foamy wet sole. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.step_painted.04

- Bank name: `player.step_painted.04`; cue: `player.step_painted`; Tier 2.
- Export: [foley/masters/player_step_painted_04.wav](foley/masters/player_step_painted_04.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_marker`, `bsb_sponge`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Marker contact with a quiet foamy wet sole. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### results.draw

- Bank name: `results.draw`; cue: `results.draw`; Tier 2.
- Export: [interface/waves/results.draw.wav](interface/waves/results.draw.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.C4`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Unresolved open fifth; no winner fanfare on a tie. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### results.fill

- Bank name: `results.fill`; cue: `results.fill`; Tier 2.
- Export: [interface/waves/results.fill.wav](interface/waves/results.fill.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `music.ukulele.body_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Light cycling hand percussion for the non-reveal percentage fill. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### results.winner

- Bank name: `results.winner`; cue: `results.winner`; Tier 2.
- Export: [interface/waves/results.winner.wav](interface/waves/results.winner.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.C4`, `music.vcsl.clap_1`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Short acoustic major cadence with a hand clap. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### room.tone

- Bank name: `room.tone`; cue: `room.tone`; Tier 2.
- Export: [foley/masters/room_tone.wav](foley/masters/room_tone.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `bsb_pc_fan`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Quiet recorded desktop-computer fan; dual mono preserves the source spatial image. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### sniper.ready

- Bank name: `sniper.ready`; cue: `sniper.ready`; Tier 2.
- Export: [foley/masters/sniper_ready.wav](foley/masters/sniper_ready.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_plug`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: One distinct latch re-engagement. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### sniper.shot

- Bank name: `sniper.shot`; cue: `sniper.shot`; Tier 2.
- Export: [foley/masters/sniper_shot.wav](foley/masters/sniper_shot.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_small_splash_3`, `owlish_plug`, `owlish_pump`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Punchy pressurized paint-cannon snap with tight sub thump and wet whip tail. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-12-13. Status: Shipped for attended listening.

### ui.count_in

- Bank name: `ui.count_in`; cue: `ui.count_in`; Tier 2.
- Export: [interface/waves/ui.count_in.wav](interface/waves/ui.count_in.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.C4`, `music.ukulele.body_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: The same count beat as match.count_beat, as specified for resume. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### ui.pad_back

- Bank name: `ui.pad_back`; cue: `ui.pad_back`; Tier 2.
- Export: [interface/waves/ui.pad_back.wav](interface/waves/ui.pad_back.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.C4`, `music.ukulele.body_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Two raised knocks resolve upward when a controller returns. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### ui.pad_lost

- Bank name: `ui.pad_lost`; cue: `ui.pad_lost`; Tier 2.
- Export: [interface/waves/ui.pad_lost.wav](interface/waves/ui.pad_lost.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.body_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Two hollow low knocks distinguish disconnection from menu refusal. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### bucket.slosh

- Bank name: `bucket.slosh`; cue: `bucket.slosh`; Tier 3.
- Export: [foley/masters/bucket_slosh.wav](foley/masters/bucket_slosh.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_sponge`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Quiet foamy liquid shift while carrying a bucket. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### end.series

- Bank name: `end.series`; cue: `end.series`; Tier 3.
- Export: [interface/waves/end.series.wav](interface/waves/end.series.wav); loop: no.
- Creator/source: Codex arrangement/edit of `music.ukulele.C4`, `music.vcsl.clap_1`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: A fuller acoustic cadence celebrates the completed series. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.cheat

- Bank name: `match.cheat`; cue: `match.cheat`; Tier 3.
- Export: [interface/waves/match.cheat.wav](interface/waves/match.cheat.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.flip`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Tiny paper rustle for the frozen figures cheating; optional and very quiet. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### match.waver

- Bank name: `match.waver`; cue: `match.waver`; Tier 3.
- Export: [interface/waves/match.waver.wav](interface/waves/match.waver.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.mouse`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Nearly inaudible mouse wheel fragment; optional decorative cursor hesitation. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.bonk

- Bank name: `player.bonk`; cue: `player.bonk`; Tier 3.
- Export: [foley/masters/player_bonk.wav](foley/masters/player_bonk.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Dull paper-body tap for a ceiling contact. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.drop

- Bank name: `player.drop`; cue: `player.drop`; Tier 3.
- Export: [foley/masters/player_drop.wav](foley/masters/player_drop.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_paper_turn2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Thin paper slip when dropping through a platform. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### player.hit_confirm

- Bank name: `player.hit_confirm`; cue: `player.hit_confirm`; Tier 3.
- Export: [foley/masters/player_hit_confirm.wav](foley/masters/player_hit_confirm.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_drips`, `owlish_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Crisp arcade hit-confirm pop with bright liquid tick and clean harmonic ping. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-12-13. Status: Shipped for attended listening.

### room.breath

- Bank name: `room.breath`; cue: `room.breath`; Tier 3.
- Export: [foley/masters/room_breath.wav](foley/masters/room_breath.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_breath`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: One understated recorded human breath. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### room.footsteps

- Bank name: `room.footsteps`; cue: `room.footsteps`; Tier 3.
- Export: [foley/masters/room_footsteps.wav](foley/masters/room_footsteps.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_footstep1`, `owlish_footstep2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Two soft physical room steps, receding in level. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### tool.drip

- Bank name: `tool.drip`; cue: `tool.drip`; Tier 3.
- Export: [foley/masters/tool_drip.wav](foley/masters/tool_drip.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_drips`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Single real drop, nearly off by default. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### ui.unready

- Bank name: `ui.unready`; cue: `ui.unready`; Tier 3.
- Export: [interface/waves/ui.unready.wav](interface/waves/ui.unready.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.mouse`, `music.ukulele.C4`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Two downward plucks and a releasing switch. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### ui.volume_preview

- Bank name: `ui.volume_preview`; cue: `ui.volume_preview`; Tier 3.
- Export: [interface/waves/ui.volume_preview.wav](interface/waves/ui.volume_preview.wav); loop: no.
- Creator/source: Codex arrangement/edit of `interface.owlish.flip`, `music.ukulele.C4`, `music.ukulele.body_tap`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Compact wood, pluck and paper sample covers useful SFX frequencies. Exact trims, layer edits, gains and loop points in [interface/project.json](interface/project.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### weapon.blocked

- Bank name: `weapon.blocked`; cue: `weapon.blocked`; Tier 3.
- Export: [foley/masters/weapon_blocked.wav](foley/masters/weapon_blocked.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_plug`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Dry small mechanism/body tap for cover obstruction. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### world.ambience.close_quarters

- Bank name: `world.ambience.close_quarters`; cue: `world.ambience.close_quarters`; Tier 3.
- Export: [foley/masters/world_ambience_close_quarters.wav](foley/masters/world_ambience_close_quarters.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `bsb_fan`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Quiet nearby room fan; optional decorative bed. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### world.ambience.king_of_the_hill

- Bank name: `world.ambience.king_of_the_hill`; cue: `world.ambience.king_of_the_hill`; Tier 3.
- Export: [foley/masters/world_ambience_king_of_the_hill.wav](foley/masters/world_ambience_king_of_the_hill.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `bsb_extractor`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Muffled air extractor in a larger distant room. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### world.ambience.turbulence

- Bank name: `world.ambience.turbulence`; cue: `world.ambience.turbulence`; Tier 3.
- Export: [foley/masters/world_ambience_turbulence.wav](foley/masters/world_ambience_turbulence.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `bsb_extractor`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Higher air-extractor texture for the elevated arena. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### world.detail

- Bank name: `world.detail`; cue: `world.detail`; Tier 3.
- Export: [foley/masters/world_detail.wav](foley/masters/world_detail.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_drips`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: An occasional real pipe-like droplet; off by default. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-10-14. Status: Author accepted this set on 2026-10-14; the game ships it.

### umbrella.block

- Bank name: `umbrella.block`; cue: `umbrella.block`; Tier 1.
- Export: [foley/masters/umbrella_block.wav](foley/masters/umbrella_block.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_sponge`, `owlish_fruit3`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: A muffled pellet drums on taut fabric with a small wet tap at contact. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-11-20. Status: Shipped for attended listening.

### umbrella.break

- Bank name: `umbrella.break`; cue: `umbrella.break`; Tier 1.
- Export: [foley/masters/umbrella_break.wav](foley/masters/umbrella_break.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_metal_clank`, `owlish_paper_crumple2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: The canopy ribs give with a sharp metal snap followed by a collapsing paper rattle. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-11-20. Status: Shipped for attended listening.

### umbrella.open

- Bank name: `umbrella.open`; cue: `umbrella.open`; Tier 1.
- Export: [foley/masters/umbrella_open.wav](foley/masters/umbrella_open.wav); loop: no.
- Creator/source: Codex arrangement/edit of `owlish_paper_flips1`, `owlish_plug`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: A broad paper flap unfolds and ends on the latch click of the opening canopy. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-11-20. Status: Shipped for attended listening.

### umbrella.shot

- Bank name: `umbrella.shot`; cue: `umbrella.shot`; Tier 1.
- Export: [foley/masters/umbrella_shot.wav](foley/masters/umbrella_shot.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_drips`, `bsb_small_splash_3`, `bsb_spray`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: A fan of paint spatters from a short squeezed spray, with two staggered wet flecks. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-11-20. Status: Shipped for attended listening.

### music.crossfeed

- Bank name: `music.crossfeed`; cue: `music.crossfeed`; Tier 1.
- Export: [music/waves/music_crossfeed.wav](music/waves/music_crossfeed.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `music.ukulele.A4`, `music.ukulele.A5`, `music.ukulele.B4`, `music.ukulele.C#5`, `music.ukulele.C6`, `music.ukulele.D#5`, `music.ukulele.D4`, `music.ukulele.E4`, `music.ukulele.F5`, `music.ukulele.G4`, `music.ukulele.G5`, `music.ukulele.chuck`, `music.vcsl.bongo_1`, `music.vcsl.bongo_2`, `music.vcsl.cajon_high_1`, `music.vcsl.cajon_high_2`, `music.vcsl.cajon_low_1`, `music.vcsl.cajon_low_2`, `music.vcsl.clap_1`, `music.vcsl.clap_2`, `music.vcsl.piano_C3`, `music.vcsl.piano_C4`, `music.vcsl.piano_G3`, `music.vcsl.piano_G4`, `music.vcsl.shaker_down_1`, `music.vcsl.shaker_down_2`, `music.vcsl.shaker_up_1`, `music.vcsl.shaker_up_2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: High-energy funky arcade showcase groove: punchy kick/snare/hi-hat pocket, driving slap bassline, offbeat ukulele skank, upright piano stabs and soaring arcade lead with breakdown riser. Exact trims, layer edits, gains and loop points in [music/score.json](music/score.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-12-13. Status: Shipped for attended listening.

### music.hurry_up

- Bank name: `music.hurry_up`; cue: `music.hurry_up`; Tier 1.
- Export: [music/waves/music_hurry_up.wav](music/waves/music_hurry_up.wav); loop: yes.
- Creator/source: Codex arrangement/edit of `music.ukulele.A4`, `music.ukulele.A5`, `music.ukulele.B4`, `music.ukulele.C#5`, `music.ukulele.C6`, `music.ukulele.D#5`, `music.ukulele.D4`, `music.ukulele.E4`, `music.ukulele.F#4`, `music.ukulele.F5`, `music.ukulele.G4`, `music.ukulele.G5`, `music.vcsl.cajon_high_1`, `music.vcsl.cajon_high_2`, `music.vcsl.cajon_low_1`, `music.vcsl.cajon_low_2`, `music.vcsl.clap_1`, `music.vcsl.clap_3`, `music.vcsl.claves`, `music.vcsl.piano_C3`, `music.vcsl.piano_C4`, `music.vcsl.piano_G3`, `music.vcsl.piano_G4`, `music.vcsl.shaker_down_1`, `music.vcsl.shaker_down_2`, `music.vcsl.shaker_up_1`, `music.vcsl.shaker_up_2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Electrified 166 BPM final-30-seconds climax track: double-time skate-punk drums, blistering 8th-note bass, slashing ukulele/piano chords and urgent soaring octave lead. Exact trims, layer edits, gains and loop points in [music/score.json](music/score.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-12-13. Status: Shipped for attended listening.

### paint.fill_burst

- Bank name: `paint.fill_burst`; cue: `paint.fill_burst`; Tier 1.
- Export: [foley/masters/paint_fill_burst.wav](foley/masters/paint_fill_burst.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_bubbles`, `bsb_small_splash_1`, `bsb_small_splash_3`, `bsb_small_splash_6`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Joyful MS-Paint flood-fill whoosh bursting into a wide wet paint wave and bright major bloom. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-12-13. Status: Shipped for attended listening.

### player.step_enemy

- Bank name: `player.step_enemy`; cue: `player.step_enemy`; Tier 1.
- Export: [foley/masters/player_step_enemy.wav](foley/masters/player_step_enemy.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_bubbles`, `bsb_sponge`, `owlish_fruit2`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Sticky, squelchy enemy-paint footstep warning cue with viscous suction formant. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-12-13. Status: Shipped for attended listening.

### sub.grenade.burst

- Bank name: `sub.grenade.burst`; cue: `sub.grenade.burst`; Tier 1.
- Export: [foley/masters/sub_grenade_burst.wav](foley/masters/sub_grenade_burst.wav); loop: no.
- Creator/source: Codex arrangement/edit of `bsb_bubbles`, `bsb_small_splash_1`, `bsb_small_splash_6`, `owlish_fruit1`, `owlish_plug`; exact creators and licences above.
- Licence/permission: CC0 1.0 source recordings; MIT original arrangement/edit recipe.
- Release ZIP and built-bank use: yes. Source WAV and editable-project redistribution: yes.
- Attribution: none required for CC0 recordings; retain repository MIT notice for original code/arrangements.
- Modifications: Juicy, punchy wet paint-bomb explosion pop with compressed sub boom and wide liquid splash. Exact trims, layer edits, gains and loop points in [foley/recipes.json](foley/recipes.json) and its renderer.
- Export settings: 44.1 kHz, PCM16 master; see common settings above and machine-checked bank report.
- Production date: 2026-12-13. Status: Shipped for attended listening.

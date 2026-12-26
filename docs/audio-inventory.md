# Audio inventory and sound direction

Status: inventory taken on 2026-10-14 at `a2ed92a`, for
[polish plan §5](polish-plan.md#5-replace-the-entire-audio-set) and TODO row
`POL#20`. The author accepted the sound direction in
[section 5](#5-sound-direction-accepted) on 2026-10-14; their other answers are in
[section 6.3](#63-decisions-and-what-is-still-open). The complete candidate set
produced later the same day is recorded in [section 7](#7-pol22-production-candidates).
The author accepted the complete set on 2026-10-14; that response, rather than
the technical checks, closes POL#22. The 2026-10-15
[runtime migration](#9-runtime-migration-and-remaining-integration) replaces the
existing game bindings and closes STORY#1, STORY#2 and POL#26. On 2026-11-05
the author accepted the integrated hooks and gameplay mix as they stand, closing
POL#23, and waived ROAD#3's listening and release acceptance, which was **not
performed** ([section 9](#9-runtime-migration-and-remaining-integration)).
Section 4.6 maps each cue to what a muted player sees instead (`POL#47`,
2026-11-12).

This page lists every legacy wave, bank entry, loop instance and cue reference,
and gives each one a replace-or-retire entry. It then lists every cue the
finished game needs, proposes a sound direction, and gives the provenance record
that each replacement asset must carry. `POL#22` produces the set and `POL#23`
integrates it. Both work from this page.

**Sections 1–3 preserve the pre-migration inventory and its file/line references.**
Their dispositions and traps describe the legacy set; section 9 records what
is now integrated and what remains. They are not directions to revive old files.

The legacy set cannot be shipped. The earlier [NOTICE](../NOTICE) said four of
the twenty-four waves are commercial music tracks. None of the twenty remaining
waves has a recorded source or licence either (see
[provenance](#24-provenance-of-the-legacy-set)). Polish plan §5 (lines 412-415)
accepts no existing track, sample, loop or cue as final content, so every row
below retires the legacy item. The only open question for each one is what
replaces it.

At inventory time the local waves were at `game/content/sounds/sound_bank_1/`,
with `sound_bank_1.xwb` beside the definition; both were git-ignored.
Durations, formats and levels below were read from those local files. No file
was copied into the replacement set. The legacy bank is no longer a runtime or
packaging input.

## 1. The legacy bank in one paragraph

`game/content/sounds/sound_bank_1.json` lists 24 waves (lines 4-27). It sets
`create_effect_instance_for_each_wave` (line 29), which gives 24 effect
instances named after the waves, and adds 24 named loop instances (lines
30-127). The engine reads all of these at
`external/labrador/engine/assets/sound_bank_loader.cpp:50-97`. The source
folder holds exactly the 24 listed waves, plus `XWBTool.exe` and `cmd.txt`.
The built bank has 24 named entries in the same order. Each entry is
uncompressed PCM and is byte-identical to its source's `data` chunk, so the
bank is the same size as its sources: 154,388,016 B against 154,386,974 B. The
bank has no loop regions, and no source has a `smpl` loop chunk. Five songs
account for 147 MB of the bank. Every wave is 16-bit stereo 44.1 kHz except
`Whoosh2`, which is mono 48 kHz. Peak levels range from -23.2 dBFS to 0.0
dBFS, and data volumes as low as 0.03 make up for the difference.

## 2. Legacy inventory: replace or retire

**Kind** is how the runtime uses the item. **W** is a fire-and-forget wave
(`play_wave`, which returns no handle and cannot be paused or stopped,
`external/labrador/engine/audio/sound_bank.h:123-126`). **E** is a single named
effect voice. **L** is an effect played looped. "Replace with" names a new cue
from [section 4](#4-the-new-cue-list). In every row the legacy wave itself is
retired.

### 2.1 Bank waves

| # | Wave (`sound_bank_1.json` line) | Source format, length | Every runtime use | Kind | Disposition |
|---|---|---|---|---|---|
| 0 | `BowlingBallRoll` (:4) | PCM 16/2/44.1k, 0.930 s, peak -23.2 dBFS | Roller loop: instances `roller_a0..b3` (:64-95), named in `tuning.json:168-169`. It is also `weapons.roller.shoot_sound` (`tuning.json:166`), but that name is never played; see [trap 1](#33-traps-a-replacement-must-know) | L | Replace with `roller.loop`, `roller.start`, `roller.stop` |
| 1 | `caramelldansen` (:5) | 174.2 s, 30.7 MB, 717 ms trailing below -60 dBFS | Turbulence music, `levels/turbulence.json:7` | L (music gain) | Retire (commercial track). Replace with `music.turbulence` |
| 2 | `CartoonBoing` (:6) | 1.007 s | `player.sounds.jump` (`tuning.json:102`), played in `Player::start_jump` (`player.cpp`) | W | Replace with `player.jump` |
| 3 | `DeathImpactYellSingle` (:7) | 0.569 s | `player.sounds.death` (`tuning.json:101`), played on the alive-to-dead edge in `Player::update` (`player.cpp`) | W | Replace with `player.pop` (`STORY#1`). Map it to `death`, not to `respawn`: `backstory.md:78` puts the pop "as the paint comes off", and `TODO.md:36` calls it the "Respawn pop" only loosely |
| 4 | `dragostea_din_tei` (:8) | 214.1 s, 37.8 MB | King of the Hill music, `levels/king_of_the_hill.json:7`. It is also the music for three unloaded stages: `levels/unused/base.json:6`, `levels/unused/structure_test_old.json:6` and `levels/unused/test_1.json:6` | L (music) | Retire (commercial track). Replace with `music.king_of_the_hill`. Remove the three unused references, or the stages themselves (`GAP#8.6`) |
| 5 | `DrumRoll` (:9) | 4.888 s | `results_menu.sounds.fill` (`presentation.json:192`). Looped at `results_menu.cpp:319` only when no reveal ran; stopped at :39 and :63 | L | Replace with `results.fill`. That path runs only in solo practice or debug ([trap 4](#33-traps-a-replacement-must-know)) |
| 6 | `holly_dolly` (:10) | 174.5 s, 30.8 MB | Close Quarters music, `levels/close_quarters.json:7`. Movement Course music at volume 0.0 until 2026-10-14, when the stage became silent. The editor's new-level default, `editor/level_document.cpp:212` | L (music) | Retire (commercial track). Replace with `music.close_quarters`. Change the editor default in the same commit |
| 7 | `LaserGun` (:11) | 0.307 s | `weapons.bucket.shoot_sound` (`tuning.json:204`), played once per throw at `weapon_bucket.cpp:29-35` | W | Replace with `bucket.throw` |
| 8 | `party_horn` (:12) | 1.045 s | `results_menu.sounds.winner` (`presentation.json:191`), played once at `results_menu.cpp:64`, and on a draw too | W | Replace with `results.winner` and `results.draw` |
| 9 | `slide_whistle_up` (:13) | 1.992 s | `match.sounds.zoom_out` (`tuning.json:28`). Started at time-up (`level.cpp:194-195`), hard-stopped when `match.zoom_out` (2.0 s, `tuning.json:5`) ends (`level.cpp:207`). Paused and resumed with the level (`Level::pause_audio`/`resume`, `level_audio.cpp`) | E | Replace with `match.time_up` and `match.glass_out` |
| 10 | `smash_countdown` (:14) | 5.375 s | `match.sounds.countdown` (`tuning.json:27`). Played once when the countdown starts (`level.cpp:155-156`) | W | Retire. The name suggests audio taken from another game, and the wave is longer than the 3.0 s countdown (`tuning.json:4`). Replace with `match.count_beat` and `match.go` |
| 11 | `SplittingFireWood` (:15) | 0.124 s | `player.sounds.damage` (`tuning.json:100`), throttled by `damage_sound_delay` 0.25 s (`tuning.json:97`), played in `Player::on_projectile_contact` (`player.cpp`) | W | Replace with `player.hurt` |
| 12 | `Steamboat` (:16) | 122.7 s, 21.6 MB | **None.** It was the level music until `58e0c90` (2023-12-23). Only the stale cue sheet names it (`sounds/sound list.txt:48`, `sound_bank_1/cmd.txt:9`) | none | Retire with no replacement. Delete it from `waves` so the recipe stops compiling it (`cmake/build_wave_bank.cmake:49-56`) |
| 13 | `ThunderCrack` (:17) | 3.347 s | `player.sounds.respawn` (`tuning.json:103`), played in `Player::respawn` (`player.cpp`) | W | Replace with `player.respawn` (and `player.redraw`, new) |
| 14 | `Top_Of_The_Morning` (:18) | 148.0 s, 26.1 MB, peaks at 0.0 dBFS | `main_menu.music` at volume 0.03 (`presentation.json:111`). Looped by `MenuPage::play_music` (`menu_page.cpp:294-298`) from every main-menu page's `init()`, and stopped at `main_menu_stage_select.cpp:56` and, for a debug start, `main_menu.cpp:22` | L (music) | Retire. Its source is unknown, and it may be the fourth commercial track. Replace with `music.menu` |
| 15 | `UI_Clicks01` (:19) | 0.122 s | `menu_style.sounds.confirm` (`presentation.json:50`); `pause_menu.window_open_sound` (`presentation.json:145`); `match.sounds.click` (`tuning.json:30`, reveal click at `level_intro.cpp:360`) | W | Replace with three cues: `ui.confirm`, `ui.pause_open`, `match.reveal_click` |
| 16 | `UI_Clicks14` (:20) | 0.179 s | `menu_style.sounds.direction` (`presentation.json:49`); `match.sounds.hover` at 0.6 (`tuning.json:29`, reveal hover at `level_intro.cpp:356`) | W | Replace with two cues: `ui.move` and `match.reveal_hover` |
| 17 | `UI_Clicks17` (:21) | 0.186 s | `menu_style.sounds.cancel` (`presentation.json:51`) | W | Replace with `ui.cancel` |
| 18 | `UIerror2` (:22) | 0.643 s. Embedded author: John Lencioni, 2002 | `main_menu.sounds.error` (`presentation.json:113`), played at `main_menu_team_select.cpp:59` | W | Replace with `ui.error` |
| 19 | `VulcanMachineGunSeries` (:23) | 6.788 s | Mister loop: instances `mister_a0..b3` (:96-127), named in `tuning.json:188-189`. It is also `weapons.mister.shoot_sound` (`tuning.json:184`), which is never played | L | Replace with `mister.loop`, `mister.start`, `mister.stop` |
| 20 | `WaterSplashing` (:24) | 0.166 s | `paint.splash_sound` at 0.1 (`tuning.json:75`), played at `structure_paintable.cpp:109-113`, at most once per projectile contact per structure, with no global limit | W | Replace with `paint.splash`: 4-6 variants and a rate limit |
| 21 | `WaterSprayIntoBucket` (:25) | 13.306 s, peak -18.6 dBFS | Sprayer loop: instances `sprayer_a0..b3` (:32-63), named in `tuning.json:136-137`. It is also `weapons.sprayer.shoot_sound` (`tuning.json:132`), which is never played | L | Replace with `sprayer.loop`, `sprayer.start`, `sprayer.stop` |
| 22 | `Whoosh2` (:26) | **mono 48 kHz**, 0.277 s. Embedded author: Peter Comley, 2005 | `main_menu.sounds.ready` (`presentation.json:114`), played at `main_menu_players.cpp:287` and `main_menu_stage_select.cpp:70` | W | Replace with `ui.ready` |
| 23 | `WoodRattle` (:27) | 0.624 s | `weapons.sniper.shoot_sound` (`tuning.json:152`), played once per shot at `weapon_sniper.cpp:30-37` | W | Replace with `sniper.shot` |

### 2.2 Effect instances

| Item | Where | Use | Disposition |
|---|---|---|---|
| 24 per-wave instances from `create_effect_instance_for_each_wave` | `sound_bank_1.json:29`; created at `sound_bank_loader.cpp:60-67` | Only six are ever resolved as effects: `slide_whistle_up`, `Top_Of_The_Morning`, `DrumRoll`, `holly_dolly`, `dragostea_din_tei` and `caramelldansen`. The other 18 are never used | Retire the flag. List each new music, loop and stoppable cue as a named instance |
| `sprayer_a0..a3`, `sprayer_b0..b3` | `sound_bank_1.json:32-63`; `tuning.json:136-137` | One private loop voice per player | Replace: rebuild against `sprayer.loop` |
| `roller_a0..b3` | `:64-95`; `tuning.json:168-169` | as above | Replace: rebuild against `roller.loop` |
| `mister_a0..b3` | `:96-127`; `tuning.json:188-189` | as above | Replace: rebuild against `mister.loop` |

Only four of each weapon's eight instances can sound in one match.
`sound_index` is the view index (`player_builder.cpp:52, 82`), which is unique
across both teams, so view *i* uses `_a<i>` or `_b<i>` and never both. Four per
weapon would be enough. Changing that is a schema decision, because
`tuning.cpp:311-328` requires exactly four per team.

### 2.3 Legacy files and names outside the live bank

| Item | Where | What it is | Disposition |
|---|---|---|---|
| `unused/wave_bank_1.json` | `game/content/sounds/unused/` | An older six-wave definition (`UIerror2`, `UI_Clicks14`, `UI_Clicks17`, `UI_Clicks01`, `Top_Of_The_Morning`, `Whoosh2`, lines 4-9) and a lowercase instance, `top_of_the_morning` (:13-19), whose `volume`, `pitch` and `pan` fields the current loader ignores. Nothing references it, but the build stages it beside the exe. The folder holds no waves | Retire (delete). That stops it being revived as a second bank. Part of `GAP#8.6` |
| `sound list.txt` | `game/content/sounds/` | The 2023 cue sheet. It names `WoodPlankFlicks` (:22) as the fill, though the shipping fill is `DrumRoll`, and it has placeholders `Title ?????` (:10) and `WINDOW_OPEN_SOUND ????` (:15). It lists `Steamboat` (:48) and sorts the weapons into looping and single-shot (:52-59). Staged beside the exe | Retire (delete). This page supersedes it |
| `WoodPlankFlicks` | `sound list.txt:22` only | A cue name with no wave anywhere | Retire. `results.fill` covers the role |
| `cmd.txt` | `game/content/sounds/sound_bank_1/` | XWBTool usage notes naming the absent `Explo1.wav` and `Explo2.wav` (:1-4), and a hand-written 24-wave build line (:9) that would rebuild the legacy bank | Retire (delete). `cmake/build_wave_bank.cmake` is the recipe |
| `XWBTool.exe` | `game/content/sounds/sound_bank_1/` (tracked; MIT, `NOTICE:31`) | The bank compiler | Keep, unless `POL#22` changes the tool. It moves with the bank folder if the bank is renamed |
| `sound_bank_1.xwb`, local and staged | `game/content/sounds/`, `out/build/x64-debug/game/sounds/`, `out/build/x64-release/game/sounds/` (all identical) | The built legacy bank | Retire. Delete all three before the first replacement build, because when sources are missing the recipe reuses a bank that is not older than its definition (`build_wave_bank.cmake:17-23`) |
| Music in `levels/unused/` | `base.json:6`, `structure_test_old.json:6`, `test_1.json:6`. `level_0.json` has no `sound` block and could not load | Unloaded stages | Retire with the stages, or point them at the new music (`GAP#8.6`) |
| Movement Course placeholder note | `levels/movement_course.json:6` | Said the music was muted pending replacement | Retired 2026-10-14: the note now says the stage is deliberately silent |
| Review fixtures named after the legacy set | `out/review-2026-09-26-data/` (git-ignored, `.gitignore:374`): 24 placeholder waves of 8,864 B each under `authored/sounds/sound_bank_1/`, a 213,460 B `package/ColourWars-windows-x64/sounds/sound_bank_1.xwb`, a 22 B `bank-fix-trlmi5xc/stage/another_private_bank.xwb`, and five `sound_bank_1.json` files (two of 1,821 B, two of 1,802 B and a 28 B stub) | Synthetic stand-ins from the 2026-09-26 review's packaging checks. They are not the legacy audio (the `.xwb` differs from the real bank from byte 25), but they carry the legacy file names | Retire (delete the folder) before `POL#23`, so that no stray file named `sound_bank_1.xwb` or `WaterSplashing.wav` can be mistaken for, or copied into, the replacement set |
| Release ZIPs already built | `out/build/x64-release/packages/ColourWars-windows-x64.zip` and the `out/validation/*/…/ColourWars-windows-x64/sounds/` trees | Checked: they hold only `sound_bank_1.json`, no `.xwb` or `.wav` | Nothing to retire. They are rebuilt by `POL#23`; the CI ZIP check (`ci.yml:90-92`) keeps guarding them until it is changed |

### 2.4 Provenance of the legacy set

None of this is verified. It is recorded so that the NOTICE revision in
`POL#23` can be accurate.

- **Commercial songs.** `caramelldansen`, `dragostea_din_tei` and `holly_dolly`
  are named after well-known commercial songs. NOTICE says there are four
  commercial tracks, but it does not say whether the fourth is `Steamboat` or
  `Top_Of_The_Morning`, and the author does not know (2026-10-14). Both are
  retired either way, so NOTICE can keep the count without naming the fourth.
- **Countdown.** `smash_countdown` is probably audio taken from a game. NOTICE's
  "four music tracks" statement does not cover it.
- **Embedded authors.** Two waves name one: `UIerror2` (John Lencioni, Sound
  Forge 4.5, 2002) and `Whoosh2` (Peter Comley, Sony Sound Forge 8.0, 2005).
- **The rest.** The other sound effects come in three naming styles: CamelCase
  descriptive names, a numbered `UI_ClicksNN` pack, and snake_case
  `party_horn`/`slide_whistle_up`. That points to at least three unrecorded
  sources.
- **NOTICE sizes.** NOTICE:51-52 and README.md:309-310 give the sources as
  148 MB and the bank as 154 MB. Both are about 154 MB (147 MiB), because the
  bank is raw PCM. Correct the figures when the text is revised.

### 2.5 How completeness was checked

Every name in `waves`, every `"wave"` and `"name"` in `sound_effect_instances`
(24 waves, 24 instances, each instance on one of three waves), every `.wav`,
`.xwb`, `.mp3`, `.ogg` and `.xwm` in the tree (outside `.git` and the engine's
own samples and tests), and every hit for the 24 wave names, `sound_bank_1`,
`play_wave`, `play_effect`, `stop_effect`, `pause_effect`, `resume_effect`,
`set_effect_volume`, `resolve_wave`, `resolve_effect`, `play_music`,
`music_gain` and `sfx_gain` across `game/`, `editor/`, `scripts/`, `cmake/`,
`.github/`, the content JSON and the top-level and `docs/` text was matched
against sections 2 and 3. The engine's own sample and test banks
(`external/labrador/samples/audio/`, `external/labrador/tests/audio/`) belong to
Labrador and are out of scope.

## 3. The switchboard: where cue names live

A replacement has to update every site in this section. No C++ file selects a
wave by literal name. Data chooses every cue, and the one exception is the
editor default.

### 3.1 Data keys

| File | Key (line) | Resolved as | Resolved at | Validated at |
|---|---|---|---|---|
| `tuning.json` | `match.sounds.countdown` (:27) | effect, in **the level's** bank (since 2026-10-15) | `level.cpp` | `tuning_validation.cpp:211`, once per stage (`content_validation.cpp:33-34`) |
| | `match.sounds.zoom_out` (:28) | effect | `level.cpp:65-66` | `tuning_validation.cpp:215` |
| | `match.sounds.hover` (:29), `click` (:30) | wave | `level.cpp:80-81`, only when the opening runs | `tuning_validation.cpp:217-218` |
| | `paint.sound_bank`, `paint.splash_sounds`, `capture_sound`, `dud_sound`, `impact_sounds` (2026-10-15) | waves | Level-owned `PaintAudio`; surfaces report contact results | `GameTuning::validate_resources`, every variant and projectile kind |
| | `player.sound_bank` (:98), `player.sounds.*` (:100-103) | wave | the `Player` constructor (`player.cpp`) | `tuning_validation.cpp:110-117` |
| | `weapons.<w>.sound_bank` (:131, :151, :165, :183, :203) | bank | `weapon.cpp:49` | |
| | `weapons.<w>.shoot_sound` (:132, :152, :166, :184, :204) | wave | `weapon.cpp:52-53` | `tuning_validation.cpp:159-160` |
| | `weapons.<w>.loop_sounds.team_a/team_b` (:136-137, :168-169, :188-189) | effect | `weapon.cpp:50-51, 324-344` | `tuning_validation.cpp:177-186` |
| `presentation.json` | `menu_style.sound_bank` (:47) | bank for all menus | `menu_page.cpp:11` | |
| | `menu_style.sounds.direction/confirm/cancel` (:49-51) | wave | `menu_page.cpp:16-18` | `presentation.cpp:842-844` |
| | `main_menu.music` (:111) | effect | `main_menu.cpp:17`; also by name at `controls_settings_menu.cpp:91-96` | `presentation.cpp:847` |
| | `main_menu.sounds.error/ready` (:113-114) | wave | `main_menu.cpp:15-16` | `presentation.cpp:845-846` |
| | `pause_menu.window_open_sound` (:145) | wave | `pause_menu.cpp:67-68` | `presentation.cpp:848` |
| | `results_menu.sounds.winner/fill` (:191-192) | wave / effect | `results_menu.cpp:15-16` | `presentation.cpp:849-850` |
| `levels/*.json` | `sound.sound_bank_name`, `music_name`, `music_volume` (`close_quarters.json:6-8`, `king_of_the_hill.json:6-8`, `turbulence.json:6-8`; `movement_course.json` names only the bank). `music_name` and `music_volume` are optional as a pair: a stage with neither is silent | effect | read at `level_loaded_info.cpp:255-266`, passed through `level_builder.cpp:97-99`, resolved at `level.cpp:62-64` | `level_loaded_info.cpp:170-179` |
| `sound_bank_1.json` | `waves` (:4-27), `sound_effect_instances` (:30-127) | the bank | `sound_bank_loader.cpp:50-97` | |
| `editor/level_document.cpp:212` | new-level `sound` block (`holly_dolly`, 0.3) | written into new stages | | `editor/level_json.cpp:253-258` checks only that the names are non-empty (`ED#3`; closed 2026-10-17: the editor now also warns when the bank, music or sting is not in the source bank definition, see [level editor, Resource names](level-editor.md#resource-names)) |

Sites that read no cue name of their own but still play or resolve the cues
above:

| Site | What it does with audio | What the replacement must keep in mind |
|---|---|---|
| `game/debug/console/debug_menu_page.cpp:103, 246, 251, 256, 264` | The Debug-only debug menu (`DebugMenuPage : MenuPage`, `debug_menu_page.h:22`) plays `menu_style` direction, confirm and cancel | `ui.move`, `ui.confirm` and `ui.cancel` are heard here too; nothing to change unless the debug menu wants its own cues |
| `game/states/main_menu/stage_preview.cpp` and `level_object_builder.cpp` | Stage previews build real `StructurePaintable`s. Since 2026-10-15 surfaces report contact results; Level owns paint audio, so previews resolve no paint voices and play none | Every paint cue is checked at startup; match construction resolves the same choices in `PaintAudio` |
| `game/debug/tune/tune_scope.cpp:26`; `tune_target.cpp:31, 56, 90` | `tuning.match.sounds.*.volume` is live-tunable; a tuned candidate is re-validated against the loaded banks | New `match.sounds.*` slots inherit live tuning. `debug_console/tune_document_checks.cpp` (`check_tune_scope`) pins the list |
| `game/config/play_settings.h`; `save.cpp`; `controls_settings_menu.cpp` (`apply_settings`); `game/config/sound_groups.{h,cpp}`; `GameTuning::sound_references`, `match_sound_references`, `Presentation::sound_references` | The player's 0-100 music and SFX volumes are the `music` and `sfx` engine sound-group volumes. Every listed wave and effect is assigned one group at load, emitters play authored levels only, and Apply calls `sound_groups::apply`. The Controls volume preview is the one ungrouped sound. A process started with `COLOURWARS_MUTE` set (every check script sets it) holds both groups at zero and puts the preview in a third `muted` group | A new cue slot goes in a reference list with its group, or it plays at full volume whatever the setting. Room tone and stings need a deliberate choice of which. `story_audio`'s `check_sound_groups` plays every listed sound under each muted group; `scripts/acceptance/settings.cpp` pins the stored values |
| `game/states/match/game_states.cpp:159-160, 186-203, 270-284, 305, 422-440`; `game/states/match/game_level_dev_tools.cpp` (`debug_sync_audio`); `game/debug/debug_director_hooks.cpp:291, 432, 600-601`; `game_commands.cpp:292`; `replay_commands.cpp:242, 335` | The match's audio lifecycle: the old level is destroyed before the new one is built because its destructor stops music in the shared bank; suspend on cover or focus loss, resume on return; the debug clock's `debug_sync_audio` | Any new looping or stoppable cue (`player.redraw`, `room.tone`, weapon `start`/`stop`) must join `Level::suspend`/`resume`/`pause_audio` (`level.h:72-86`, `level_audio.cpp`). Since `HYG#50` (2026-10-30) that means making it a `MatchVoice` and registering it with the match's `MatchVoices` ([match_voices.h](../game/objects/level/match_voices.h)), which the Level's `MatchAudio` owns ([match_audio.h](../game/objects/level/match_audio.h)). `scripts/acceptance/debug_console/director_checks.cpp:97-106` counts the syncs |
| `game/main.cpp:107`; `content_validation.cpp:9-34`; `resource_validation.h:37-47` | Startup validation of every name above against the loaded banks | Unchanged in shape; extend it for every new slot (section 4) |

Validation can be fooled in a fresh clone. A silent bank accepts any name
(`external/labrador/engine/audio/sound_bank.cpp:36-44, 60-66`), so a misspelt
cue fails only on a machine that has the real bank.

### 3.2 Build, packaging, checks and documents

| Site | What changes when the bank does |
|---|---|
| `game/content/manifest.json:36-44` | The bank entry, marked `"optional": true` with a comment about undistributable audio (:39) |
| `cmake/build_wave_bank.cmake` | Waves come only from `waves` (:37-56); the bank is built only when every source is present (:58-68); an existing bank not older than the definition is reused when inputs are missing (:17-23); the tool runs as `XWBTool -f -y -o` (:91). An instance whose wave is missing from `waves` is silently added by the loader (`sound_bank_loader.cpp:93-96`, despite the comment at :90-92), so `waves` does not fully control what gets built |
| `game/CMakeLists.txt:180-192, 201-218` | `BANK_NAME=sound_bank_1`; the staging loop also mirrors `sound list.txt` and `unused/` |
| `cmake/stage_wave_bank.cmake:7-17` | Copies the bank, or removes a stale staged copy |
| `cmake/release_assets.cmake:27, 49-54, 70-71` | The release ships only the definition, and the build stops unless every bank is optional |
| `.github/workflows/ci.yml:90-92, 111-118` | Rejects `.xwb`, `.wav` and `.mp3` in the ZIP; the "A clone with no audio still starts" step |
| `scripts/check-startup.ps1:23-25, 185-206`; `check-movement-feedback.ps1:188`; `check-workshop-playable.ps1:178`; `check-workshop-style.ps1:196` | Require the bank to be absent, or accept the exact "no audio" stderr line |
| `scripts/acceptance/*`: `ammo.cpp:103`, `movement.cpp:42`, `movement_course.cpp:29`, `paint.cpp:39`, `workshop_player.cpp:335`, `workshop_terrain.cpp:154`, `debug_console/cpu_level.h:64` | Register `SoundBank::silent()` under the literal `"sound_bank_1"` (`movement.cpp` and `movement_course.cpp` now use `"paint_exe"`, as does `cpu_level.h`) |
| `scripts/acceptance/debug_console/tune_document_checks.cpp` (`check_tune_scope` samples), `debug_console/tune_checks.cpp` (`check_tune_commands`, the `menu_style.sounds.confirm.volume` bound) | Pin which sound keys can be tuned live |
| `.gitignore:369-372` | Ignores `*.wav`, `*.xwb` and `*.mp3`. Change this to suit the chosen source workflow |
| `NOTICE:41-56`, `README.md:255-265, 305-325`, `AGENTS.md:132` ("Audio: accepted replacement bank and optional fallback"), `docs/feature-roadmap.md:79, 87`, `docs/backstory.md:152, 158` | Text that describes the legacy set or its absence |
| `README.md:59, 76-83, 203` (`-RequireNoAudio`); `docs/feature-roadmap.md:17, 30, 98-108, 194-196`; `TODO.md:23, 36-37, 88`; `docs/level-editor.md:45, 100`; `docs/oop-guide.md:21, 26, 169-187`; `docs/polish-movement-course.md:14-15`; `docs/debug-console.md:316, 367` | Further text that names the legacy bank (`sound_bank_1.json`, `holly_dolly`), the "death sound", the silent ZIP, or how to add a wave. Revise each in the `POL#23` commit |
| `scripts/acceptance/movement_feedback_visual.cpp:547-548`, `workshop_playable_visual.cpp:317-318`, `workshop_style_visual.cpp:444-445`; `scripts/check-debug-console.ps1:312-313` | Visual probes set both volumes to 0 and load the real banks; the console check writes a save with both at 100. Unaffected by the bank's contents, listed so a search for audio finds no unexplained site |

### 3.3 Traps a replacement must know

1. **The looping weapons' `shoot_sound.name` is never played.** For the
   sprayer, roller and mister, `tuning.json:132, 166, 184` name a wave that is
   validated and resolved but never played. `Weapon::handle_shoot_sound`
   (`weapon.cpp:279-297`) plays only the loop instance, and only the
   *volume* comes from tuning. You hear the wave named by the instance in the
   bank JSON, so renaming the tuning entry changes nothing, and nothing checks
   that the two names agree. Either make that name `<weapon>.start`, or remove
   it from the schema.
2. **The countdown is still one oversized baked wave.** It is 5.375 s against
   the 3.0 s countdown, so the tail still overlaps live play. `POL#23` replaces
   it with individual beats and GO. Since 2026-10-15 it is a named effect,
   validated as an effect, paused/resumed with the level (including gain
   changes), and stopped when the level ends or is destroyed. Restarting can
   no longer leave an orphan countdown playing over the next match.
3. **The time-up transition now rings out.** Since 2026-10-15 the end of the
   camera zoom no longer hard-stops its effect. It remains pause-aware and
   is stopped when the level is destroyed. `POL#23` still replaces the legacy
   whistle with the time-up/glass cues; the picture stays silent while the
   person is present.
4. **Results after a reveal now play the fanfare.** Since 2026-10-15 the first
   results update plays it once, after the person has left. The fill loop is
   intentionally absent there: the reveal already showed the percentages and
   the results page has no bar-fill animation. Solo/debug without a reveal
   retain their animated bars, fill loop and completion fanfare. The legacy
   fanfare still serves draws too; `POL#23` supplies the distinct draw cue.
5. **The pause-open cue belongs to entering pause.** Since 2026-10-15 returning
   from confirmation (Back, No, or a lost pad during restart confirmation)
   recreates the initial page without replaying the open cue. Back/No still
   play cancel. Opening a new pause session still plays the open cue; the
   controls/audio page returns to the existing pause page.
6. **Every menu sound has a volume field.** Since 2026-10-17 direction,
   confirm, cancel, error, ready and pause-open are `{name, volume}` objects
   like the other menu cues, shipped at `1.0`, and play at volume × SFX
   (`MenuSound` in `game/states/menu_page.h`). The gain is `0..1`
   ([menu sounds](menu-presentation.md#menu-sounds)).
7. **A stage needs its `sound` block for the bank, but not music.** Since
   2026-10-14 `music_name` and `music_volume` may be left out together, and the
   stage is silent (`LevelLoadedInfo::has_music`; `Level` leaves `music_`
   unresolved and checks it at every call). The Movement Course is the one
   silent stage. The level editor accepts the same rule.
8. **Things that keep playing when the window loses focus.** Menu music and
   the results fill loop do not pause on focus loss; only minimising does
   (`external/labrador/engine/app/application.cpp:389-403`). In a match,
   focus loss reaches `GameLevel::on_deactivated` (`game_states.cpp:199-203`),
   and `Level::pause_audio` (`level_audio.cpp`, through `MatchAudio`) pauses the music, the
   time-up cue and the weapon loops, but not fire-and-forget waves.
9. **Weapon loops call play every tick.** They call `play_effect` on every
   held tick (`weapon.cpp:286-291`), relying on the audio backend treating
   `play` on an already-playing instance as a no-op (under `v0.5.0`'s SDL3
   backend). That has not been verified here. Every stop is
   a hard `stop_effect(..., true)`, so a loop's tail is cut off.
10. **Nothing limits voices.** The engine now mixes named sound-group volumes
    (this game's Music and SFX, `game/config/sound_groups.h`), but it still has no
    master gain or voice cap, and its decision on report 6 does not cover one.
    Splashes arrive every tick from the sprayer and roller, so any limit has
    to be in the client.
11. **The first 0.25 s is damage-silent.** The damage timer starts at 0 and
    advances only while the player is alive (`Player::update`, `player.cpp`).
12. **Debug speed does not scale audio** (`game/debug/commands/game_commands.cpp:265`).
    Do listening passes at 1×.
13. **A named effect instance is one voice, shared by every owner.** The
    menu music, each level's music, the time-up cue and the results fill are
    single instances in one bank, so a second `play` restarts the same voice
    and any `stop` silences it for everyone. That is why `GameLevel` destroys
    the old level before building the new one (`game_states.cpp:159-160`). A
    cue that must overlap itself (two players' `player.redraw`, a sting over
    its own tail) needs one instance per voice, as the weapon loops already
    have.

## 4. The new cue list

Every cue the finished game needs. **Tier 1** is the first polished reference
match: Close Quarters, movement, sprayer, roller, UI, match flow and the
backstory beats. **Tier 2** is the remaining weapons, arenas and screens, needed
before final acceptance. **Tier 3** is quiet detail, assessed one cue at a time.
Polish plan §5 (lines 430-431) allows a visual idle accent to stay silent.

The trigger locations and line numbers below were captured during inventory.
The current implementation status is in [section 9](#9-runtime-migration-and-remaining-integration);
the hook column records the work identified before that migration.

**Hook:** *exists* means a play call was already there, so only data changes.
*Slot* means there is an event point in code but no sound call, so a tuning slot
and a `play_wave` call must be added. *Add* means there is no event yet, so new
detection logic is needed. Every new slot must be added to startup validation
(`tuning.h:204-209`, `resource_validation.h:37-47`).

### 4.1 Music

| Id | Trigger | Loop | Hook | Tier | Replaces |
|---|---|---|---|---|---|
| `music.menu` | Main-menu pages | yes | exists: `main_menu.music`; started at `main_menu.cpp:198, 329, 478` and elsewhere | 1 | `Top_Of_The_Morning` |
| `music.close_quarters` | Countdown start (`level.cpp:154`) | yes | exists: level `music_name` | 1 | `holly_dolly` |
| `music.king_of_the_hill` | as above | yes | exists | 2 | `dragostea_din_tei` |
| `music.turbulence` | as above | yes | exists | 2 | `caramelldansen` |
| `music.results` | Results and end screens | yes or a sting | add: `results_menu.cpp` resolves no music (`GAP#5.1`) | 2 | — |
| `music.end_sting` | Time-up, instead of the hard stop at `level.cpp:192` | no | add | 2 | — |

### 4.2 Match flow and the backstory

| Id | Trigger | Loop | Hook | Tier | Replaces |
|---|---|---|---|---|---|
| `match.count_beat` | Each 3-2-1 change (`level.cpp:158-166`) | no | add: one edge per beat, so the sound follows `match.countdown` | 1 | `smash_countdown` |
| `match.go` | `start_timer_ <= 0` (`level.cpp:169-172`) | no | add | 1 | `smash_countdown` |
| `match.time_up` | `timer_ <= 0` (`level.cpp:183-196`) | no | exists (`match.sounds.zoom_out`) | 1 | `slide_whistle_up` |
| `match.glass_out` | The pull back into the monitor | no | exists, the same site. Make it fit 2.0 s or let it ring out (trap 3) | 1 | `slide_whistle_up` |
| `match.glass_in` | The push through the glass (`level_intro.cpp:89-97`) | no | add | 2 | — |
| `match.reveal_hover` | The cursor reaches a team: reveal `level_intro.cpp:354-357`; opening preview, `previewing_a/b` edges at :57-58 | no | exists (reveal); slot (opening, `update_opening` :148-167 needs the before/after pattern) | 1 | `UI_Clicks14` |
| `match.reveal_click` | The winner is clicked (`level_intro.cpp:358-361`); the same instant fills the slot and shows the coverage (`backstory.md:97`, `level_intro.cpp:435-455`), so one cue covers all three | no | exists (`match.sounds.click`) | 1 | `UI_Clicks01` |
| `match.reveal_close` | Draw: the program closes without saving | no | add: the same click fires today (:358) | 2 | — |
| `match.celebrate`, `match.slump` | The reveal's react window (`level_intro.cpp:292-294, 489`) | no | add | 1 | — (`party_horn` in spirit) |
| `match.colour_in` | Figures fill with team colour as the opening ends (`level_intro.cpp:155-162`): the backstory's "figures come alive" beat (`backstory.md:61-62`) | no | slot | 2 | — |
| `match.skip` | Intro skipped (`level_intro.cpp:140-146`) | no | slot | 2 | — |
| `match.undo` | The opening's undo (`level_intro.cpp:51, 62`) | no | add | 2 | — |
| `match.last_ten` | Each second at 10 s or less (`level.cpp:183-184`) | no | add (`GAP#5.4`); must not give away the score | 2 | — |
| `room.sigh` | Opening leave beat, `pose.sigh` (`level_intro.cpp:64-66`) | no | add: a `match.sounds.sigh` slot (`STORY#2`) | 1 | — |
| `room.chair` | `pose.stand` (`level_intro.cpp:67`); reused when the person sits and leaves in the reveal (:320-330) | no | add (`STORY#2`) | 1 | — |
| `room.tone` | While the monitor is shown, before the push and in the reveal | yes | add: it must obey `pause_audio` | 2 | — |
| `room.footsteps` | `pose.leave` (`level_intro.cpp:68`) | no | add | 3 | — |
| `room.breath`, `match.waver`, `match.cheat` | Person settles; the cursor wavers (`level_intro.cpp:339-342`); frozen figures cheat | no | add | 3 | — |

### 4.3 Player and movement

| Id | Trigger | Loop | Hook | Tier | Replaces |
|---|---|---|---|---|---|
| `player.jump` | `Player::start_jump`, every jump kind (`player.cpp`) | no | exists | 1 | `CartoonBoing` |
| `player.land` | Airborne to supported (`Player::end_contacts`, `player.cpp`); scale by `support_impact_speed_` | no | slot | 1 | — |
| `player.step` | Gait contact while supported and moving | no | add: a distance accumulator in `update_movement` (`player.cpp`) or contact frames in the run cycle; 4-6 variants, rate-limited | 1 | — |
| `player.skid` | Reversal at speed (`Player::end_contacts`, `player.cpp`) | no | slot: threshold plus latch; nothing on small corrections | 1 | — |
| `player.hurt` | Projectile damage (`Player::on_projectile_contact`, `player.cpp`) | no | exists | 1 | `SplittingFireWood` |
| `player.pop` | Elimination: the paint comes off (`Player::update`, `player.cpp`) | no | exists (`player.sounds.death`) | 1 | `DeathImpactYellSingle` (`STORY#1`) |
| `player.redraw` | The respawn redraw, driven from the dead branch (`Player::update`, `player.cpp`) | yes | add: one effect instance per player; must pause with the match | 2 | — |
| `player.respawn` | Back in play (`Player::respawn`, `player.cpp`) | no | exists | 1 | `ThunderCrack` |
| `player.step_painted` | Step or landing on painted tiles | no | add: needs a support-tile ownership query | 2 | — |
| `player.bonk`, `player.drop` | Ceiling hit (`Player::on_structure_contact`, `player.cpp`); drop-through (`Player::update_movement`, `player.cpp`) | no | slot | 3 | — |
| `player.hit_confirm` | The shooter's projectile hurt someone | no | exists (`player.cpp`, wired in `WOW-AUDIO`; re-authored master pending listening) | 3 | — |

### 4.4 Weapons and paint

| Id | Trigger | Loop | Hook | Tier | Replaces |
|---|---|---|---|---|---|
| `sprayer.loop` | Fire held and affordable | yes | exists (`weapon.cpp:279-297`) | 1 | `WaterSprayIntoBucket` |
| `sprayer.start`, `sprayer.stop` | Loop start and stop edges | no | add: `handle_shoot_sound` keeps no edge state. Stop must not fire on death or teardown (`weapon.cpp:298-305`, `Level::~Level` in `level_audio.cpp`) | 1 | — |
| `roller.loop` | Fire held | yes | exists | 1 | `BowlingBallRoll` |
| `roller.start`, `roller.stop`, `roller.lift`, `roller.settle` | Edges; leaving and meeting the ground while rolling (`Player::end_contacts`, `player.cpp`) | no | add | 1 | — |
| `weapon.empty` | Fire held without enough paint (`weapon.cpp:232-234, 262-263`) | no | slot: an edge latch, rate-limited while held | 1 | — |
| `weapon.recovered` | Affordability returns, or the tank fills (`weapon.cpp:248-256`) | no | slot | 1 | — |
| `mister.loop`, `mister.start`, `mister.stop` | as for the sprayer | loop yes | loop exists; edges add | 2 | `VulcanMachineGunSeries` |
| `sniper.shot` | Shot fired (`weapon_sniper.cpp:30-37`) | no | exists | 2 | `WoodRattle` |
| `sniper.ready` | Cooldown ends while affordable (`POL#14`) | no | slot (`weapon.cpp:232-234`) | 2 | — |
| `bucket.throw` | Throw (`weapon_bucket.cpp:29-36`) | no | exists | 2 | `LaserGun` |
| `paint.splash` | A projectile paints at least one tile (`structure_paintable.cpp:109-113`) | no | exists: add variants and a per-structure or global rate limit | 1 | `WaterSplashing` |
| `paint.capture` | A tile changes team, as opposed to a friendly repaint | no | add: `PaintTile::paint` returns nothing (`paint_tile.cpp:61-70`) | 2 | — |
| `paint.dud` | A projectile retired on bare geometry (`projectile.cpp:266-272`) | no | add | 2 | — |
| `paint.impact.<projectile>` | A splash per projectile kind (`POL#11`) | no | add: splash is in `PaintTuning` (`tuning.h:129-130`), not per projectile | 2 | — |
| `weapon.blocked` | A shot blocked at cover (`projectile.cpp:181-188`) | no | slot (`POL#14`) | 3 | — |
| `bucket.slosh`, `tool.drip` | Movement slosh; idle drip (`POL#12`) | no | add. Silent by default; off under reduce-effects (`POL#13`) | 3 | — |
| `world.ambience.<arena>`, `world.detail` | "Rooms at rest" (polish plan :391): a turning fan, distant machinery, an occasional pipe droplet, per arena | bed yes; details no | add: needs a per-level ambience key beside `music_name` and a pause-aware instance (trap 13). Assess each detail on its own; a visual accent may stay silent | 3 | — |

### 4.5 Menus and between rounds

| Id | Trigger | Loop | Hook | Tier | Replaces |
|---|---|---|---|---|---|
| `ui.move` | Focus or value change: 19 sites, 17 outside the Debug-only menu, e.g. `main_menu.cpp:234`, `pause_menu.cpp:185`, `end_menu.cpp:50`, `controls_settings_menu.cpp:148` | no | exists | 1 | `UI_Clicks14` |
| `ui.confirm` | Proceed or select | no | exists | 1 | `UI_Clicks01` |
| `ui.cancel` | Back or quit | no | exists | 1 | `UI_Clicks17` |
| `ui.error` | Refused, e.g. a one-team roster (`main_menu_team_select.cpp:59`) | no | exists | 1 | `UIerror2` |
| `ui.ready` | A seat joined; a stage marked READY | no | exists. Plays at its authored pitch for every seat; a per-seat pitch was declined with `REV#43` (6.3) | 1 | `Whoosh2` |
| `ui.pause_open` | Pause pushed (`pause_menu.cpp:342`) | no | exists: stop it firing again on returns (trap 5) | 1 | `UI_Clicks01` |
| `ui.unready` | A seat leaves (`main_menu_players.cpp:272-276`) | no | exists as cancel | 3 | — |
| `ui.pad_lost`, `ui.pad_back` | Controller lost or back (`pause_menu.cpp:215-227`) | no | slot | 2 | — |
| `ui.count_in` | A shared count-in after pause or reconnect (`POL#18`) | no | add; reuse `match.count_beat` | 2 | — |
| `results.fill`, `results.winner`, `results.draw` | The non-reveal results path (`results_menu.cpp:60-65, 319`) | fill yes | exists. A draw still plays the fanfare today | 2 | `DrumRoll`, `party_horn` |
| `end.series` | Series complete (`end_menu.cpp:61, 78`) | no | add | 3 | — |
| `ui.volume_preview` | The SFX volume row changes (`controls_settings_menu.cpp:147-153`) | no | slot: today `ui.move` plays at the *old* gain because the setting is unapplied, so the player cannot hear the level being chosen | 3 | — |

Two pieces of mix work have no wave of their own: crossfades and ending stings
in place of `stop_effect(..., true)`, and music ducking under pause instead of
the hard pause. The arena-mix increment below implements these for the match;
menu/results music handoff still needs client ownership work (`GAP#5.1`).
`set_effect_volume` (`sound_bank.h:136`) is enough to build one.

### 4.6 Muted play: the visual counterpart of each cue

A desk audit for [`POL#47`](polish-plan.md#muted-play-cue-audit-pol47),
2026-11-12, from the code at `220d4809`. It maps every cue the game plays
today to what a player with the sound off sees instead. It closes no human
gate: nobody has played muted, and the `POL#24` review that would have was
waived. At that date `player.hit_confirm` was unhooked (declined under
`POL#23`); it was subsequently wired in the `WOW-AUDIO` pass. Lines are in
`game/`.

**State cues**, where the sound carries information:

| Cue | Played at | Visual counterpart |
|---|---|---|
| `weapon.empty` (all tools) | `objects/weapon.cpp:390` | The dry white cross over the figure (`objects/weapon_feedback.cpp:133`), and the aim marker's cross while the tool cannot afford a shot (`weapon_feedback.cpp:223`) |
| `weapon.empty` (sub) | `objects/sub_weapon.cpp:48` | The sub mark after PAINT is paper, not ink, whenever a press would not release the sub (`objects/interface_gameplay.cpp:201`); the cost tick on the meter shows how far off it is |
| `weapon.recovered` | `objects/weapon.cpp:402` | The team-colour bead over the figure (`weapon_feedback.cpp:144`; its rays drop under Reduce effects, the bead stays), and the aim marker leaving its cross |
| `sniper.ready` | `objects/weapon.cpp:431` | The aim marker's chevron replacing its two bars (`weapon_feedback.cpp:206`; [aim marker](polish/polish-aim-marker.md)). With **Aim marker** Off for that seat, none: see below |
| `tool.drip` (low paint) | `objects/weapon.cpp:417` | The PAINT label's ink tag (`interface_gameplay.cpp:163`) and the tank over the figure (`weapon_feedback.cpp:116`), both blinking, steady under Reduce effects (`POL#38`) |
| `match.count_beat`, `match.go` | `objects/level.cpp:231, 249` | The 3-2-1 and GO cards (`objects/countdown_cards.cpp:371`) |
| `ui.count_in` | the resume count-in (`states/resume_audio.h`) | The resume cards (`objects/level_opening.cpp:106`) |
| `match.last_ten` | `objects/level.cpp:280` | The closing-clock card from ten seconds, with a tick pair on each second (`interface_gameplay.cpp:293, 315`); Reduce effects keeps the card and drops the ticks |
| `match.time_up`, `match.glass_out` | `objects/level.cpp:306-309` | The camera's pull back through the glass and the closing clock running out; no time-up text. `REV#41` ([record](review/2026-11-10-project-review.md#no-on-screen-time-up-signal-rev41)) asked for one; the author declined a time-up banner on 2026-11-13 |
| `ui.pad_lost`, `ui.pad_back` | `states/connection_audio.cpp`, from a match (`states/game_states.cpp:428`) or a menu page (`states/menu_page.cpp:69`) | In a match the loss opens Pause headed **Controller lost** over the missing seats, and **All players connected.** when they return (`states/pause_menu.cpp:236-240`). The Players page marks a reserved, absent pad with **- Reconnect** (`states/main_menu_players.cpp:293`). Other menu pages show nothing: see below |
| `player.hurt` | `objects/player.cpp:1027` | The victim's hurt pose and keylined ticks, drawn in every view, and its pane's shake ([combat feedback](polish/polish-combat-feedback.md)). The shooter's side is `REV#37`, not filed again |
| `player.pop` | `objects/player.cpp:1081` | The elimination burst (`objects/combat_feedback.cpp:73`) and the figure leaving play |
| `ui.error` | `states/main_menu_team_select.cpp:73` | **Both teams need a player** shown on the same frame (`main_menu_team_select.cpp:74`) |
| `paint.dud` | the paint limiter (§9) | The white stop tick and beads at bare cover ([blocked shots](polish/polish-blocked-shots.md)) |
| `paint.capture` | the paint limiter (§9) | The tiles taking the shooter's colour |

**Action and mood cues**, which accompany something already on screen:
`player.jump`, `player.land`, `player.step`, `player.step_painted` and
`player.skid` (the figure's own motion and the contact puffs and flecks of
[movement contact](polish/polish-movement-contact.md)); `player.redraw` and
`player.respawn` (the pen redrawing the figure); the tool starts, loops and
stops, `sniper.shot`, `bucket.throw` and the sub throws (the muzzle phrase of
[weapon feedback](polish/polish-weapon-feedback.md) and the projectile itself);
`roller.lift` and `roller.settle` (the roller's contact swash); `paint.splash`
and `paint.impact.*` (the paint landing); every opening and reveal cue
(`room.*`, `match.reveal_hover`, `match.reveal_click`, `match.reveal_close`,
`match.glass_in`, `match.colour_in`, `match.skip`, `match.undo`,
`match.celebrate`, `match.slump`), each of which marks a beat drawn on the
monitor; the menu cues (`ui.move`, `ui.confirm`, `ui.cancel`, `ui.ready`,
`ui.unready`, `ui.pause_open`), each of which marks a focus, page or tile
change; `results.fill`, `results.winner`, `results.draw` and `end.series`
(the bars and lines of Results and the end page); and `ui.volume_preview`,
whose subject is the sound level itself, shown as the row's number. Music
carries no game state.

**The two cases with no counterpart**, neither filed:

- `sniper.ready` with Aim marker Off. The marker is the readiness cue the game
  offers, and Off is a per-seat choice that removes it. The sniper's paid shot
  still shows its muzzle phrase and its one-second cadence is fixed, so a muted
  player without the marker learns readiness by pressing. Turning the marker
  back on restores it.
- `ui.pad_lost` and `ui.pad_back` on the setup pages after Players, Results
  and the end page. Any pad drives those pages, and a match started with a
  seat's pad missing opens Pause on **Controller lost** on its first update
  (`states/game_states.cpp:432`), so no match time or choice turns on it.

If either should be a gap after all, the first is a note beside the Aim marker
option and the second a status line on those pages; both are the author's
call, not a correctness fault.

## 5. Sound direction: accepted

**Accepted by the author on 2026-10-14**, including the rule that the picture is
silent while the person is present. The technical targets in 5.2 are still
proposals for `POL#22` to confirm in production. It follows
the fiction in [backstory.md](backstory.md): a paint program on someone's old
PC, crude mouse-drawn figures, one empty palette slot, and a person seen only as
a bezel, cursor and silhouette.

### 5.1 Two worlds and the glass between them

- **The room** is outside the screen. Real, dry, close foley, slightly muffled:
  the chair, a breath and a sigh, footsteps, a mouse click, a CRT whine or PC
  fan. It is heard only in the opening, the reveal and the draw.
- **The picture** is everything the drawings do.
  - Paint is tactile liquid: wet slaps, drips, pressure hiss, and the roller's
    tacky drum.
  - The figures are mouse drawings, so their bodies sound drawn: a marker dab
    for a footstep, a paper flump for a landing, a sped-up marker scribble for
    the redraw, and a wet bubble pop when the paint comes off.
  - The tools are real mechanisms played slightly cartoonish: the sprayer's
    pump and valve, the roller's drum and creaking handle, the sniper's
    pressure release, the mister's atomiser fizz, and the bucket's slosh and tin
    clank. Each weapon must be identifiable with your eyes shut.
  - The sounds are hand-made, not synthetic. Crude art does not call for
    chiptune (polish plan §5, lines 434-435).
- **The glass.** The countdown push and the time-up pull back are audible
  crossings, such as a low-pass sweep or a soft whump. They replace the slide
  whistle.

**When the person is present, the picture is silent**, the way toys freeze when
a person is in the room (backstory). There is no match music in the opening or
the reveal. Today's code already starts the music at the countdown and stops it
at time-up. The figures' cheating gets only the quietest sounds. The picture's
sound returns with the winners' celebration and the losers' slump after the
click.

**UI sounds belong to the invented program**: short, dry clicks and blips with
their own character. Never use or imitate a real operating system's or
program's sounds. This extends the backstory's rule against tracing a real
program.

**Music** should sound like a small home-made ensemble that fits the crude
drawings: hand percussion, claps, toy or upright piano, ukulele or guitar,
whistle, kazoo-style leads. It should drive the matches and sound like an idle
bedroom desktop on the menu. Each arena gets its own track with a clean loop and
an ending sting. Results get a short loop or sting.

**Mix order**, loudest first: useful action cues (empty, hurt, elimination,
countdown beats), then weapon voices, then movement, then music, then
decorative detail. Decorative cues default to off or nearly off.

### 5.2 Technical targets

| Target | Proposal | Grounds |
|---|---|---|
| Container | One `.xwb` built by XWBTool with entry names (`-f`) | `resolve_wave` needs the names; `build_wave_bank.cmake:91` |
| Encoding | **MS-ADPCM** for the music in the historical single-bank plan (now **Ogg Vorbis** streams under `game/content/music/*.ogg`). PCM or MS-ADPCM for short effects. **Not xWMA** | The game's `sdl3` backend (adopted at `v0.5.0`) uses the engine's own `xwb_file` reader, which decodes PCM and MS-ADPCM and refuses xWMA and XMA by name (`external/labrador/engine/audio/xwb_file.cpp`). That keeps the same decoder across desktop and browser builds. XWBTool packs the waves it is given, so encoding happens earlier in the pipeline; confirm the encoder in `POL#22` |
| Sample rate | One rate for every wave. Proposal: 44.1 kHz | 23 of the 24 legacy waves use it; `Whoosh2` was the outlier |
| Channels | Mono for effects unless the stereo image matters; stereo for music and room tone | Effects are not panned today (no game call passes pan) |
| Size | Music loops of 60-120 s. Whole bank under about 40 MB | The legacy bank is 154 MB, 147 MB of it songs, which is past GitHub's per-file limit (NOTICE:51-52). MS-ADPCM is about a quarter of 16-bit PCM |
| Silence | Under 10 ms before the onset. Tails end on their own decay, with no padding | Legacy waves carry up to 717 ms of trailing padding below -60 dBFS (`caramelldansen`) |
| Loops | Author a loop region (`smpl` chunk) in every looping source, and check that the first and last samples join without a click | No legacy wave has one; the mister wave's first and last samples are about 700 (left) and 2,400 (right) steps apart, so it clicks when it loops. The engine reader reads the XWB loop region (`xwb_file.cpp`), which both the `sdl3` and `webaudio` backends loop on |
| Peaks and loudness | Peaks no higher than -1 dBFS. Master each class to one reference so the data volumes sit near 1.0 and only shape the mix | Legacy peaks range from -23 to 0 dBFS, made up for by volumes of 0.03 to 1.0. Menu sounds have no volume field at all (trap 6) |
| Variation | 4-6 variants for steps, landings and splashes; pitch jitter where it helps | `play_wave` takes pitch (`sound_bank.h:125-126`); `POL#13` |
| Length to fit | The time-up cue at 2.0 s or less, or allowed to ring out. Countdown beats as separate cues | `tuning.json:4-5`; traps 2 and 3 |
| Banks | Decide whether music gets its own bank | The match sounds resolve against the level's bank (`content_validation.cpp:33-34`), so splitting needs a small code change |

## 6. Production and provenance

### 6.1 The record each asset carries

Every replacement wave gets one record, kept in the repository beside the bank
definition (for example `game/content/sounds/PROVENANCE.md`), before it enters
`waves`.

| Field | Content |
|---|---|
| Bank name | The wave's name in `waves`, and the cue ids it serves |
| Creator / source | The person, or the library and the exact asset id or URL |
| Licence or permission | The licence name and version, or a written permission and where it is kept |
| Use covered | Covers bundling in the release ZIP and the built bank: yes or no |
| Source redistribution | May the editable source and the `.wav` be committed to this repository: yes or no |
| Attribution | The exact credit text, if one is required, and where it must appear (NOTICE, README, in-game credits) |
| Modifications | Trim, edit, loop points, gain, encoding |
| Production source | Path to the editable project (DAW session, recording) and the export settings |
| Date | When it was recorded or obtained |

An asset with an empty licence field does not go into `waves`.

### 6.2 What happens next

- **`POL#22`** has produced Tiers 1–3, with a provenance record for every wave,
  editable sources and technical qualification ([section 7](#7-pol22-production-candidates)).
  The author accepted the complete set on 2026-10-14 with no requested revisions,
  closing this item. The review page includes offline comparisons; these are
  not actual gameplay acceptance.
- **`POL#23`** has migrated the existing bindings, explicit runtime voices,
  bank validation, staging and release packaging to the accepted replacement
  set. The author accepted its hooks and gameplay mix as they stand on
  2026-11-05, closing it ([section 9](#9-runtime-migration-and-remaining-integration)).
- **`ROAD#3`** was to accept the result: gains, mute, focus loss, pause and
  resume, resumed loops, the multiplayer mix, then the audible release and the
  missing-bank fallback, each checked separately. The author waived it on
  2026-11-05; **none of those listening checks was performed**.

### 6.3 Decisions and what is still open

Answered by the author on 2026-10-14:

- **The sound direction in section 5 is accepted**, including the silent picture
  while the person is present.
- **Source waves are committed to this repository.** Every new asset therefore
  needs redistribution rights for its source as well as its use (the
  "Source redistribution" field in 6.1 must be yes). The accepted masters and
  derived bank are committed; a fresh clone has audio. The silent-clone text
  has been replaced in README, NOTICE, CLAUDE.md and AGENTS.md; the optional
  missing-bank fallback remains supported.
- **The fourth commercial track is unknown.** NOTICE keeps "four" without naming
  it; both candidates are retired either way.

- **The Movement Course is silent.** It is the movement test stage, where
  footsteps and landings should be heard alone. Done the same day (trap 7).

Answered by the author on 2026-11-13:

- **Player cues stay centred at their authored pitch (`REV#43`, declined).**
  No per-seat pan and no per-seat pitch offset for player-owned cues, and the
  per-seat `ui.ready` pitch once floated in 4.5 goes with it. The masters are
  mono and mastered against the music, panning does nothing useful in 2P or on
  a soundbar, and nobody would hear the result before it shipped
  ([record](review/2026-11-10-project-review.md#per-seat-pan-and-pitch-for-player-cues-rev43)).
  Reopen if an attended 3P or 4P session finds players cannot tell their own
  sounds apart; that would be a mix defect, which reopens audio under the rule
  in `TODO.md`.
- **Crossfeed's own music shipped in PR #105 (`REV#42`, 2026-12-13), pending
  attended listening.** Crossfeed now plays its dedicated showcase loop
  `music.crossfeed` (`game/content/levels/crossfeed.json`), while its end sting
  still reuses `music.end_sting.close_quarters`
  ([record](review/2026-11-10-project-review.md#crossfeed-shares-the-close-quarters-music-rev42)).
  Attended listening sign-off for `music.crossfeed` (alongside PR #105's new
  `music.hurry_up` and looping `music.results` tracks) remains an author check.

Nothing else is still open here.

The sourced pop, sigh and chair-creak (`STORY#1`, `STORY#2`) were accepted with
the set in section 7 and integrated on 2026-10-15.

## 7. POL#22 production candidates

**2026-10-14: production complete and author accepted; POL#22 closed.**
[Open the listening page](../game/audio/paint_exe/index.html), starting with Tier 1,
then the same scripted scene at one, two and four players. The
[production README](../game/audio/paint_exe/README.md) gives reproduction commands
and the acceptance record. The files are under `game/audio/paint_exe/`, outside
staged content. The table below records that production milestone; the later
live-bank migration is recorded in section 9.

| Deliverable | Retained result |
|---|---|
| Coverage | 103 PCM WAV masters cover all 85 concrete cue groups in §4: 49 Tier 1, 37 Tier 2, 17 Tier 3. Projectile impacts expand to all five tools; world beds cover the three arenas, never the Movement Course. |
| Physical cues | Recorded marker/paper, water/bubbles, brush/spray/mechanisms and room foley. Six step and splash variants; four landing and painted-step variants. The 64 physical cues have reproducible excerpt/layer/filter/gain recipes. |
| Music | Original Codex-authored ukulele/upright-piano/hand-percussion arrangements using recorded CC0 samples. Menu 87.27 s, Close Quarters 76.19 s, Hill 85.71 s, Turbulence 83.48 s; three corresponding ending stings and a results coda. Editable scores and rendered event records are retained. |
| Interface/match | 31 short arrangements of recorded switches, paper, taps, claps and acoustic plucks; no OS sounds. `ui.count_in` deliberately shares the countdown beat. |
| Provenance | 71 unchanged, hashed source recordings; exact creator/source/licence/redistribution fields in [sources.json](../game/audio/paint_exe/sources.json), and [one record per wave](../game/audio/paint_exe/PROVENANCE.md) beside the candidate bank definition. All recorded sources are CC0; original code/arrangements use the repository MIT licence. |
| Review | Individual cue players, automatic loop repeat and fixed-gain 1/2/4-player offline mixes. The timeline keeps picture sound out of the room interval and reactions after the person leaves. The author accepted the set after the review request; no automated browser playback or detailed listening observations are claimed. |
| Bank | An isolated, named XWB with 103 entries, 22,772,676 bytes; no legacy input or timestamp reuse. Output is under `out/audio-production/`, never the live bank. |

The production checks exercised the technical proposals in §5.2: one bank,
44.1 kHz, PCM16 effects and MS-ADPCM stereo music (the 7 looping music tracks
were subsequently split out as Ogg Vorbis streams under `game/content/music/*.ogg`;
see §9). Four music loops meet the
60–120 s target. Every looping master has an authored full-file `smpl` region;
the accepted PCM music masters use 500-frame boundaries. The original encoded
bank used FFmpeg 8.1.2 with **512-byte stereo ADPCM blocks (500 frames)**. Its
missing `smpl` was restored before packing; the bundled tool preserved the
metadata and DirectXTK forwarded the loop bounds.

Those checks did not create an XAudio2 voice. The 2026-10-15 runtime probe
rejected the 500-frame ADPCM format (`0x88960001`). The derived runtime encoding
is corrected to **512 frames per 524-byte stereo block**; the 103 accepted PCM
masters are unchanged. The original snapshots below remain a record of their
technical checks, not evidence that their encoded bank played through XAudio2.

The [retained technical record](../game/audio/paint_exe/technical-checks.json)
checks every source/master hash, all cue groups, peaks below -1 dBFS, format,
onset/tail, loop metadata and XWB entry/sample identity. The ADPCM music is
decoded and checked too. The final build has zero technical listening flags;
The production qualification passed 11 pipeline tests, including a real encode/pack and corrupt-metadata
rejection. All 103 masters reproduce byte for byte. These checks do not establish
musical fit, timbre, pleasant loop joins or four-player intelligibility.

The chair creak's retained source is explicitly a CC0 HQ MP3 preview; its
lossless Freesound original requires login. The source format and exact URL
are recorded. This source choice is included in the accepted set. No
repository-author recording is claimed for the sourced pop, sigh or chair.

**Author acceptance:** in response to the explicit request to name revisions or
accept the complete set for POL#23 integration, with the listening page and
1/2/4-player mixes linked, the author replied **"sounds good"** on 2026-10-14.
All 103 masters from `5c0a286`, covering 85 cue groups including the three story
cues, are accepted; no revisions were requested. The
[acceptance record](../game/audio/paint_exe/acceptance.json) binds this response to
their exact hashes. Regenerated catalogues show acceptance only while those
masters match. Original technical snapshots retain their pre-approval status.

POL#22 is closed. The later runtime migration closes the story integration rows;
POL#23 was closed on 2026-11-05 with the hooks and mix as they stand. Tier 3
remains optional with the existing default-off direction. ROAD#3, the test of
the actual game, mix and release, was waived on 2026-11-05 and not performed;
accepting the assets did not perform those checks.

## 8. Runtime defect follow-up (POL#26)

2026-10-15: countdown voice ownership, pause confirmation returns, the time-up
transition tail and the post-reveal fanfare are repaired. The runtime migration
also replaces the oversized legacy countdown recording with separate
`match.count_beat` and `match.go` cues, closing POL#26. ROAD#3's listening,
multiplayer and hardware acceptance was waived on 2026-11-05 and not performed.

Lifecycle validation before the bank migration: `scripts/run-acceptance.ps1 -Preset x64-debug` and `x64-release`
both passed, including the Debug real-Level opening/reveal/replay checks and
Release developer-tool exclusion. `scripts/check-startup.ps1` passed against
the Debug executable with the local bank, an isolated save and graceful
shutdown (`out/validation/pol26-debug/`). These checks exercise construction,
validation and state flow; they do not listen to or assert the emitted audio.

## 9. Runtime migration and remaining integration

**Status, 2026-11-05.** The author accepted the integrated hooks, authored gains
and gameplay mix as they stand, closing `POL#23`, and waived `ROAD#3`. The
listening passes this section keeps deferring to `ROAD#3` (gains, timing, the
1/2/4-player mix, loops, device loss) were therefore **not performed**: where an
increment below says listening "remains" or calls a gain a "listening
candidate", read it as shipped at that value without a listening pass. Further
hooks are new work, not a remainder of `POL#23`.

**2026-10-15: the existing live audio bindings use the accepted Paint.exe set.**
The runtime definition and tracked derived bank are
`game/content/sounds/paint_exe.json` and `paint_exe.xwb`. The bank contains all
103 accepted masters, encoded as PCM16 effects and MS-ADPCM music, with named
music/weapon/transition voices. Music is reblocked from FFmpeg's output into
512-frame/524-byte stereo blocks for XAudio2; an encoded loop may gain at most
511 frames of tail padding. This changes the derived encoding, not the accepted
PCM masters. The corrected bank was 22,765,884 bytes and grew to 22,918,348 with the
three sub cues of 2026-11-09 (`ROAD#11`). On 2026-11-20 `ROAD#13` added the
umbrella shot, canopy opening, block and break to the end of the bank. Those four
masters await attended listening. Two full builds reproduced the 110-wave
23,007,316-byte bank while preserving every previous wave index, format, loop
and encoded sample payload. PR #105 then added `music.crossfeed`,
`music.hurry_up`, `paint.fill_burst`, `player.step_enemy` and
`sub.grenade.burst` and wired `player.hit_confirm` (initially yielding a
115-wave, 31,876,876-byte combined bank). The 7 looping music tracks
(`music.close_quarters`, `music.crossfeed`, `music.hurry_up`,
`music.king_of_the_hill`, `music.menu`, `music.results`, `music.turbulence`)
have since moved out of `paint_exe.xwb` into Ogg Vorbis streams under
`game/content/music/*.ogg` declared in `game/content/manifest.json`
(`"kind": "music"`). The tracked `paint_exe.xwb` now holds **108 waves**
(indices 0–107, **7,966,140 bytes**): `player.hit_confirm` is index **90**,
`umbrella.*` are **101–104**, and `paint.fill_burst`, `player.step_enemy` and
`sub.grenade.burst` are **105–107**. Its SHA-256,
music-stream hashes, padding and decoded measurements are retained in
[runtime-bank.json](../scripts/audio/runtime-bank.json). The build validates it before staging it; the
normal Release ZIP includes this bank, provenance and CC0 terms. The bank can
be omitted for the existing optional silent fallback, which is checked
separately. Private legacy waves and banks cannot supply either path.

Development staging and Release now share
[`runtime_assets.cmake`](../cmake/runtime_assets.cmake). The guarded
[`stage_runtime_assets.cmake`](../cmake/stage_runtime_assets.cmake) replaces the
historical bank-only stager named in §3, validating the bank before copying and
removing its stale staged copy when the optional source bank is absent.

The old generated `out/review-2026-09-26-data/` fixtures remain inactive archival
output. They are outside the explicit bank inputs, staging and release list;
the accepted artifact receipt excludes them from runtime publication. Their
legacy names do not make them migration inputs.

| Binding | Integrated replacement |
|---|---|
| Menu and arena music | `music.menu`, `music.close_quarters`, `music.king_of_the_hill`, `music.turbulence`, `music.crossfeed`, `music.hurry_up`; Movement Course has no music |
| Player | `player.jump`, `player.hurt`, `player.hit_confirm`, `player.pop` through the existing `death` slot, and `player.respawn` |
| Movement (2026-10-15) | Four impact-scaled landing variants, six distance-driven footstep variants, `player.step_enemy`, and a latched high-speed reversal skid, all from completed contacts |
| Redraw and painted support (2026-10-15) | Four independent redraw voices follow the visible pen phase; four wet variants replace dry steps/landings on exposed painted top tiles |
| Weapons and paint | Sprayer, roller and mister start cues play once per held-fire edge, with independent per-player loop voices; `sniper.shot`, `bucket.throw`, `umbrella.shot`, `umbrella.open`, `umbrella.block`, `umbrella.break`, `sub.grenade.burst`, and the first `paint.splash` variant |
| Weapon feedback (2026-10-15) | Sprayer/roller/mister stop edges; all six tools' empty/recovered cues; sniper cooldown-ready cue; roller lift/settle on completed ground contacts |
| Low paint (2026-10-27) | All six tools play `tool.drip` once as a paid shot crosses the low line (`POL#38`); accepted 2026-11-05 without a listening pass, about 9 dB RMS under the other weapon cues |
| Paint feedback (2026-10-15) | Six rotating splashes, `paint.fill_burst`, the five earlier tools' impacts (`paint.impact.*`), neutral/enemy capture and retiring bare-geometry duds, bounded per paint owner across all surfaces |
| Menus and results | Direction, confirm, cancel, error, ready, pause-open, results fill, winner and distinct draw use their replacement cues |
| Menu feedback (2026-10-15) | Distinct unready, pending SFX-volume preview, participating-pad lost/back and completed-series cues |
| Match start/end | Repeated `match.count_beat` edges and one `match.go`; separate time-up and glass-out voices replace the whistle |
| Closing clock and room (2026-10-15) | One `match.last_ten` per displayed positive second at ten or below; a quiet `room.tone` loop before the push and throughout the reveal |
| Opening and reveal | Reveal hover/click use the replacement cues; the accepted sigh/chair cues have tuning slots and pause-aware phase-edge playback |
| Opening/reveal detail (2026-10-15) | Opening swatch hovers, undo, colour-in, skip and glass-in; distinct draw-close and one winning/losing reaction per participating team after the person leaves |

The pop's data swap closes STORY#1. The sigh/chair bank entries, tuning slots
and play calls close STORY#2. The per-beat countdown/GO replaces the 5.375-second
recording that used to overlap active play, closing POL#26. All three closures
describe integration; their audible balance and timing still need ROAD#3.

The weapon-feedback increment preserves shot costs, cadence and regeneration.
A fatal hit now suppresses firing in the interval before the next update marks
the player dead, so that interval cannot emit new weapon feedback. An empty
trigger hold plays `weapon.empty`, then at most one reminder per authored
`empty_repeat_delay` (0.65 seconds). Regaining a full shot's cost plays
`weapon.recovered` once. `sniper.ready` follows a paid shot's cooldown when
paint is available, independently of whether fire is held; it is quiet at
spawn. Recovery uses firing's full-shot affordability test; readiness also
observes its strict cooldown boundary, including when infinite-ammo testing
silently refills the tank. Loop stop cues mark ordinary release or exhaustion;
pause, death, time-up and teardown stop voices without inventing a release.
Roller ground cues use completed contacts, including buffered takeoffs, and suppress the
first settling contact after spawn or respawn. Ground seams stay quiet.
New feedback edges and their timers do not advance on zero-delta updates.

`weapons.<tool>.feedback_sounds` owns cue names, gains and the repeat delay;
each wave resolves at construction and startup validation checks the authored
names. Gains use the current SFX preference. These are integration candidates;
their gains and the combined multiplayer mix still need listening acceptance.

The movement increment uses `player.movement_sounds` for cue choices, gains,
stride distance, minimum step interval, landing impact scale and skid limits.
`MovementAudio`, owned by each player, observes completed contacts and never
changes movement or consumes the gameplay RNG. Initial spawn/respawn settling
and terrain seams stay quiet. Landing strength scales with resolved impact
speed, clamped between the authored minimum gain and full strength. A buffered
landing-and-jump can play its landing without inventing a footstep.

Footsteps require consecutive supported ticks and actual horizontal travel,
clipped to the requested displacement so collision separation cannot count as
walking. Each player emits at most one step per update and one per authored
minimum interval; idle, airborne, wall pressure and placement discard partial
strides. Skids require a fresh opposing-input edge above the speed threshold,
resolved grounded travel and an elapsed repeat delay. Each player's variants
rotate independently, with a different initial offset for each seat. No new
movement cue or audio timer advances on a nonpositive update. All gains use
the current SFX preference, including mute; pause freezes the simulation and
creates no catch-up cues. These quiet initial gains remain listening candidates.

The opening/reveal increment follows timeline edges, including both preview
hovers when a long update crosses them. Undo follows the previews, colour-in
starts the countdown, and glass-in starts during its authored final `push`
span. A skip stops the bypassed room, undo, colour-in and glass-in voices,
plays its own cue once and continues the split-screen countdown. A draw shows
no swatch previews, so its reveal plays neither hover nor winner-click: it
uses the distinct close cue and has no celebration or slump. A winning reveal
plays each participating team's reaction once after the person has left,
independently of how many figures or panes it has.

New choices and gains live under `match.sounds`; startup validation checks all
names and volumes. The longer cues use explicit effect voices owned by the
level: pause suspends them, resume plays them on at the current SFX volume
without replaying them, and teardown stops them. Solo and intro-off matches have none of these
story cues. Nonpositive updates refresh views without advancing the match or
emitting new cues. The quiet authored gains remain listening candidates.

The paint increment collects each projectile's result across both collision
callbacks before requesting sound. A contact that reaches a paint tile plays
the tool's impact and one splash variant. A tile changing from neutral or enemy
paint also requests capture feedback; friendly repaint keeps the original
player's scoring credit and emits no capture. Rollers aggregate all surfaces
in their contact batch without losing their multi-contact painting or damage.
A flying projectile retired on flat geometry without touching an exposed paint
tile requests a dud. Enemy-player hits, lifetime/out-of-bounds retirement and
rollers resting on bare geometry do not invent duds. Launch obstructions are
flushed before the player's existing discarded-shot cleanup.

`paint.splash_sounds`, `impact_sounds`, `capture_sound` and `dud_sound` own all
choices and gains. Startup validation checks every entry. Level owns the
limiter, which advances once before simulation contacts even if a shot's owner
has died. Each paint owner shares one `min_impact_interval` (0.10 seconds) across
all tools, splashes and duds on every surface, plus an independent
`min_capture_interval` (0.25 seconds). Suppressed contacts are discarded; long
updates create no sound backlog. Splash variants rotate independently, starting
at a different offset per owner, without consuming the gameplay RNG. Pause and
nonpositive updates create no cues or cooldown progress. All requests use the
current SFX gain, including mute; the short waves have the same fire-and-forget
lifecycle as movement cues. The quiet gains are listening candidates, not a
qualified multiplayer mix.

The redraw/painted-support increment uses four explicit `player.redraw_sounds`
effect instances, selected by roster/view index rather than pad slot. Sparse
pads, keyboard/mouse and device-less debug seats therefore retain independent
voices. The pen loops only between the redraw presentation's `draw_from` and
`fill_at` boundaries; whole-figure reveal poses stay
quiet. Fill, respawn, time-up and teardown stop the voice. Pause/resume preserves
its position and resumes at the current SFX volume, including mute. A long tick
that passes the whole drawing interval creates no catch-up loop.

Painted footsteps and landings select `player.movement_sounds.step_painted`
instead of layering over the dry cue. Either team's paint qualifies; paint
ownership and scoring are read without changing them. At the contact phase's
end the player reads `Scene::contacts()` as well as the dispatched top-support
callbacks, then samples the midpoint of its final foot overlap on each
still-supporting surface. Adjacent floors remain candidates even when separation
against one made the other's callback redundant; paint on either supporting
overlap selects wet feedback independently of scene insertion order. This sees
same-tick painting regardless of callback order and rejects a support moved away
from by later separation. Only exposed top tiles qualify: painted walls,
undersides, clipped intervals, plain ramps and jump-through platforms stay dry.
Tile intervals are half open, giving tile seams a consistent owner. Wet variants
rotate per player without gameplay RNG; they share the existing stride and step
interval budget, and wet landings retain impact-scaled strength. Spawn settling,
wall pressure, airborne travel, fatal contacts and nonpositive ticks retain their
existing suppression. Authored gains remain listening candidates.

The clock and room audio increment uses `match.sounds.last_ten` and `room_tone`
for effect names and gains. Each current displayed positive second at ten or
below sounds once, including the first active tick of a short match. A long
update sounds only its current second; one that reaches time-up emits no late
clock cue. Time-up stops the clock voice before its own cue. Neither cue
depends on coverage or reveals the score.

The room loop starts on the first positive full/quick opening update, survives
the monitor countdown and stops when the glass push starts. Skipping stops it
without starting an unheard loop. The pull back into the monitor starts it
again, and finishing the winning or drawn reveal stops it. Intro-off and solo
practice have no room loop. Both voices belong to Level: pause preserves their
positions, resume continues at the current SFX volume without replay, and teardown
stops them. Nonpositive updates emit nothing. The quiet room gain and clock
gain remain listening candidates; accepted masters and bank bytes are unchanged.

The menu-feedback increment uses distinct `ui.unready` on explicit seat release
and team/tool/arena unconfirmation; leaving a page still uses cancel. The SFX
volume row auditions `ui.volume_preview` only when its pending value changes,
at that pending gain exactly once. It can audition an increase from applied
mute; selecting zero is silent and adjusting a clamped endpoint emits nothing.
Apply and discard retain their existing save behaviour.

`ConnectionAudio` belongs to the match's shared menu context, which survives
pause, confirmation and controls pages. It samples current presence of claimed,
human-driven pad slots on active positive updates, including a pad already
missing when the match starts. One `ui.pad_lost` or `ui.pad_back` sounds per
kind per sample; partial returns remain audible while other pads are missing.
Unclaimed devices, keyboard/mouse and bot/replay seats stay quiet. Page changes
cannot repeat a warning, and a return never resumes play automatically. A new
round resets the connection history. `end.series` sounds once when a completed
best-of series reaches the end menu; single matches, drawn/ongoing series rounds
and subsequent menu updates stay quiet. New choices and gains live in
`presentation.json`, with startup name/range checks and current SFX gain/mute.

The shared pause/reconnect and focus-return count-in (`POL#18`, 2026-10-15)
now owns an effect instance for the accepted `ui.count_in`. It sounds once per
displayed positive second with current SFX gain/mute, without missed-beat
catch-up or an added GO cue. Re-pause, focus loss, completion, rebuild and
teardown cancel its voice. Player voices remain paused until live play returns;
the later arena-mix increment retains quiet music. Old fire loops are stopped
before resumption because held fire requires release. The source wave and
accepted bank bytes are unchanged.
Recording-backend checks cover beats, interruptions, gain edits/mute,
destruction and the silent-bank fallback. Listening remains `ROAD#3`.

The ending-music increment (2026-10-15) adds each arena's accepted
`music.end_sting.<stage>` on entry to glass-out, once per match. The stage's
optional `sound.end_sting_name` and `end_sting_volume` come as a pair and are
validated at startup and by the editor; absent fields select no sting. New editor
stages pair the default Close Quarters track with its sting. The Movement Course
retains neither arena music nor a sting. These voices use music gain/mute,
suspend/resume without restarting, and stop before the returning person's
overview, even when the glass-out duration is shortened. Level teardown cancels
them too. Time-up and glass cues remain separately routed through SFX gain.

`results_menu.music` selects the accepted `music.results` coda and its gain.
GameLevel starts one owned, nonlooping voice when results opens after the reveal
(or at the ordinary score page for solo/intro-off play). It preserves the natural
tail across the rematch menu, pauses on focus loss even while a page covers the
match, and resumes at current music gain without replay. A finished coda stays
finished. Rematch, setup/main-menu exit and destruction stop the old voice;
reset happens before content reload can replace its bank. Winner/draw and
completed-series SFX retain their independent cues. The four new effect instances
refer to already accepted bank waves; masters, production inventory and XWB bytes
are unchanged. The later screen-music increment adds entry/exit fades; listening
balance remains unqualified. *(PR #105 later changed `ResultsAudio` from a
nonlooping coda to a looping victory groove with `loop = true` that recovers on
outside stops; see `scripts/acceptance/story_audio/music_recovery_checks.h`.)*

The arena-mix increment (2026-10-15) reads fade-in/out durations, pause gain,
duck time and restore time from `presentation.json`'s `music_mix`. The arena
loop starts at zero and fades in during countdown. Time-up leaves it playing
while it fades to zero under the accepted ending sting. The overview boundary
forces both voices off, including when glass-out is shorter than the fade.
The picture stays silent while the person returns. Masters and bank bytes are
unchanged; these authored gains and timings remain listening candidates.

Normal pause/reconnect menus, their Controls and Pad sticks children, and the
shared resume count-in retain the arena loop at the quieter pause gain. The
return to live play restores its level smoothly. Gameplay, weapon, redraw and
match-effect voices remain paused until the existing resume gate completes.
Focus loss and developer suspension still pause voices immediately, preserving
their positions and current ramp values. Focus return under a pause page resumes
just the quiet music; a finished voice stays stopped. Applied music gain/mute
multiplies the current ramp on the next active update.

GameLevel and its top covering MenuPage drive the same borrowed music clock
once per positive, active application update through MenuContext. Level's
simulation steps and drawing do not advance it, so developer stepping and
timescale do not multiply the ramp. Nonpositive/nonfinite updates and hard-paused
voices leave it unchanged. Repeated duck targets keep their progress; interrupted
ramps retarget continuously. Restart, quit, reload and destruction still cancel
owned voices before the next opening. The Movement Course has no arena loop.

The screen-music increment (2026-10-15) gives GameMenu one `ScreenMusic`
owner for its entire setup session, including title, selection, credits and
nested settings. Page construction no longer replays the shared music instance.
The owner starts at zero and uses the same authored `music_mix.fade_in` and
`fade_out` as the arena. Leaving stage selection or choosing application Exit
latches one action, holds the outgoing page and ignores further navigation
until the voice is silent. Its handles are released before match construction
and pending content reload. Returning from a match creates a fresh owner from
the current presentation.

ResultsAudio uses the same ramp while retaining its nonlooping coda and shared
ownership across Results and End. *(PR #105 later changed it to a looping
victory groove with `loop = true` that recovers on outside stops; see
`scripts/acceptance/story_audio/music_recovery_checks.h`.)* Results-to-End navigation preserves its
position; only Rematch, setup or main-menu exit starts its fade out. A natural
ending, muted music or missing bank completes the handoff immediately. Neither
focus return nor repeated exit input restarts a finished voice. Focus loss and
blocking developer covers pause playback and ramp progress; the next ordinary
page update restores the menu voice. Applied volume multiplies the current ramp
without resetting it. Developer navigation can cancel a pending handoff and
leave immediately, retaining existing script/reload behaviour. Results created
under a paused developer clock start suspended; ordinary End choices can leave
that silent coda immediately, including after a replay holds its final frame.
Native window close and teardown stop the owned voice immediately. These are audio transitions;
visual screen cuts remain `GAP#5.1` (the level build was
[measured](records/polish-plan-record.md#level-build-pause-measured-2026-10-17) too short to need a loading card).

**POL#23 decided 2026-11-05: the mix and the current cue set stand.** The
required cue migration is implemented, and the author accepted it with its
authored gains as the gameplay mix, without the in-game listening pass. No
optional Tier 3 cue was added; putting another accepted wave into the bank does
not establish a need for its gameplay trigger. The choices the pass was to make
are kept below for any later audio work, which would assess Tier 3 detail
individually during listening and keep it off or nearly off by default:

- Movement: optional bonk/drop/hit-confirm details.
- Paint/tool detail: optional blocked/slosh/drip cues.
- Room: optional footsteps/breath/waver/cheat.
- World: optional ambience/detail, after the reference arena establishes a need.
- Mix: useful action cues above weapon voices, movement, music and decorative
  detail; limits on repeating impacts/steps; actual one-, two- and four-player
  audition with music/SFX gains, mute, focus, suspension and resumed loops.

ROAD#3 was then to qualify listening from the extracted Release ZIP and the
missing-bank fallback separately; the author waived it on 2026-11-05 and it was
**not performed**. Offline listening-page acceptance and automated construction
checks do not establish the in-game mix, physical-pad behaviour or an audible
release check, so none of those is established.

Migration validation: full Debug and Release consumer acceptance pass, including
the focused `story_audio` null-recorder check for cue edges, zero-delta updates,
countdown/time-up once on a short match, gain changes, skip/quick-rematch/solo
and weapon held starts/pause/release/death. All 18 audio tests pass (12 pipeline,
six runtime/publication). The 51-file Release ZIP was inspected: the corrected
bank, provenance and CC0 terms are included; source waves/previews, private
banks, tools and debug symbols are excluded. Extracted Release startup with the
real XAudio2 bank and its separately omitted-bank fallback both pass with a
system-only PATH, isolated save and graceful close. Isolated Debug missing-bank
and real-bank startup also pass. Evidence is under `out/validation/audio-migration/`,
including `release/package-inspection.json`. These checks establish API
requests, asset integrity and startup, not listening or multiplayer mix quality.

Weapon-feedback validation (2026-10-15): Debug and Release builds and all 13
consumer acceptance cases pass. The expanded `story_audio` recorder checks all
five real factory weapons, paid volleys, bounded held warnings across brief
affordability recoveries, recovery edges, the strict sniper cooldown boundary,
four independent loop voices, ordinary versus lifecycle stops, roller ground
contacts, current gains/mute, infinite-ammo readiness and the fatal-health
guard. Content variants reject missing cue names, invalid volumes and
nonpositive repeat delays. The six audio publication checks pass. Isolated
Debug and Release startup pass with the real bank and, separately, without it;
each closes gracefully. Consumer logs are under `out/acceptance/`; startup
evidence is under `out/validation/weapon-audio/`. These checks establish cue
requests and lifecycle behaviour; ROAD#3 retains listening and multiplayer mix.

Movement-audio validation (2026-10-15): Debug and Release builds and all 13
consumer acceptance cases pass. The expanded `story_audio` recorder checks
variant cycling, short/long-fall gains, strides and repetition limits, four
independent players, mute, spawn/respawn settling, seams, walls, airborne motion,
buffered landing-and-takeoff, drop-through platforms, both ramp directions,
fatal contact ordering and nonpositive updates. Content variants reject empty
arrays, every missing variant, invalid gains and nonpositive limits. Isolated
Debug and Release startup pass with the real bank and, separately, without it;
each closes gracefully. Evidence is under `out/validation/movement-audio/`
and `out/acceptance/`. These checks establish cue requests and preserved gameplay;
listening intensity and the multiplayer mix remain ROAD#3.

Opening/reveal-audio validation (2026-10-15): Debug and Release builds and all
13 consumer acceptance cases pass. The expanded `story_audio` recorder checks
the new cue names and volume ranges, swatch/undo/colour/glass/skip edges,
positive versus nonpositive updates, full/quick/skipped/off/solo matches,
real painted A/B wins versus draws, four-player team reaction counts and
chronological cue order across long reveal updates. It also checks current
gains/mute, skip cancellation, pause/resume without replay and teardown.
The six audio publication checks pass. Isolated Debug and Release startup pass
with the real bank and, separately, without it; each closes gracefully.
Evidence is under `out/validation/opening-audio/`, the adjacent build/acceptance
logs and `out/acceptance/`. These checks establish cue requests and lifecycle
behaviour; ROAD#3 retains listening and multiplayer mix acceptance.

Paint-audio validation (2026-10-15): Debug and Release builds and all 13
consumer acceptance cases pass. The expanded `story_audio` recorder checks
every cue and authored gain/limit, all five factory projectile kinds, both
callback orders, neutral/enemy capture versus friendly credit, roller
aggregation, swept/launch duds and quiet lifetime retirement. It checks six
variant rotation, four paint-owner budgets, device-less/fallback owners,
current gains/mute, independent capture limits, long and nonpositive updates,
the real Player's discarded launch shot and a Level hit after its owner dies.
Isolated Debug and Release startup pass with the real bank and, separately,
without it, each with a system-only PATH and graceful close. Evidence is under
`out/validation/paint-audio/` and `out/acceptance/`. These checks establish cue
requests and preserved gameplay; ROAD#3 retains listening and multiplayer mix.

Redraw/painted-support validation (2026-10-15): Debug and Release builds and
all 13 consumer acceptance cases pass. The expanded `story_audio` recorder
checks redraw content rejection, independent one-/two-/four-player roster
voices (including device-less seats), live pen boundaries and gains, mute,
pause/resume, fill, natural/forced respawn, hidden poses/workshop art, time-up,
teardown and nonpositive countdown stability. Painted-support checks cover
neutral/friendly/enemy ownership, exposed versus disabled/clipped/non-top
faces, tile boundaries, same-tick callback order, final-footprint separation,
reversed dry/wet floor insertion order and fractional floor heights. Wet cues
retain impact strength, buffered-jump/fatal-contact suppression, shared dry/wet
stride and repetition limits, and independent variant cycling. The six audio
publication checks pass; the accepted bank and masters are unchanged. Isolated
Debug and Release startup pass with the real bank and, separately, without it,
each with a system-only PATH and graceful close. Evidence is under
`out/validation/redraw-painted-audio/` and `out/acceptance/`. These checks
establish cue requests and lifecycle behaviour; listening and multiplayer mix
remain in POL#23 and ROAD#3.

Clock and room audio validation (2026-10-15): Debug and Release builds and all
13 consumer acceptance cases pass. The expanded `story_audio` recorder checks
displayed seconds ten through one, short one-/two-/four-player matches,
same-second suppression, long ticks without backlogs, time-up cancellation,
current gains/mute, pause/resume and teardown. Room checks cover full/quick
openings at two and four players, construction and nonpositive updates,
countdown/push boundaries, immediate/in-progress skips, reveal completion,
intro-off/solo, loop flags and lifecycle. Coarse clock-only ticks reset player
placement so unrelated accumulated falls do not obscure their audio assertions.
The six audio publication checks pass. Isolated Debug and Release startup pass
with the real bank and, separately, without it, each with a system-only PATH
and graceful close. Evidence is under `out/validation/match-room-audio/`, the
adjacent build/acceptance logs and `out/acceptance/`. These checks establish cue
requests and lifecycle behaviour; listening and multiplayer mix remain in
POL#23 and ROAD#3.

Menu-feedback validation (2026-10-15): Debug and Release builds and all 11
consumer acceptance cases pass. The `story_audio` recorder covers sparse
participating pads, simultaneous loss/return, partial reconnects, repeated
samples, newly eligible and debug-driven seats, an initially absent pad,
current gain/mute and a silent bank. Content variants check all five new cue
names and volume boundaries. The six audio publication checks pass. Isolated
Debug and Release startup pass with the real bank and, separately, without it,
using a system-only PATH and graceful close. Logs are under `out/acceptance/`
and `out/validation/menu-audio/`; the final workshop-retirement build is checked
under `out/validation/workshop-retirement/`. The accepted bank and masters are unchanged.
These checks establish construction, content and connection cue requests;
physical-pad menu sessions and listening/multiplayer mix remain ROAD#2,
POL#23 and ROAD#3.

Ending-music validation (2026-10-15): Debug and Release build under `/W4 /WX`
and pass all 23 consumer cases. The expanded `story_audio` recorder checks
results cue content, music gain/mute, focus without replay, completed-state
guards and teardown, plus every arena's sting at one/two/four players,
optional-field rejection, overview cancellation and Movement Course silence.
Both editor suites pass document validation, unchanged source round trips,
gain boundaries and hidden-window launch/close. The six bank-publication
checks pass; no accepted master or bank bytes changed.

The hidden D3D11/XAudio2 GameLevel flow passes in both builds on the RTX 5080
with one/two/four seats: results-to-End preserves the same paused voice,
covered focus resumes it, rematch cancels it and creates a fresh next-round
coda, and setup/main-menu exits stop it. The real coda drains naturally and
stays stopped after focus return. The 53-file Release ZIP contains the exact
revised presentation, stages and sound definition, the accepted bank and
provenance, and no development audio. Isolated Debug and extracted Release
startup pass with the real bank and separately without it, using a system-only
PATH and graceful close. Evidence is under `out/validation/results-music/`
and `out/acceptance/`; the successful flow run IDs are
`flow-debug/x64-debug/0d609441a7f4461d88738d3f081a08b4` and
`flow-release/x64-release/d6896daa9c7d4d8fa15e608e9bec6201`.
These establish runtime ownership and requests, not listening/mix acceptance.
The arena and screen-music increments below add fades/ducking; listening remains ROAD#3.

Arena-mix validation (2026-10-15): Debug and Release build under `/W4 /WX`
and pass all 23 consumer cases. Focused console/audio cases pass again after
the developer-overlay fixes. The recorder checks exact fade and duck endpoints,
continuous interrupted ramps, repeated targets, current gain/mute, long and
nonpositive/nonfinite ticks, hard suspension, independent simulation/raw clocks,
time-up overlap, stopped-voice guards and forced silence at a shortened overview
boundary. Movement Course and the silent-bank substitute emit no music calls.
All five new presentation values are read and range-checked at startup.

The actual D3D11/XAudio2 GameLevel matrix passes in both builds on the RTX 5080
at one/two/four seats, including Pause, Controls and Pad sticks, focus return,
count-in freeze, held-fire suppression, restart and quit. Debug also covers
single-step and 4x simulation, the live console remaining live, and the F10 menu
or blocking console above an existing pause/settings page. Developer covers
hard-pause music immediately; focus cannot revive it underneath them. Closing
restores the underlying quiet music on its next positive update. An unrelated
cover over a count-in stays silent, and the results coda recovers correctly
after an F10 cover without restarting. The natural coda-finish check still passes.

The six bank-publication checks pass. The final 53-file Release ZIP contains
the exact revised mix data and unchanged accepted bank, with the existing
provenance and development-file exclusions. Isolated Debug and extracted
Release startup pass with the real bank and separately without it, using a
system-only PATH and graceful close. Evidence is under
`out/validation/arena-music-mix/` and `out/acceptance/`; successful hardware runs
are `flow-debug/x64-debug/ca87923bb8894ae59606a749fa05efda` and
`flow-release/x64-release/e203bc0df948488f91aec618c6a8b9d7`.
These checks establish gain requests and lifecycle, not listening quality.
The screen-music increment below completes menu/results ownership and fades;
screen cuts/loading remain GAP#5.1, and listening/multiplayer mix acceptance
remains ROAD#3.

Screen-music validation (2026-10-15): Debug and Release build under `/W4 /WX`
and pass all 23 consumer cases. Focused console/audio cases pass again after
the paused-clock exit fix. The recorder checks exact entry/exit gains, entry
interruption, repeated targets, current volume/mute, invalid-time rejection,
zero-time volume refresh, suspended ramps, no stopped-voice resurrection,
silent-bank exits and one-shot callback/cancellation behaviour.

Both actual D3D11/XAudio2 flow matrices pass on the RTX 5080: GameMenu owns
one looping voice through setup, credits and nested settings; no page replay
occurs on zero-time navigation. Focus and blocking developer covers preserve
its position. Final stage selection holds its visible page and ignores repeated
input until the fade ends before match construction; Quit returns to fresh
menu music. Results-to-End retains one coda, with finite-gain Rematch/setup
fades, focus-frozen pending actions, immediate muted exits and natural completion
without replay. Debug also covers Results opening under a paused clock and
ordinary End exits while it stays paused. Extra seats are idle/bot fixtures,
not physical-pad acceptance.

The six bank-publication checks pass. The final 53-file Release ZIP retains
the accepted bank byte for byte, provenance and existing development exclusions.
Isolated Debug and extracted Release startup pass with the real bank and
separately without it, using a system-only PATH and graceful close. Evidence
is under `out/validation/menu-music-flow/` and `out/acceptance/`; final hardware
runs are `final-debug/x64-debug/9005e062a2a14253b062c97cada46919` and
`final-release/x64-release/5232a20aff7244ac853e8c0cb87472c5`. These checks
establish requests, ownership and flow; the mix was accepted as it stands
(POL#23, 2026-11-05), listening (ROAD#3) was waived the same day and not
performed, and visual transitions/loading remain GAP#5.1.

### Looping music after device recovery (`ROAD#36`)

**Done 2026-10-29, ahead of the pin.** The client handling and its recorder
case landed while the pin is still `v0.2.0`; see the result at the end of this
section. The record below is the scope as written.

**Live since 2026-11-03.** The pin is now `v0.3.0`, which carries `2b3b97b`, so
the handling below is what a lost output reaches in play. Still not covered,
and left as found: the opening's room tone (`set_room_tone` ignores a repeated
state, so it stays silent for the rest of the opening), the weapon loop and
`Player::RedrawVoice` (silent until their next trigger), and the short-lived
results fill loop. Whether they should replay too was a listening call for
`ROAD#3`, which was waived on 2026-11-05 and not performed; they stay as found.

Labrador `2b3b97b` (on engine
`master`, not in the pinned `v0.2.0`) retries a lost XAudio2 output, and its
contract (`engine/audio/audio_device.h:147-151` there) says recovery "stops
persistent voices; their handles remain valid, and the game may play them
again". It sends no event. The pinned header (`audio_device.h:146-150`) still
leaves a lost device unhandled, so this changes nothing until the pin passes
that commit.

After that bump, both music owners treat an outside stop as a finished voice.
`ScreenMusic::update` returns unless the effect is playing
(`game/states/screen_music.cpp:27`), `resume` revives only a paused one
(42-45), and `finished` counts any stopped voice as done (57). `Level::update_music`
and `Level::resume_music` have the same playing/paused guards
(`game/objects/level/level_audio.cpp:112-123`, 133-139, now `MatchAudio`'s in
`game/objects/level/match_audio.cpp`); the arena loop is started
only once, at the countdown (`game/objects/level/level.cpp:263`). A recovered device
would leave menu or arena music silent for the rest of that screen or match.

Scope: the two looping music owners only. When the effect is stopped while
looping, not leaving and not ending, the owner plays it again from zero gain
and fades in with `music_mix.fade_in`. A finished one-shot, the results coda,
a completed exit, a muted or missing bank, and suspension stay as they are; the
screen-music "no stopped-voice resurrection" guarantee keeps holding for those.
Room tone, redraw, weapon and results-fill loops can be stopped the same way
and are not covered here.

First step: a `story_audio` recorder case that stops each music effect directly
through its sound bank (standing in for recovery) on the menu, in the countdown,
in live play and under a pause page, then advances one positive update.

Acceptance: that case shows one fresh looping play per outside stop and none
for a leaving `ScreenMusic`, an ending arena loop, the Movement Course or the
silent bank; existing screen-music and arena-mix checks still pass in Debug
and Release. No device, speaker or gamepad is needed.

Not decided here: whether the restart should resume position instead of
starting over (the engine contract gives none), and how it sounds, which was
`ROAD#3`'s to judge; that check was waived on 2026-11-05 and not performed.

Result (2026-10-29). Nothing in the handling depends on the engine revision:
it reacts to a stopped voice, whoever stopped it. It is therefore in place
before the pin passes `2b3b97b`. On `v0.2.0` nothing outside the owners stops
these voices, so nothing changes in play until that bump.

- `ScreenMusic` remembers whether it loops. On a positive update, a looping
  voice that is stopped, not leaving and on an audible bank is played again at
  zero gain, and a fresh envelope fades it in over `music_mix.fade_in`
  (`restart_lost_loop`, `game/states/screen_music.cpp`). `resume` still revives
  only a paused voice, and `finished` is unchanged. The results coda
  (`loop` false), an exit (`leaving_`) and a silent bank keep their stopped voice.
  *(PR #105 later changed `ResultsAudio` to `loop = true`, so outside stops now
  restart it; see `scripts/acceptance/story_audio/music_recovery_checks.h`.)*
- `Level::update_music` does the same for the arena loop (it forwards to
  `MatchAudio::restart_lost_music`, `game/objects/level/match_audio.cpp`), but only
  after the countdown has started it,
  before `music_ending_` and on an audible bank. The duck envelope keeps its own
  target, so a loop stopped under a pause page comes back ducked. Time up, the
  overview cut and teardown still own their stops. A Movement Course has no
  resolved effect.
- Suspension is unchanged: the owners still get no update while inactive, and a
  voice stopped while paused comes back on the first positive tick after focus
  returns, not on `resume`. "Muted" in the scope is read as the immediate muted
  exit, which is leaving. A staying loop at zero music gain is replayed too, so
  that unmuting is heard.

`story_audio` gains `scripts/acceptance/story_audio/music_recovery_checks.h`.
It stops each effect through its own `SoundBank::stop_effect`, which stands in
for recovery, and checks five things. Main-menu music is replayed once, from
silence, then fades to the midpoint. Zero time and `resume` do not replay it.
Menu music stopped while suspended comes back on the next positive tick only.
The arena loop comes back in the countdown, in live play and under a ducked
pause page, then restores after `resume`. No replay happens for a leaving menu
loop, the one-shot results coda, an ending arena loop, the Movement Course, or
silent menu and arena banks. *(PR #105 later changed `ResultsAudio` to loop and
recover on outside stops.)* One existing `music_mix_checks.h` assertion
expected an outside-stopped arena loop to stay stopped. It now checks only that
`resume_music` leaves it stopped. A negative build that disabled the arena
restart failed the case at the countdown assertion. Debug and Release build
under `/W4 /WX`; the Debug `story_audio` case and the full Release acceptance
suite (75 cases) pass.

Not done: room tone, redraw, weapon and results-fill loops (outside this scope)
and resume-position. Hearing a real device loss and recovery (`ROAD#3`) was
waived by the author on 2026-11-05 and not performed.

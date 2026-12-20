# Feature roadmap closed records

Historical increments 1–5, couch-session gap reviews and closed delivery notes split from [feature-roadmap.md](../feature-roadmap.md) (`REV#18`).

## First increment: explicit joining and reconnect pause

Implemented:

- Player count leads to Join Players. The selecting device claims P1; other
  devices explicitly claim remaining seats. P1 confirms the completed roster.
- A device cannot claim two players, and joining stops at the selected count
  (at most four). Leaving frees a seat without renumbering other players.
- Setup and gameplay show player number and device. Gameplay identity has a
  dark backing to stay readable over the level art.
- A participating controller disconnect pauses the simulation and match audio.
  The pause menu names missing players and disables Resume and Restart until
  all return. Reconnection requires an explicit resume; spare devices cannot
  take over a player. If all participants disconnect, any available device can
  navigate Quit and its confirmation.

Identity is bound to an XInput slot for the match: paint, scores, the seat's
jump binding, stick profile and rumble preference are keyed on it. A controller
that comes back in a different slot reclaims its player (`ROAD#4`, 2026-10-27):
while the pause waits, Start on a pad that no seat reads hands it the first
missing seat in roster order, and the seat reads that pad from then on, through
restarts, until the match is left. XInput cannot tell a returning controller
from a spare one, so the press is the claim; the prompt bar says "Reconnect,
then Start". The HUD and the missing list name the pad the seat now uses, and
the seat's "back" cue plays. Setup never moves a seat. A pad back in its own
slot needs no press, as before. The rule and its edge cases are checked by
`menu_navigation` (`check_seat_reclaim`); unplugging a real pad into another
slot is part of `ROAD#2` (waived 2026-11-05, not performed).

The [shared resume count-in](../polish-plan.md#make-couch-play-comfortable-between-actions-and-rounds)
(`POL#18`, 2026-10-15) now holds the whole live match for two seconds after
explicit Resume or focus return. Returning a pad still leaves the menu open.
Movement/aim carry through; held fire/drop-through and stale jump/pause edges
are rearmed through release. Physical-controller comfort was `ROAD#2`'s,
waived 2026-11-05 and not performed.

Validation: both normal Debug and Release builds; a temporary native roster
probe for duplicate claims, capacity, stable seats, reset and labels; and a
temporary build using scripted gamepad states at the existing reader seam for
join/leave, reserved disconnected seats, two- and four-player setup, HUD identity,
disconnect pause, explicit resume and the all-disconnected quit path. The
engine pin and engine source are unchanged. Physical controller unplug/replug
and audible suspension still need a hardware check.

## Second increment: palette accessibility

Implemented:

- Options > Team palette offers Random (the default), blue/orange, pink/green
  and blue/yellow, with the A/B assignment written beside each fixed pair.
  Apply saves the choice; leaving without Apply discards changes.
- Fixed palettes apply to new matches and restarts. Older saves and unknown
  or malformed palette fields fall back to Random, preserving valid display
  settings. Random draws from the authored `team_palette.pairs` list.
- Each gameplay HUD spells out Team A or Team B below the player/device label,
  using the existing white text and dark backing. Results retain their A/B
  markers and labelled percentages, including the one-team practice result.

Validation: normal Debug and Release builds; a temporary native probe using
the real game objects, fonts, assets and D3D11 renderer for option navigation,
wrapping, Apply/discard, save round-trips and palette fallback; a separate
process restoring the saved choice; and all three fixed palettes across all
four layouts with both team assignments. The probe checks HUD/menu bounds,
player/result colours, solo result visibility and the rematch route, and
captures gameplay, options and results for visual inspection. The engine pin
and source are unchanged.

### Team palette content (GAP#2.2, 2026-10-15)

`presentation.json` now owns `team_palette`: a `colours` array of named colours
(`name`, `colour`, using the existing named/hex colour reader) and a `pairs`
array (`key`, `label`, `team_a`, `team_b`). Each team field references a named
colour. The shipped five colours, three pairs and A/B assignments are unchanged.
Match building, fixed weapon previews and Options labels read the same block.
The default `TeamColour` value is neutral grey; match builders supply the
selected authored pair explicitly.

The fixed-preference enum and its three save keys remain stable. Every file must
include those keys once; changing array order does not change saved selections.
Extra keyed pairs join Random through a content edit, without a rebuild. Making
one of those extra pairs a fixed Options choice still requires adding its enum
and save-key mapping. The random roll uses the array length, and since `REV#14`
redraws when it lands on a pair whose `in_random` is false
([`ROAD#8`](#more-team-palette-pairs-road8)). A random weapon
preview stays neutral and consumes no draw.

Startup rejects duplicate colour names or pair keys, empty identifiers/labels,
unknown colour references, malformed colours, missing fixed preferences and a
pair keyed `random`, with file/field context. The `team_palette` consumer case
checks the original values, edits and reordered fixed preferences, expansion to
a fourth random pair, and invalid-content guards.

Validation: Debug and Release consumer acceptance suites and isolated Debug
startup passed. These are data/construction checks; no new visual or colour
accessibility qualification is claimed.

## Third increment: release package

The author selected docs and packaging first for release preparation on
2026-11-11. [Preparing a release](../releasing.md) owns the current scope, the clean
candidate procedure and the author calls still open before publication.

Implemented:

- The Release `package` target produces `ColourWars-<version>-windows-x64.zip` with an
  explicit runtime asset list checked against the manifest. It includes the
  required DirectXTK, XAudio2Redist and release MSVC DLLs, plus licence notices.
  Since `FTR#6` (2026-11-10), the archive opens directly on the executable and
  `HOW-TO-PLAY.txt`; there is no extra enclosing folder or developer README.
  The version is the root `project(VERSION)`, and release notes are player instructions.
- Packages exclude source art, source audio, tools, saves and private legacy
  audio. Since the 2026-10-15 runtime migration they include the validated,
  distributable replacement bank. The optional-bank silent fallback remains
  supported. Debug packaging is rejected.
- The title screen shows the game revision and build configuration.
  `build-info.txt` records full game/engine revisions and backends. Metadata
  refreshes on each build, including local-change markers.
- The executable carries a VERSIONINFO resource stamped from the root
  `project(VERSION)`, the number CPack also uses; `check-startup.ps1` fails an
  executable that is not stamped with it. A pull request's full CI run keeps the
  inspected, started Release ZIP as the `ColourWars-windows-x64` run artifact for
  14 days. CI's `publish` job turns a matching `v*` tag into a GitHub Release.

Original package validation: Debug and Release builds; ZIP extraction into a temporary directory
outside the checkout; all 16 packaged assets matched against their sources; no
wave bank, source audio, content tools or debug symbols; launch with an isolated
save and a minimal system-only PATH; and inspection confirming the process loads
DirectXTK, XAudio2Redist and MSVC DLLs from the extracted package. The title-screen
identifier was visually checked. CI now builds and inspects the Release ZIP and
uses it for the existing startup smoke check. The separate deployment check on
a clean Windows machine (`ROAD#1`) was waived by the author on 2026-11-05 and
was not performed. The engine pin and source are unchanged.
The original validation predates replacement audio; current migration checks
are recorded in [audio inventory §9](../audio-inventory.md#9-runtime-migration-and-remaining-integration).

### Windows Sandbox run of the Release ZIP (`ROAD#37`)

**Done 2026-10-30; rerun 2026-11-12 (`REL#2`).** A Windows Sandbox run proves that the ZIP loads and runs
on a clean OS. It does not prove that the game runs on a player's PC or GPU.
The clean-PC run of `ROAD#1` was waived by the author on 2026-11-05 and was not
performed, so that remains unproven; no CI job runs a sandbox.

**Labrador's run, recorded here.** Labrador's `PI-14` (master
`docs/product/BACKLOG.md:294`, at `b96bad6`) records a 2026-10-28 Windows
Sandbox run of this repository's CI Release ZIP (ColourWars `26a249d`, engine
`1e60fb2` = v0.2.0). The sandbox was Windows 11 Enterprise 10.0.26100, with no
Visual C++ runtime in System32 and no Visual Studio. The engine's
`tools/consumer_check/sandbox.py` set it up, and a script drove the run. The
sandbox's GPU was the host's RTX 5080 behind a paravirtual driver (guest driver
10.0.26100.1150, host driver 32.0.16.1692), so the game drew instead of
refusing. Synthetic key presses reached a keyboard-seat match and its pause
menu. Closing the window exited with code 0. The limits Labrador states
(`BACKLOG.md:2102`): a sandbox proves the loader and runtime requirements on a
clean OS, not a target GPU, and Release has no WARP fallback. Not checked: a
match on a physical pad, the Radeon iGPU (Labrador `SM-01`) and a
non-paravirtual GPU.

**The driver.** `scripts/sandbox-release.ps1 [-Zip <zip>] [-VGpu
Default|Enable|Disable] [-Run | -HostTrial]` uses
`out/build/x64-release/packages/ColourWars-<version>-windows-x64.zip` unless `-Zip` names
another. It writes a run folder under `out/validation/sandbox/` containing:

- `package/`: the ZIP and its extraction, mapped into the sandbox read-only.
- `results/`: holds a copy of `scripts/sandbox/logon.ps1` and is mapped
  writable.
- `clean-machine.wsb`: networking is off, and the sandbox runs the logon script
  at logon.
- `host.json`: the host's ZIP SHA-256 and, after a run, the verdict.

The logon script is self-contained and runs under Windows PowerShell 5.1. It
starts `ColourWars.exe` with `LOCALAPPDATA` set to the results folder, waits
for `ColourWarsWindowClass`, and captures the sandbox screen to `screen.png`.
It then closes the game with `WM_CLOSE`, as `check-startup.ps1` does, and
shuts the sandbox down. Before shutdown it writes `receipt.json`, which
records:

- the ZIP's SHA-256, hashed inside the sandbox;
- `build-info.txt`;
- the exit code;
- the game's stderr, stdout and `last-error.log`;
- the Windows caption, edition and build;
- whether `vcruntime140.dll`, `vcruntime140_1.dll` and `msvcp140.dll` are in
  System32;
- the display adapters.

The Release build has no `--smoke-test` (Labrador's script runs one), so the
logon script checks for the window, the save and a clean exit.

`-Run` starts `WindowsSandbox.exe` and waits for the receipt. It then checks
that the receipt's hash equals the host's and closes the leftover client
window. `-HostTrial` runs the same logon script on the host. It skips the
screenshot, because a host screenshot would capture the user's other windows,
and it skips the shutdown.

`scripts/check-sandbox-release.ps1` checks the generator without starting a
sandbox, using a synthetic ZIP. It checks:

- the `.wsb` XML: its elements, read-only and writable mappings, networking and
  logon command;
- XML escaping and relative paths;
- the copied ZIP and its extraction;
- that the logon script parses;
- refusals of bad input.

With `-Zip` the checker also runs a host trial of a real ZIP. The game cannot
open content through paths of 260 characters or more, so `-HostTrial` refuses
a deep `-OutputDirectory`.

**This machine's runs (MattPC, 2026-10-30).** All runs used a local Release ZIP
built from `74df941` (engine `1e60fb2`, SHA-256
`0C55115F...8555B9083`).

- **`-Run`:** the receipt's hash matched the host's. The guest was Windows 11
  Enterprise 24H2 26100.9711, with none of the three runtime DLLs in System32.
  Its adapters were an "NVIDIA GeForce RTX 5080" on the Microsoft paravirtual
  driver 10.0.26100.1150, plus the Remote Display Adapter. The title screen
  drew, showing "Build 74df941891da / Release". The save was created, stderr was
  empty, and `WM_CLOSE` exited with code 0.
- **`-Run -VGpu Disable`:** the same result. The paravirtual adapter was still
  present, so the missing-adapter refusal that Labrador describes did not
  happen. The receipt's `refused-no-hardware-adapter` path remains unexercised.
- **`-HostTrial`:** passed under both Windows PowerShell 5.1 and pwsh 7.6.9.

The first `-Run` produced no receipt. Windows PowerShell 5.1 leaves
`PSScriptRoot` empty in parameter defaults, so the script failed before
writing anything. The fix sets the default in the script body, and the host
trial now leaves `-Results` at that default as the sandbox does.

These runs did not include a match, any input, audio or a physical pad. They
also did not cover a target or non-paravirtual GPU.

**The `REL#2` run (MattPC, 2026-11-12).** `-Run` on the `REL#1` candidate ZIP
(ColourWars `ccfe9b7`, engine `e7fc50e`, `v0.3.0` plus nine commits, SHA-256
`B53BCC12...D453EFD99407E180B90E0426CD5E3`) passed. The receipt's hash matched
the host's. The guest was Windows 11 Enterprise 24H2 26100.9974, with none of
the three runtime DLLs in System32. Its adapters were the RTX 5080 on the
paravirtual driver 10.0.26100.1150, plus the Remote Display Adapter. The title
screen drew with "v0.1.0 / Build ccfe9b7ee877 / Release", the save was created,
stderr and `last-error.log` were empty, and `WM_CLOSE` exited 0. This is the
run Labrador's `PI-14` waited for at `v0.3.0`. It had the same limits as the
earlier runs: no match, input, audio, physical pad or target GPU.

## Fourth increment: pause controls/settings

Implemented:

- Options and Pause open the same Controls / audio page, with a persistent
  controller and keyboard/mouse reference. Returning preserves the parent
  page, including pending display/palette selections, and never resumes a match.
- **Pad sticks** opens separate movement and radial aim deadzones for Pad 1-4,
  with a live raw-input/response preview. The profiles follow XInput slots,
  independently of player/view numbers. Old saves inherit authored movement
  and their former global sensitivity (70%, 60%, 50%, 35%, 20%) until edited.
  Mouse cursor aim and fixed roller aim keep their existing behavior.
- Separate music and SFX volume scale the authored mix from 0-100%, including
  menu clicks, results, paint, player and weapon sounds. Apply affects menu
  music immediately. Quiet arena music under pause picks it up on the next
  active update; hard-paused voices pick it up before resuming. Subsequent
  sounds use the new gain when played.
- Apply saves the shared preferences; the Pad sticks child applies its profiles
  separately without losing pending parent changes. Back discards unapplied
  changes. Older or malformed fields fall back independently. A live match reads
  the saved preferences, and new matches and restarts use them too. Settings
  retain pause-menu input ownership and the disconnected-player fallback.

Validation: normal Debug and Release builds and a Release startup with an
isolated save; a temporary native probe using real game objects, assets and
D3D11 rendering, with the engine's existing null audio backend for recorded
volume assertions. Checked Apply/discard, parent-page preservation, limits,
old/malformed saves, separate-process restoration, live stick input, music/SFX
gains, all five weapons, and pause/settings/resume/restart with 1-4 players.
Scripted menu input checked ownership, participant/spare fallback and reconnect
guards. Captured the shared page in all four layouts and checked widget bounds
and screenshots. Physical controller feel and audible balance still need a
hardware check. The engine pin and source are unchanged.

## Fifth increment: sessions and paint contribution

Implemented:

- Mode Select's Match length row chooses Default or 1, 2, 4, 6 or 8 minutes
  with Left/Right (confirm also cycles). Default follows `match.duration`;
  the other choices come from `match.duration_choices` in `tuning.json`.
  This is the active paint clock only: opening, countdown and reveal keep
  their own timings. The choice survives setup navigation, restarts, rematches
  and every round of a series, for solo practice as well as multiplayer.
  Debug recordings retain the exact override (replay format 2); recordings
  from older builds remain unsupported. This closes gap-audit 1.4's remaining
  duration work on 2026-10-15. Debug and Release consumer acceptance passed;
  the Debug real-Level check runs a 1.25-second override through countdown
  and into the reveal, and the replay codec preserves a fractional override
  exactly. Debug startup passed with an isolated save and graceful shutdown.
  A physical-controller menu session was part of ROAD#2 (waived 2026-11-05, not performed).
- Mode Select offers Single Match, Best of 3 and Best of 5. A series needs
  2-4 players and ends when Team A or B reaches two or three wins. Single Match
  keeps the one-player practice path and the existing team scoring.
- Results show the round, cumulative A/B wins, the target and the series winner.
  Draws award no win; Replay Draw starts another round with the same score.
  Draws can extend a series beyond three or five rounds.
- Next Round keeps the roster, teams, weapons and stage, with fresh paint and
  timers. Pause > Restart replays only the current round and keeps earlier wins.
  Team/weapon/stage changes return after the series ends. Play Series Again
  resets the score; quitting discards the session. Sessions are not saved.
- Every result lists each player's device, team and surface still held as a
  percentage of the arena's total paintable area. Capturing a neutral or enemy
  tile assigns its full area to the projectile's owner; enemy repaint transfers
  that credit, and friendly repaint retains the previous owner's credit.
  Repeated hits never accumulate extra area. Respawns and reconnects retain
  ownership through the match's fixed device slots. Device-less debug players
  instead keep separate ownership by view, including in the results and paint overlay.
- Contribution uses the same tiles and areas as team scoring. Individual
  percentages use the whole arena, including unpainted surface; the competitive
  team bars still show each team's share of painted surface. Displayed values
  are truncated to one decimal place, so their sum may differ slightly.

Validation: normal Debug and Release builds; a temporary native probe using
real game objects, assets and D3D11 rendering with scripted controller states.
Checked both series lengths, draws, duplicate result delivery, both winners,
neutral/friendly/enemy paint and recapture, all five projectile kinds, sparse
controller slots and keyboard ownership, mode selection, and 1-4 player result
layouts. Exercised next round, pause/restart, disconnect/resume, clinch, rematch
and quit. Checked visible text bounds/overlap and inspected rendered results
and end menus. A normal Release startup used an isolated save. Physical
multiplayer play still needs a hardware check. The engine pin and source are
unchanged.

## Review follow-up: ammunition, coverage and release checks

Implemented after the 2026-10-08 review:

- Each shot requires its full authored ammunition cost, with a small tolerance
  for floating-point rounding. Holding fire while empty waits for sufficient
  regeneration; the last paid shot still gets its sound and visual feedback.
- Level construction clips paintable faces against adjacent solid rectangles.
  Buried surface contributes neither tiles nor scoring area, while partial
  exposed edges remain paintable. Ramps retain their deliberate paint pass-through.
- Display/palette Apply validates the whole selection and saves once. Both
  settings screens distinguish saved preferences from changes active only for
  the current run when writing fails; the old saved file remains intact.
- Native consumer acceptance cases are retained under `scripts/acceptance/` and
  run in both CI presets through `scripts/run-acceptance.ps1`. The standalone
  startup script checks isolated saves, the actual game window, diagnostics and
  graceful shutdown. Application errors fail CI; Release's exact missing-GPU
  diagnostic is the only permitted infrastructure skip.

Validation: Debug and Release configure/build and all retained acceptance cases
passed under `/W4 /WX`. The rebuilt Release ZIP passed content/DLL inspection
and startup with a system-only PATH, unrelated working directory and isolated
save; Debug startup also passed. Both closed gracefully. Malformed content,
crashes and misleading adapter-error messages were rejected by the startup
script; its exact-adapter skip was checked separately. The engine is unchanged.

The acceptance work below needed hardware. The author waived all of it on
2026-11-05 and **none of it was performed**: the clean-machine run (item 1,
`ROAD#1`) and the physical-pad sessions (items 2-6, `ROAD#2`) are closed as
waived, untested, not passed. The list stays as the record of what a
hardware session would check:

1. Run the extracted Release ZIP on a clean Windows 10/11 x64 machine.
2. Play two- and four-player sessions across the three arenas and five weapons,
   checking ammo exhaustion/recovery, paint coverage, readable HUDs and controls.
   In a match that mixes the mouse seat with pads, note whether pad seats
   consistently lose fights to it (story B8 and `ROAD#24`'s trigger in
   [design-process.md](../design-process.md#open-points-for-the-author)).
3. Exercise joining, disconnect/reconnect during setup and play, pause/settings,
   focus changes, fullscreen/resize, series draws, rematches and return to menu.
4. Complete the [replacement-audio acceptance](../polish-plan.md#5-replace-the-entire-audio-set)
   as that work lands: new music and effects, music/SFX gains, muting, suspension,
   resumed weapon loops and the multiplayer mix. Also unplug headphones and
   switch the default output mid-match. The pinned engine does not recover a
   lost device ([ledger](engine-reports-closed.md#what-is-deliberately-not-here)),
   so record what is heard. The ZIP now includes the
   replacement bank; qualify actual playback from the extracted release and the
   missing-bank silent fallback separately.
5. Relaunch and confirm saved settings; record device models, which device the
   host played on (persona P1's hypothesis), display layout,
   build revision and observed failures before choosing the next feature increment.
6. Leave a pad-only series running past the configured display-idle timer and
   observe display behaviour, then normal idle behaviour after leaving the match.
   Observe screen-saver and user-requested Sleep behaviour separately; `ROAD#6`
   changes neither policy. Bring one non-XInput pad (DualSense, DualShock or
   Switch Pro) without Steam Input, so the [XInput-only limit](#input-devices-and-seats)
   is observed rather than assumed.

## Couch-session gaps (2026-10-24 review)

A 2026-10-24 review checked the current code against the frozen gap audit and
found its first-class list almost entirely implemented. What follows is what it
found untracked that belongs to this roadmap. Spawn protection went to
[`POL#17`](../arenas/crossfeed.md), the unborrowed Splatoon mechanics to
[`POL#30`](../polish-plan.md#decide-which-splatoon-mechanics-to-borrow-pol30), and
audio-device loss to the [ledger](engine-reports-closed.md#what-is-deliberately-not-here).

### Display sleep during a match (`ROAD#6`)

**Implemented (2026-10-24).** Each `GameLevel` owns one `DisplayAwake`
for its match/series lifetime. Construction attempts
`ES_CONTINUOUS | ES_DISPLAY_REQUIRED` once; destruction sends
`ES_CONTINUOUS` only after successful acquisition. Acquisition failure is
nonfatal with no retry; clearing is one nonthrowing best-effort attempt.
Pause, focus, restart and round transitions retain the same owner rather than
refreshing the request per frame. Pause/settings/results overlays retain it
until the `GameLevel` exits.

This is a display-idle request only: no `ES_SYSTEM_REQUIRED`,
`ES_AWAYMODE_REQUIRED` or screen-saver policy changes, and no override of
user-requested Sleep or lid/power-button settings. The
[client adapter](../../game/display_awake.cpp) is the exhibit for the
[parked shell-ownership ask](engine-reports-closed.md#what-is-deliberately-not-here).

Validation: Debug/Release configure, game/editor builds and engine include
checks passed, as did the focused `display_awake`, `debug_console` and
`story_audio` CPU cases in both presets. The injected CPU helper checks
ownership/failure paths and synthetic containing-owner unwind; it proves no
actual `GameLevel` constructor/init failure. Native recording passed nine
lifecycle cases per preset, covering eight actual `GameLevel` constructions,
five inits and one restart. Its fifteen events are recorded boolean intent,
not observed Win32 flags or OS state; the probe makes zero real display
requests. Scripted failed clearing proves an attempt and nonthrowing teardown,
not a successful physical OS clear.

From an x64 VS Developer shell, run `scripts/run-acceptance.ps1 -Preset x64-debug`
(the suite includes the CPU case), and `scripts/check-display-awake.ps1 -Preset x64-debug`
for the isolated lifecycle probe; repeat with `x64-release`. Qualified
build/CPU/native receipts are under
`out/validation/todo-loop-20261024/road6-prep/`. Physical pad-only display-timer
and separate screen-saver observations were item 6 above in `ROAD#2`, waived
on 2026-11-05 and not performed.
The existing `0bd8f45` Release ZIP predates ROAD6; no replacement package was
produced for this increment.

### Per-seat accessibility toggles (`ROAD#7`)

**Implemented 2026-10-27; accepted 2026-11-05.** The look on 1-4P panes with
pads was waived by the author on 2026-11-05 and was not performed.
View shake, the aim marker and Reduce effects were single `PlaySettings` fields
that applied to every pane, so on a shared screen a motion-sensitive player
could not opt out alone. Each pad slot now has its own **Off / Shared / On**
override for all three, following the stick-profile and rumble pattern.

- **Shared** is the default and follows the Options switch, so an older save
  behaves exactly as before. The Pad sticks page shows it as `Shared (On)` or
  `Shared (Off)` so the effective value is never hidden.
- **Reduce effects is both.** The Options switch still governs everything on
  the shared screen: menus, the intro, the countdown, the reveal and world
  effects every pane draws (muzzle flash, figure motion, drips, structures). A
  pad's override governs only what that pad's player sees: its own view shake,
  its pane's HUD pulses, and the badge emphasis in its pane, including bot
  badges drawn there. A pad's Reduce effects still suppresses its own shake
  while keeping its separate View shake choice.
- The keyboard seat, bots and unknown slots always follow the shared switches.
- Edited on the Pad sticks page (rows 4-6, after Rumble), committed by its
  Apply for the edited slots only; the Controls page's Apply keeps them. Saved
  as `pad_comfort`: four `{"view_shake", "aim_marker", "reduce_effects"}`
  records holding `"off"`, `"shared"` or `"on"`, each field recovering to
  Shared independently.

CPU acceptance: `settings` (resolution, slot isolation, recovery, canonical
writing), `view_shake` (per-slot shake, Shared fallback, keyboard/bot),
`aim_marker` (sparse-slot panes) and `player_identity` (own versus other
viewer's badge emphasis). The painter fixtures cover the longer page.

### Toggle fire (`REV#31`)

**Implemented 2026-11-12; not played.** Shoot was hold-only on every device. The
2026-11-10 project review
([REV#31](../review/2026-11-10-project-review.md#input-accommodations-beyond-rebinding-rev31))
found hold-to-toggle the one input accommodation with a clear case, so each pad
now has a **Toggle fire** row: Off (the default) holds to fire as before; On,
a Shoot press starts firing and the next press stops it, with nothing held.

- **Per pad, Off/On.** It rides in the `ROAD#7` record (`SeatComfort`) and so
  takes its save, profile carry, edited-slot Apply and worn-profile write-through
  for free, but it has no Shared value. The Shared pattern needs an Options
  switch to follow, and Controls / audio has no free row (eleven rows end
  above its status line). The keyboard seat therefore holds to fire.
- **Page.** Pad sticks row 7, after Reduce effects; Apply and Back move to
  rows 8 and 9 (`settings_rows::sticks_toggle_fire`, `sticks_apply`,
  `sticks_back`). Copy is `menu_text.items.toggle_fire` with the shared On/Off
  values, and startup validation fits the label and both values.
- **The latch** lives in `PlayerInput`, so recorded rounds and replays carry
  the resolved Shoot and need no format change. Every chosen Shoot control,
  alternates included, flips it on its press edge; a repeated read of one frame
  does not flip it twice. It stops, and needs a fresh press to start again, when
  the pad disconnects (a trigger held across the reconnect does not start it),
  when the option turns off, and when `GameLevel` stops reading pads: a new
  round, Pause, Results and focus loss (`PlayerInput::release_toggles`, the
  last from `GameLevel::on_deactivated`). A Shoot press during the resume
  count-in is dropped like a Sub press, so the first press after the count
  starts firing. Bots
  and the Sub are unchanged.
- **Save.** Version 10 adds `"toggle_fire"` (a boolean) to each `pad_comfort`
  entry and each `profiles` entry; absent or malformed reads as false, so older
  saves play as before.

CPU acceptance: `toggle_fire` drives the real `PlayerInput` with scripted pad
snapshots (latch, hold default, alternate control, repeated reads,
`release_toggles`, disconnect and held reconnect, Off mid-latch, the keyboard
seat); `settings` checks the save field's canonical writing and per-field
recovery; `player_profiles` the profile carry, worn overlay and recovery;
`menu_text` the copy. The painter's `-ControlsMenuOnly`, `-RumbleOnly`,
`-PercentageTextOnly`, `-StickReadoutsOnly`, `-MenuLabelsOnly`,
`-SettingsMenuOnly`, `-PausedOptionsOnly`, `-ResumeOnly`, `-PracticeReplayOnly`
and `-KeyboardJumpOnly` leaves pass with the longer page on this machine
(2026-11-12). How it feels on a pad has not been tried. Stick swap, d-pad
movement and follow-movement aim stay unscoped beside `ROAD#24` and `GAP#4.2`.

### More team palette pairs (`ROAD#8`)

**Done 2026-10-27; the author accepted the three new pairs after seeing them.** Six pairs
ship. The three new ones are fixed Options choices (an enum entry and save key
each) as well as members of the Random draw, so each one widens the
colour-vision route around the roll:

| key | Team A | Team B | worst pair difference | nearest surrounding |
|---|---|---|---|---|
| `purple_gold` | purple `7B1FA2` | gold `FFC20A` | 43.6 (tritan) | 18.9 |
| `red_azure` | red `E0201B` | azure `1E90FF` | 50.9 (normal) | 18.5 |
| `magenta_forest` | magenta `FF00FF` | forest `269900` | 55.6 (deutan) | 23.2 |

**The bar.** The `team_palette` case simulates protan, deutan and tritan vision
with the Machado, Oliveira and Fernandes (2009) full-severity matrices in
linear sRGB and measures CIEDE2000. A pair passes when its two teams stay at
least 40 apart under normal and all three simulations, and each team colour
stays at least 15 from every surface colour the levels author (read from
`game/content/levels/`) and from the HUD health bar. Every shipped pair must
pass except the two legacy pairs, which are kept as they shipped and listed by
name: `pink_green` (27.3 under deutan, and its green is 5.9 from the health bar
under tritan) and `blue_yellow` (yellow is 10.3 from white). The exemption
list fails if either one starts passing, so a recolour has to take it off.
`blue_orange` passes (58.1, 22.9).

A content-only extra pair still joins Random without a rebuild unless it says
`in_random: false`, and now has to pass the same bar. [The preview sheet](../images/road8/team-pairs-colour-vision.png)
shows every pair on a Gainsboro surface under each simulation. Nothing here
qualifies the colours on screen: the opt-in visual cases that capture palettes
(`paint_fx_visual`, `painter_visual`, the console's opening art check) still
name the original three.

**Random skips the two legacy pairs (`REV#14`, taken and built 2026-11-13).**
Each pair in `team_palette` takes an optional `in_random`, true by default.
`pink_green` and `blue_yellow` say false, so they stay fixed Options choices and
Random never lands on them. The roll redraws from the same palette stream until
it lands on a pair in Random, rather than taking the draw modulo the filtered
count: both are uniform over the four passing pairs, but the redraw moves only
a seed whose first draw was exempt. Of the pinned seeds, 0 moved from
`blue_yellow` to `purple_gold`, and 211 and 4242 from `pink_green` to
`blue_orange`; seeds 1-8, and so seed 7 that the review scripts use, kept their
pairs (filter-then-modulo would also have moved 3, 5, 6 and 7). No Debug tape
is tracked; a local one still replays bit for bit, because the match fingerprint
hashes team indices rather than colours and the palette stream feeds nothing
else, though `play` warns that `presentation.json` differs and a tape whose
seed first drew an exempt pair shows the new pair. Startup refuses a file with
no pair in Random, and a pair out of Random that is not a fixed Options choice
(it would be unreachable). `team_palette` ties `in_random` to the exemption
list, checks that 1,000 seeds never draw an exempt pair and reach every other,
and pins the [`+seed` table](../debug-console.md#seed-record-and-play); `locales`
checks that a locale cannot set the flag. This revisits the author's earlier
answer here and to gap audit 2.1, fixed choices plus three new passing pairs
rather than a roll filter, while keeping the random-pair model.

### Controller rumble (`ROAD#9`)

**Local implementation qualified, 2026-10-26; accepted 2026-11-05 without a
physical-feel check.** The author waived the pad session on 2026-11-05; rumble
has not been felt on a real pad, and the pulse values ship as they stand. In a four-pad couch game rumble is the only private
per-player channel: the screen and speakers are shared
([gap audit F6](../review/gap-audit.md)). The engine's `GamepadReader` exposed no
vibration when this was built, so it began as a client feature and the exhibit
for report 25, which the engine answered with `Gamepads::vibrate` (`cadc962`,
`v0.3.0`).

1. **Client slice.** Short, distinct pulses for being hit, being eliminated,
   a hard landing and a dry trigger, read from `tuning.json`. A per-seat On/Off
   beside the stick settings, saved with them, default On. Bots, replays and the
   keyboard seat never rumble. Pause, focus loss and the end of a match stop
   every motor. The call was a direct `XInputSetState` on the seat's slot,
   isolated in one file because it bypassed the engine's reader; since
   `ENG#25` it is the engine's `Gamepads::vibrate`.
2. **Report.** That file was the exhibit for `GAP#F6`'s ask,
   [report 25](engine-reports-closed.md#25-no-public-controller-vibration-output--accepted-narrowed-cadc962);
   it was answered unfiled in `cadc962` and spent 2026-11-05.

Acceptance is a CPU case over a fake vibration sink: which events pulse which
seat, the per-seat setting and every stop condition. Feeling it needs pads
(`ROAD#2`), which was waived on 2026-11-05 and not performed.

The local work has bounded stopping points; each leaves a reviewable increment.

**Pulse policy implemented, 2026-10-26.** `Rumble` borrows a nonthrowing sink
and accepts caller-supplied profiles with normalized motor amplitudes and
durations from zero to one second. Each event has its own timer; overlaps take
the maximum per motor, and a repeated event refreshes only its own timer.
Physical-slot and session gates cancel pulses instead of suspending them, so
reconnect, re-enable and resume cannot revive old feedback. Explicit stop and
destruction request zero for all four physical pads.

The `rumble` fake-sink case passed in Debug and Release, covering all four
events, overlap/expiry/repetition, sparse slots, keyboard/bot/replay/disabled
and disconnected suppression, every stop condition and invalid-input atomicity.
Receipts are under `out/validation/overnight-20261026/` (`runtime` and `release`).
The policy test values are not authored cue tuning or a physical-feel result.

**Data and event intents implemented, 2026-10-26.** `PlaySettings.pad_rumble`
holds four default-On slot flags; the save writes `pad_rumble` as four
`{"enabled": bool}` records, recovering missing/malformed entries independently.
Four named pulse records now live in `tuning.json` with contextual finite/range
validation. The author accepted their values on 2026-11-05 without the
physical-pad review, which was waived and not performed.

Actual nonfatal damage, the once-only elimination transition, the existing hard
landing decision and the rate-limited empty-trigger warning emit coalescing
feedback flags. Player merges its weapon's flags; Level drains them with each
player's physical input slot. Placement/respawn and explicit discard clear them.
There is no hardware call in those gameplay objects; GameLevel output follows below.

Debug/Release `rumble`, `settings` and `gameplay_tuning` pass, including actual
callers, sparse slots, frozen/spawn/cooldown/immune controls, save recovery and
failure, and exact gameplay/RNG/Debug-fingerprint invariance while draining.
`combat_feedback`, `weapon_feedback` and `movement_contact` also pass in both
presets. Phase-2 receipts are under `out/validation/overnight-20261026/phase2/`.

| slice | deliverable and acceptance |
|---|---|
| Report filing | [Report 25](engine-reports-closed.md#25-no-public-controller-vibration-output--accepted-narrowed-cadc962) was answered unfiled (`cadc962`, released in `v0.3.0`) and spent 2026-11-05 (`ENG#25`). |

**Owner, settings page and native adapter qualified.**
Pad sticks now has a per-slot Rumble row, with pending/Apply/Back semantics.
It merges only explicitly edited rumble slots; the suspended Controls parent
preserves the child's committed rumble flags alongside its stick settings.
Authored help/status and row/font/bounds validation include that setting.

GameLevel owns the sink and policy, ages pulses once per outer update and
consumes every completed simulation step's events by physical input slot.
Focus, coverage, pause/count-in, Debug pause/overlay, automation through
`drives_slot`, connection and active-match state gate output. Stops discard
pending events; rebuild stops the old policy before Level teardown and adopts
the current authored profile. Time-up stops at the transition out of active
play, before the later Results page. Sink lifetime covers policy destruction
and initialization/rebuild unwind.

`game/input/rumble_gamepads.cpp` (`colourwars_rumble_gamepads`) sends through the
engine's `Gamepads::vibrate` and `stop_vibration` (`ENG#25`, 2026-11-05; it was
`rumble_xinput.cpp` over `XInputSetState` before). It checks what the engine
would refuse first: invalid amplitudes or deadlines stop the slot, deadlines
past `max_vibration_seconds` are clamped, and nothing the engine throws leaves
the sink. Each nonzero request carries the time until the output falls to zero,
and `Rumble` renews it at every audible trigger and whenever that time grows,
because the engine ends a request on wall time while the policy's timers run on
game time.
The `rumble_adapter` case drives it through a real `Gamepads` over a fake
`GamepadReader`. Failures are nonfatal, without retries or log spam.

Every painter mode, the separate display-awake lifecycle harness and the
frame-pacing harness omit that native object and supply the recording default
factory, including indirect GameMenu-to-GameLevel construction. `RumbleOnly`
adds actual owner lifecycle/automation checks and a settings-page witness with
isolated saves. The replay gate witness deliberately injects a damage event
and stops before its next checkpoint; it establishes output suppression, not
new replay determinism.

Both game builds, `rumble_adapter`, `rumble`, `settings`, `stick_settings`,
`menu_presentation`, `gameplay_tuning` and isolated system-path startup pass in
Debug and Release. Release `menu_text` passes. Both-preset `RumbleOnly` runs
passed: Debug records 15 owner cases and Release 11, with two sinks constructed
and destroyed in each. Each also passes eight actual settings-page cases,
including sparse owner isolation, pending/Apply/Back, save failure/retry and
parent/edited-slot merges. Their fake factories record zero native motor calls.
The separate display-awake lifecycle probe also passes both presets with the
native rumble object omitted. The retained settings images were visually
inspected. Phase-5 receipts are under `out/validation/overnight-20261026/phase5/`.
The affected Debug Controls/Sticks/percentage matrices pass with six Sticks
rows and the corresponding 144-update percentage budget. A stale child-Apply
navigation fixture was corrected without changing production focus behavior.
The frame-pacing harness compiles with its fake factory; no performance capture
was run. The metadata audit narrows RumbleOnly to its actual three-player sparse
roster and default Random palette selection, with no palette comparison.

The physical feel review was not closed with fake-sink results: the author
waived it on 2026-11-05 and it was not performed. The native hook does not
require a pad to build, and nothing here claims that the four pulses feel
distinct or comfortable.

### Input devices and seats

Known limits, recorded so a later gap list does not file them again. The first
now has a row.

- **XInput only.** DualShock, DualSense and Switch Pro pads work only through
  Steam Input or a wrapper. The engine's reader seam
  (`engine/input/gamepad_reader.h`) is a concrete class chosen at build time:
  `sample`, `read`, `suspend`, `resume`, `vibrate` and `stop_vibration`, with
  XInput and browser backends at the pin (`v0.3.0` plus the vsync merge
  `e7fc50e`; vibration from `cadc962`). A GameInput backend is still Labrador
  work and would need an exhibit before it is a report. `ROAD#2` would have
  observed the limit (item 6 above); that session was waived on 2026-11-05
  and not performed, so the limit is still assumed rather than observed. The author asked for it to be tracked on 2026-10-27
  (`ROAD#23`, [comparable-game gaps](../feature-roadmap.md#comparable-game-gaps-2026-10-27)).
- **One keyboard seat.** That seat aims with the mouse, so a second keyboard
  player needs a keyboard-only aim model. That is a design question, not a
  missing binding. It gets a row only if the author asks for two players on one
  keyboard.

## Menu navigation follow-up (GAP#4.4)

2026-10-15: pad sticks, d-pads, arrow keys and WASD now move on engagement and
repeat while held. `menu_style.navigation` in `presentation.json` sets the
first delay (0.4 s) and later interval (0.1 s); both must be finite and positive.
The game consumes Labrador's `DirectionRepeat`, with at most one move per update
and no catch-up burst after a hitch. Stick engagement is 0.8 and release is 0.6,
independent of gameplay deadzones. Conflicting directions require neutral before
navigation resumes; aliases for the same keyboard direction count as one.

Each device has its own repeat and neutral gate. Opening or returning to a page,
resetting input ownership, reconnecting a pad or regaining keyboard focus clears
navigation ownership. A control held across that boundary must return to neutral
before moving the new page. Navigation advances once in `MenuPage::update`;
repeated reads, including roster-order reads, return the same direction.
Confirm, Back and Start retain their existing armed release behavior.

The CPU acceptance case `menu_navigation` covers held-page entry, press/repeat
cadence, long frames, stick hysteresis, conflicting directions, keyboard focus,
repeatable reads and unchanged confirmation ownership. Physical-pad feel was
part of ROAD#2 (waived 2026-11-05, not performed); synthetic state checks do not close that session.

Validation: `scripts/run-acceptance.ps1 -Preset x64-debug` and `x64-release`
both passed, including the new case and Release developer-tool exclusion.
`scripts/check-startup.ps1` passed for both executables with isolated saves and
graceful shutdown; evidence is under `out/validation/menu-navigation-debug/`
and `out/validation/menu-navigation-release/`.

## Remembered match setup (`GAP#6.1`)

The save's independent `"last_match"` section stores the resolved choices of a
normally started match. Its seat-ordered `players` array holds team and concrete
weapon keys and supplies the player count; the other fields are stage, layout,
best-of length, match variant and an optional duration override. Omitted duration keeps using
the tuning default; an omitted variant is Standard. Random weapons and stages resolve before capture;
remembering Random intent would be separate work.

`GameMenu` restores these choices once on launch, after content has supplied the
stage list. Mode and Count focus start at the remembered choices; Team, Weapon
and Stage still require confirmation. Count starts fresh device claims,
including when the remembered devices are missing. Device numbers, readiness,
the active round, scores and progress never enter the saved model. Every choice
remains editable, and returning from a match retains the menu's current
in-memory choices.

The normal Stage confirmation carries a distinct match-start result from a
developer launch. Capture occurs after the first successful level build, once
bot/replay ownership is known, and excludes developer starts and any driven
seat. Restart, rematch and later series rounds do not replace the remembered
setup. Recording a manually confirmed, human-controlled match can remember
those choices; recording does not drive its inputs.

Missing or malformed sections recover independently of display/play preferences
and records. Unsupported weapons use Sprayer; invalid teams recover to a valid
roster; solo keeps either valid team and uses best-of-one. Layout follows the
count, and invalid duration uses the tuning default. A removed stage falls back
to the first manifest entry without consuming randomness; an explicitly chosen
stage excluded from Random remains selectable. An unusable player count drops
only this section. Capture validates the resolved model before writing. The
candidate save replaces the prior file before becoming the remembered value in
memory; a failed write reports on stderr and leaves the prior file and active
match choices usable. Replacement requires serialization, stdio flush, stream
error and close checks to pass; close success alone cannot establish that an
earlier write succeeded.

Validation on 2026-10-18: both `/W4 /WX` game builds and all 37 CPU acceptance
cases passed. `remembered_setup` covers all counts and five tools, exact string
keys, either solo team, legacy/current/newer saves, section isolation, malformed
fields, removed/excluded stages, fresh claims, RNG preservation, strict capture
and actual staging/replacement failures with unchanged memory/bytes and retry.
Display trials retain remembered choices through Keep/Revert and concurrent
changes. A private anonymous-pipe exhibit reproduced a stream error with a
successful close; it supports the writer guard without claiming injected disk
faults in `Save`.

```powershell
./scripts/check-painter.ps1 -Preset x64-debug -RememberedSetupOnly
./scripts/check-painter.ps1 -Preset x64-release -RememberedSetupOnly
```

Both focused checks passed through actual `GameMenu` callbacks. A second hidden
process reloaded the same isolated save and matched independently seeded
Mode/Count/Team/Weapon/Stage pages, with reversed device order, missing/reconnected
pad, fresh joins and confirmations, editable choices and cancellation. Normal
save timing, Pause Restart and two drawn series rounds passed; Debug also checked
developer-script/sparse-bot record/replay starts and an explicitly claimed bot
  on a normal menu start. Debug's existing Setup Paper and Setup Motion regressions
  passed at their display sizes. A follow-up audit corrected the original Release
  omission record: Setup Paper completed its native checks (117 text and 24 motion
  CSV rows, final PASS output and empty stderr), but its wrapper was interrupted
  during contact-sheet generation before writing a final receipt. That is native
  completion evidence, not a passed wrapper result; the original receipts remain
  unchanged. Release Setup Motion remains unrun. Its extra three-resolution
  Count/Team/Weapon animation, readiness, interruption and resize checks contain
  no Release-specific branch or additional save path. Functional completion rests
  on both-preset all-count CPU recovery/transaction checks and the actual Release
  writer/relaunch flow, with Debug covering those shared rendering/lifecycle
  regressions. The broader Release motion matrix remains an explicit limitation,
  not a missing persistence acceptance gate. Both games
also passed isolated published-bank startup, per-monitor v2 DPI awareness and
graceful shutdown with a system-only PATH. Evidence and compact relaunch crops
  are under `out/validation/remembered-setup/`, including the supplementary
  `release-coverage-audit-*.json` receipt. Physical-pad acceptance was
`ROAD#2` (waived 2026-11-05, not performed); these checks use scripted input and establish no performance result.

## Action bindings (`GAP#4.2`)

**Default evaluators and keyboard Jump rebinding are implemented and validated.**
**Every keyboard action and per-slot pad Jump/Shoot/Pause rebinding are implemented (`GAP#4.2`).**
The pad defaults are unchanged (A / LT Jump, RT Shoot, Start Pause), and so are
the keyboard's (A / D, Space, S / Down, left click, Esc). The pad contract is
[below](#pad-buttons-slice-gap42), after the face-button slice it replaced; the
keyboard's is the [keyboard actions slice](#keyboard-actions-slice-gap42). The
author accepted that slice's choices as built on 2026-11-05, so nothing is left.
[Action bindings](../../game/input/action_bindings.h) name the existing gameplay actions
and own typed keyboard, mouse, pad-button and trigger defaults, alongside the
menu action and direction bindings. Pure evaluators consume engine snapshots;
both `PlayerInput` and `MenuInput` use them immediately. There is no new service
or input provider, and today's controls are retained.

Aliases combine each source's held, press and release result independently. In
particular, crossing the jump trigger while A remains held still produces a jump
press. Trigger thresholds remain live tuning with strict `>` comparisons.
Keyboard/mouse focus, mouse button epochs and pad connection retain the engine's
edge suppression. Menu keyboard prior-held reconstruction still happens per key
before combining aliases, and the menu reader retains its arming, conflict,
reconnect/focus-reset and repeated-read rules. Its unbound keyboard Pause action
stays neutral; Escape still means Back in menus.

Stick response, per-slot preferences, raw stick reporting, the strict stick-Y
drop comparison and camera-dependent mouse aim stay in the gameplay reader.
Menu hysteresis, neutral gates and direction repeat stay in their existing
classes, including D-pad navigation while stick navigation is disabled for the
calibration page. The developer bind warning retains its existing seven gameplay
keys, including the existing omission of Enter.

Acceptance: compare default action output with the existing readers, including
opposing/aliased keys, thresholds, held entry, reconnect, focus return and
simultaneous inputs. Real-page checks retain joining, selection, pause and
confirmation behavior. Synthetic devices establish mapping behavior; physical-pad
comfort was `ROAD#2` (waived 2026-11-05, not performed).

Validation (2026-10-19): both builds and all 38 CPU cases per preset pass. The
new headless case compares literal frozen-reader oracles with pure evaluations
and actual `PlayerInput`/`MenuInput` instances using scripted pad snapshots.
It covers independent alias edges, focus/connection/mouse epochs, asymmetric
live trigger thresholds and adjacent float boundaries, held entry, repeated
reads, menu chords/reset/reconnect, direction aliases, strict drop thresholds,
raw sticks, sparse roster extraction and live per-slot preferences.

`ConnectionTextOnly` and `TeamFocusOnly` pass on both presets: 347 comparisons,
362 manual page updates and 16 compact crops per preset. All 32 crops match the
previously accepted captures byte for byte. These checks drive actual Join,
Count, Team and Weapon routes plus a directly constructed Pause page, interrupted
Restart confirmation and fresh Back Resume. They do not test native
`PlayerInput`-to-`GameLevel` pause opening or affirmative Restart/Quit; gameplay
mapping and release edges are covered by the independent CPU case. Both
isolated system-path startups pass with the published bank and per-monitor-v2
DPI awareness. Production and oracle reviews found no remaining issue. Evidence
is under `out/validation/default-actions/`; these hidden checks establish no
physical-pad comfort, attended readability or performance acceptance.

**Keyboard Jump slice implemented and validated (2026-10-20).** Controls /
audio has a Keyboard Jump child, independent saved preferences and an effective
mapping consumed by the actual `PlayerInput`. The child reuses the existing
controls widgets; Controls / audio now has nine rows.

The nine-row layout uses 74-pixel spacing. Keyboard Jump and the Controls/Sticks
Apply labels fit uniformly within the padded row and action column; the child
fits its four actions the same way. Resource validation measures those fitted
bounds with the actual glyphs, including the shipped font's taller capitals.

The finite key domain is the physical `labrador::Key` positions A-Z and Space,
with stable lowercase save names `a`-`z` and `space`, independent of enum
ordinals and typed characters. A/D/S conflict with other gameplay actions and
are refused, leaving 24 choices. W/R remain valid despite their menu aliases.
Space is the default; choosing J replaces only gameplay Jump. Menu Proceed
keeps Space/Enter, and opening skip keeps Space/Escape/Enter. Escape remains
gameplay Pause and F1 remains the gameplay debug control. Modifier chords,
mouse and pad sources are outside this slice; other unsupported keys leave the
pending choice unchanged. Grave/F10/F11 remain reserved developer keys.

Capture owns raw keyboard input before menu navigation or developer shortcuts
run. It waits for every named keyboard key, including the opening control, to
return to neutral, then accepts one eligible press and its release. Simultaneous
keys or another key before that release reject the gesture until a new neutral
input. Escape or the existing owner-aware pad Back cancels capture after keys
drain; disconnected-owner fallback retains the existing menu rules. Focus loss
cancels the gesture without applying it, and return requires fresh neutral
input. Menu action ownership and direction repeat reset on capture entry/exit
and child closure. A captured Space cannot also Apply; confirmation requires a
fresh gesture, and terminal capture samples cannot accept a second time.

In Debug, capture drains reserved-key presses and the Back+Start chord before
the director can open a console/menu or execute queued page work. Queued
scripts, match requests, goto, screenshots, reload content and armed
record/replay requests are discarded with one notice. Active recording/replay,
binds and current settings remain intact. A held chord stays consumed until
both buttons release.

The child edits a pending choice. Apply activates and saves it; Reset restores
pending Space, and Back discards unapplied edits. Save version 3 stores a
separate `input_bindings` member and section, so applying the Controls parent's
copied `PlaySettings` cannot overwrite it. Missing legacy data uses Space.
Unknown names, wrong types, out-of-domain keys and conflicts reset only this
section, preserving display, play, records and remembered setup. Its read
boundary translates validation exceptions into the section recovery path.
If writing fails, the choice remains active, the previous disk file survives,
and the page reports the failure and allows retry. Back after Apply retains
the active choice.

`PlayerInput` borrows the saved preference and rebuilds its effective mapping
only when the key changes. Press edges still come from the engine's continuous
snapshots, so changing to an already-held key does not manufacture a press.
The existing paused-match resume gate also consumes held actions. Replay
continues to store post-mapping `PlayerInputData`; its format is unchanged.

Controls help substitutes the effective key into its captured
`menu_text.help.controls` template. Returning from the child refreshes that
widget before it is shown. The match-opening keyboard reminder also refreshes
before a paused opening becomes visible, while retaining its captured copy,
fonts and geometry rather than adopting unrelated presentation edits. Resource
validation covers all 27 physical-key labels in the actual help/reminder fonts
and fitting areas, including child current/pending/release copy and the optional
developer warning.

Developer collision warnings work in both directions: a bare command bind on
the effective Jump key warns, and a pending/applied key shows a warning when a
bare debug bind already exists. The existing seven default-key warnings remain,
including Space's fixed opening alias and the deliberate omission of Enter.
These collisions remain warnings, and the query is inert in Release.

**Validation (2026-10-20).** Both game/editor presets build under `/W4 /WX`.
All 42 consumer cases per preset have successful final receipts, reconciled as
84 cases. The new CPU checks cover all 27 key names/labels, 24 allowed choices,
fixed menu/opening/pad aliases, actual saved-preference readers, migration and
malformed-section isolation, gesture ownership, held input, focus, repeated
reads, failed-write/retry and unrelated settings. The actual reader and resume
gate retain an already-held new Jump key without manufacturing a press.
Menu-text checks include actual shipped glyph metrics and exact synthetic
boundaries for the uniformly fitted Keyboard Jump/Apply labels.

`KeyboardJumpOnly` passes in both presets at hidden 720p/1080p: Debug checks
44 independently fitted help/status pairs over 406 locally fed menu updates;
Release checks 42 over 402. Each checks ten fresh Save reloads and two actual
paused GameLevel opening reminders. The real Controls child exercises
Apply/Back/Reset, failed-write/retry, independent pending parent audio, effective
help and paused-opening refresh with captured text/layout and frozen simulation,
RNG and available Debug fingerprints. All 88 shared PPMs match across presets.
The ownership leaf checks eleven common observations per preset and eleven
additional Debug observations for queued work, reserved shortcuts, the pad chord
and F10 held through Keyboard. Actual OS focus delivery is outside that
probe. All ten affected legacy UI runs pass: Controls (including Pad Sticks),
percentages, paused options, menu motion and Settings in both presets.

Separate writer and reader OS processes pass in both presets using a retained
private profile: J saves through the targeted setter and loads through actual
Save/PlayerInput, preserving unrelated preferences and save bytes. These are
acceptance-executable process round trips, not game-window relaunches. Both
isolated game startups pass with the published bank, per-monitor-v2 DPI,
system-only PATH and graceful shutdown.

An earlier restricted Release CPU `settings` run failed saving recovered stick
preferences. The unchanged executable passed in a fresh private directory with
explicit filesystem access; the original failure is retained and its cause
remains undiagnosed. Earlier font-fit/test-fixture failures are retained too.
Evidence is under `out/validation/crossfeed-20261020/keyboard-jump-v1/`, including
`consumer-reconciliation.json`, `native-reconciliation.json`,
`ui-reconciliation.json`, `settings-retry/` and `relaunch-final/`. These hidden
implementation checks establish no human comfort/readability, physical-pad,
listening, balance, hardware-baseline or performance acceptance.

### Pad Jump face-button slice (`GAP#4.2`)

**Scoped pad slice implemented and qualified, 2026-10-26.** Each XInput slot
can choose A, B, X or Y as its gameplay Jump face button, default A. LT remains an
independent Jump source with the existing live threshold and alias-edge rules.
Use a discrete choice rather than a new pad-capture interaction. The existing
Pad 1-4 selector and pending/Apply/Back flow establish the menu pattern; retain
the approved presentation treatment.

Profiles belong to XInput slots, not player/view indices or physical-device
identity. Only gameplay Jump changes: menu A/B/X, intro skipping, Start pause,
Back debug, RT shooting, sticks and analog drop retain their current mappings.
A face button's menu role is not a gameplay binding conflict. There is no
unbound-Jump option or trigger reassignment in this increment.

**Model/save/evaluator implemented, 2026-10-26.** `InputBindings.pad_jump`
holds four physical-slot choices and writes canonical `a`/`b`/`x`/`y` tokens
under the existing version-3 `input_bindings` section. Missing/malformed slots
recover independently to A while valid keyboard and other pad choices survive.
The actual `PlayerInput` caches each slot's effective binding, retaining LT and
source-level engine edges when a saved choice changes during held input.
Keyboard Jump Apply merges its key into the latest preferences so it cannot
overwrite newer pad choices.

Debug/Release game builds and `input_bindings`, `action_bindings`,
`keyboard_jump_capture`, `settings`, `remembered_setup` and `resume_countdown`
passed. Coverage includes all choices/slots, sparse slots, LT alias edges,
held adoption, suspend/reconnect/resume, local save recovery, failed writes,
reset and unrelated preferences. Receipts are under
`out/validation/overnight-20261026/` (`input` and `release`).

**Page/help and mapped replay qualified.** Controls now opens `PadJumpMenu`,
with physical-slot and face-button selectors, Reset this pad, Apply and Back.
Pending choices survive slot changes. Apply merges only edited slots into the
latest preferences; keyboard and untouched slots survive. Reset is pending for
the selected slot, and Back discards unapplied changes. Default selection follows
the pausing physical slot, otherwise the first connected pad, otherwise Pad 1.

Shared help names the per-pad choice and LT instead of promising A everywhere.
The opening reminder names the actual sparse roster's buttons and refreshes
while paused without ticking the Level. Menus still use A/B/X and intro skip
still uses A/B/Start. The ten-row Controls layout uses the existing Lato font,
64-unit spacing and valid 8-unit focus padding; no art-rule guard is relaxed.

`check-painter.ps1 -KeyboardJumpOnly` now checks both binding pages. Debug and
Release passed at 720p/1080p: 32 physical-slot/face Apply/reloads, 65 independent
native help/status glyph pairs, pending merge/reset/discard, controlled save
failure/retry, parent audio preferences, connected-owner isolation and selected-B
menu Back. Two actual paused page routes qualify reminder refresh/reversal with
unchanged Level fingerprints, and mixed four-pad reminders fit their cards.
The retained entry/reminder images were visually inspected; this is automated
native rendering and synthetic input, not an attended pad session.

Debug additionally records 360 actual-reader updates for reordered slots through
the production post-mapping recorder/file/player path. Persisted alternate face
choices change live input on 111 frames; replay from decoded settings preserves
every seat stream, fingerprint, six checkpoints, final state and terminal RNG.
Release explicitly excludes that developer replay path. The Release `menu_text`
case and both-preset `menu_presentation` checks also pass. Phase-3 native and
CPU receipts are under `out/validation/overnight-20261026/phase3/`.

No new engine input API or rebinding artwork was needed. Synthetic devices
establish mapping behavior. Physical-pad comfort
was `ROAD#2` (waived 2026-11-05, not performed); attended readability, balance and hardware acceptance
were not performed either.

The [pad buttons slice](#pad-buttons-slice-gap42) below generalises this one and
replaces its page.

### Pad buttons slice (`GAP#4.2`)

**Implemented 2026-10-27; replaces the Pad Jump page.** Each XInput slot has a
`PadProfile`: Jump, Shoot and Pause, each with a required primary control and an
optional alternate. The domain is eleven controls: A, B, X, Y, LB, RB, LT, RT, LS
and RS (pressing a stick in) and Start. Back stays the debug control and the
D-pad stays menu-only. The defaults are the controls the game always had, so an
untouched pad behaves exactly as before: A / LT Jump, RT Shoot, Start Pause.

One control does one action per pad: a profile with an unbound action, an
alternate equal to its primary, or a control used twice is invalid, and
`SettingsSession::set_input_bindings_and_save` refuses it before mutation. Movement, aim and
the stick-down drop stay on the sticks. Menus keep A/B/X/Start and the intro skip
keeps A/B/Start whatever the profile says, as Jump's face choice did before. A
trigger keeps its strict live threshold: the shoot threshold when it shoots, the
jump threshold when it jumps or pauses.

`effective_action_bindings(preferences, slot)` writes the profile into Jump,
Shoot and Pause's pad sources; `PlayerInput` rebuilds a slot's copy only when
its profile changes, so adopting an already held control still makes no edge.
Replay keeps storing post-mapping input, so recordings are unaffected.

**Page.** Controls / audio opens **Pad Buttons** in the Pad Jump row's place:
Pad, Jump, Jump (also), Shoot, Shoot (also), Pause, Pause (also), Reset this pad,
Apply, Back, on the same ten-row Controls layout. Left/Right cycles a row through
the domain (alternates add None first) and skips any control another row of the
same pad already uses, with a status saying so, so a pending profile is always
valid. A discrete choice was kept over a press-to-capture gesture, as for the
face slice. Pending profiles survive slot changes; Apply merges only edited
slots into the latest preferences; Reset is pending for the selected pad; Back
discards. Default selection still follows the pausing slot, then the first
connected pad. The match-opening reminder names each slot's saved controls,
in two columns for a shared profile and one line per pad when they differ.

**Save.** `input_bindings` gains a `pads` array of four objects, each with
`jump`, `shoot` and `pause` arrays of one or two canonical tokens (`"a"`, `"lb"`,
`"lt"`, `"ls"`, `"start"`, ...). It stays save version 3. A slot that fails to
parse or validate recovers to the defaults alone; a malformed array recovers
every slot without touching the keyboard key. When `pads` is absent, the older
`pad_jump` face array migrates per slot into Jump's primary.

**Checks.** `input_bindings` covers every control on every entry of every slot
against an independent oracle, the conflict query, invalid profiles, tokens,
thresholds, the actual reader (sparse slots, remap, reconnect, resume, and moved
Shoot/Pause with Start keeping its intro and menu roles), legacy migration,
per-slot recovery and failed writes. `menu_text` checks the copy and every
control label in the actual OptionRow. `check-painter.ps1 -KeyboardJumpOnly`
ports the Pad Jump native matrix to the new page, adding a skipped-conflict
Shoot Apply. Physical-pad comfort was `ROAD#2` (waived 2026-11-05, not performed), and rebinding artwork belongs
to the later UI pass.

Keyboard actions other than Jump are the
[keyboard actions slice](#keyboard-actions-slice-gap42) below.

Labrador declined the action-evaluation request (engine report 21, formerly
`GAP#F2`) in `197aff1`: evaluating a binding table is the action map, which its
boundary table gives to the game, and its clients already combine sources by
rules that disagree. The evaluator stays client code; see the
[closed entry](engine-reports-closed.md#21-digital-action-evaluation-remains-client-code--declined-197aff1).
Pad Buttons is now a real pad-rebinding caller, but it chose discrete cycling
over capture, so a pad-capture request still has no caller.

### Keyboard actions slice (`GAP#4.2`)

**Contract (2026-10-28).** The keyboard seat's six gameplay actions become
rebindable on one page: Move left, Move right, Jump, Drop, Shoot and Pause.
Mouse aim stays on the mouse, F1 stays the gameplay debug control, and menus,
intro skip and the developer keys keep their fixed keys whatever the player
chooses.

- **Domain.** Every action takes one control. Move left, Move right, Jump and
  Drop take one key from the Keyboard Jump slice's domain (A-Z and Space, the
  same save names and labels). Shoot takes one of those keys or one mouse
  button (Left, Right, Middle, Mouse 4, Mouse 5), because its shipping default
  is the left click and the hand on the mouse is the one that aims. Mouse
  buttons on the other actions are not in this slice.
- **Fixed aliases.** Escape always pauses a match (it is also menu Back and the
  capture's cancel key), so the Pause row is **Pause (also)**: one optional
  extra key, default None. Down always drops beside the chosen Drop key. Neither
  alias is in the domain, so neither can be taken by another action.
- **Defaults** are the controls the game always had: A, D, Space, S (and Down),
  left click, Esc. An untouched keyboard behaves exactly as before.
- **Conflicts.** One control does one action. Capturing a control another row
  already uses is refused with a status, as Keyboard Jump refused A/D/S and Pad
  Buttons skips controls in use; nothing is swapped silently. Jump's refusal
  now follows the pending choices, so A is free for Jump once Move left moves.
- **Reserved keys.** Escape, Enter, Backspace, the arrows, F1-F12 and the grave
  key are outside the domain, so the console, the debug menu, the F-key binds
  and menu navigation cannot be captured. A bare developer bind on a chosen key
  stays a warning, now for every effective key rather than Jump alone.
- **Menus.** Menu navigation is unaffected: W/A/S/D and the arrows still move,
  Enter/Space still select, Esc/Backspace still go back, R still shuffles, and
  the menu prompts keep naming those fixed keys. The extra Pause key opens the
  pause menu from a match; Esc or Back closes it, as before.
- **Page.** Controls / audio's **Keyboard Keys** row (the Keyboard Jump row's
  place) opens the existing child, grown to Move left, Move right, Jump, Drop,
  Shoot, Pause (also), Reset all keys, Apply, Back on the same Controls layout.
  Each action row shows its pending control; activating it runs the existing
  press-and-release capture for that action (Shoot also accepts a click). Reset
  restores every default pending; Apply merges the six choices into the latest
  preferences, keeping pad profiles; Back discards. The capture's ownership,
  neutral, chord, focus and cancel rules are unchanged.
- **Save.** Version 3 stays: `input_bindings` keeps `keyboard_jump` and gains a
  `keyboard` object `{ "move_left": "a", "move_right": "d", "drop": "s",
  "shoot": "mouse_left", "pause": "none" }` (mouse tokens `mouse_left`,
  `mouse_right`, `mouse_middle`, `mouse_x1`, `mouse_x2`). A missing object reads
  the defaults. A damaged object, or one that conflicts with Jump, recovers the
  five to the defaults; if Jump then conflicts, Jump recovers to Space too. Pad
  profiles and every other section survive.
- **What the keyboard seat is shown.** The match-opening keyboard reminder and
  the Controls help name the effective keys (`{left}`, `{right}`, `{drop}`,
  `{shoot}` and `{pause}` join `{jump}` in the help template, each at most
  once). Menu prompts are unchanged because menu keys are.

**The calls, accepted as built (the author, 2026-11-05).** Refuse rather than swap on conflict;
mouse buttons for Shoot only; Escape and Down kept as fixed aliases; one
control per action with no keyboard alternates; the A-Z/Space domain kept
rather than widened to digits, arrows or modifiers.

**Implemented 2026-10-28.** `InputBindings` gains the five keyboard choices
beside `keyboard_jump`, with `KeyboardAction`, a `DesktopControl` (a key or a
mouse button) and per-action domain, name, label and conflict queries in
[input_bindings.h](../../game/input/input_bindings.h). `effective_action_bindings` writes
the six into the desktop table, keeping Escape, Down, F1, the intro skip and
every menu key; `PlayerInput` rebuilds its copy only when a keyboard choice
changes, so adopting a held key still makes no edge. `KeyboardJumpCapture` now
targets one action against the pending choices and, for Shoot only, counts mouse
buttons in the same neutral/chord/focus rules. `KeyboardJumpMenu` keeps its
class and widgets and grows to the nine rows above, each action an `OptionRow`
whose activation starts that action's capture. The Controls help, the opening
reminder and the developer-bind warnings name the effective keys. The page text
is `menu_text.keyboard_jump` in `presentation.json`, validated for every label
in every row, every release message and the help with and without the warning.

The game spells the five mouse tokens itself, because `MouseButton` has no
names as `Key` has; that ask is parked in the
[engine-report ledger](engine-reports-closed.md#what-is-deliberately-not-here).
One fixed interaction carries over: as everywhere in the menus, the first
direction after a capture needs one neutral frame, so a click released and an
arrow pressed in the same frame moves nothing.

**Checks.** `input_bindings` covers the six domains against explicit token and
label tables, twenty reserved keys, defaults equal to the old table, per-profile
conflicts, the custom and keyed-Shoot mappings, the actual reader (moved keys,
fixed Down/Escape/Space/menu A, held adoption, focus, conflict refusal), the
save schema and round trip, refusal before mutation and recovery for thirteen
damaged objects with and without a clashing Jump. `keyboard_jump_capture` runs
every key for every action against pending choices (142 accepted, 20 refused),
all five Shoot clicks, clicks ignored elsewhere, key-and-click chords, focus and
Escape. `menu_text` pins the copy, the tokens and the mouse labels.
`check-painter.ps1 -KeyboardJumpOnly` drives the real page through Controls,
moving Move left, Shoot (a right click), the extra Pause and Jump onto the freed
A, and checks Apply's merge, the reload and Reset all keys.

**Decided 2026-11-05.** The author accepted the calls above as they stand.
Widening the domain, keyboard alternates and the extra Pause key closing the
pause menu (Esc does that today) are not started and are not planned.

### Mouse clicks in menus (`REV#33`)

**Done 2026-11-12.** The keyboard seat's mouse now works the menus the way its
keys do: a left click selects (Enter, Space, pad A) and a right click goes back
(Escape, Backspace, pad B). The 2026-11-10 project review
([REV#33](../review/2026-11-10-project-review.md#mouse-input-in-menus-rev33)) found
that menus read keys only.

- **No pointing.** A click acts on the focused row wherever the cursor is; there
  is no hover focus or hit-testing through the UI camera. That larger half was
  not designed.
- **A click held from play cannot confirm a menu.** Left click is the default
  Shoot and right click the default Sub, so a click held at the buzzer, into
  Pause or into Results would otherwise release onto a row. The buttons are
  fixed menu bindings like the keys (`ActionBindings::menu_mouse_buttons`) and
  pass through `MenuInput`'s armed release: a click fires on release only if
  its press was seen by the menu, so every `reset_actions()` disarms a held
  click as it does a held key. The mouse arms apart from the keys, as each pad
  does, so a click held from play never holds up Enter or Escape released over
  it (the keys win a frame where both release). Releasing both buttons
  together chooses neither, focus return disarms, and a cancelled mouse
  capture (a new button epoch) releases nothing.
- **Where.** The game's menus, the pause and end pages and the replay skip
  take clicks (`GameMenu`, `GameLevel` and the Debug director pass
  `GameData::mouse()`). Keyboard Keys' capture reader does not, so a click
  there is still a Shoot or Sub choice, never Back.
- **Copy.** The prompt bars and the Controls help still name A/Enter and
  B/Esc; with no pointing, a click is a shortcut rather than a control to teach
  there. The README and the how-to-play sheet name it.

`menu_navigation` checks the slice with a real `Mouse`: left proceeds and right
backs only on release, once; Shoot and Sub held across a `reset_actions()` stay
neutral on release; a fresh click then works; both buttons together, a
cancelled capture, a click across focus loss and return, and the middle button
do nothing; a reader built without a mouse ignores clicks; a pad reset keeps the
mouse's armed click; Enter and Escape released over a click held from play act
at once, and that click's later release does nothing. The painter's
`-PracticeReplayOnly` leaf, which pauses and resumes with Enter while the
keyboard seat holds Shoot, is the case that first showed the keys must not
share arming with the mouse.

## Presentation rate (`GAP#L9`)

**Vsync setting built 2026-11-04; accepted by the author 2026-11-05.** The author asked for a vsync option on 2026-11-04 and chose to
add the switch in Labrador rather than file a report first, as report 28 was
answered. See [Vsync setting](#vsync-setting-gapl9) below. The rest of this
section is the earlier inspection that led there.

**Inspected 2026-10-29 ([slice](#presentation-rate-inspection-slice-gapl9)).**
`SIMULATION_HZ` deliberately fixes gameplay at 60 Hz; changing
`ApplicationOptions::target_fps` changes that step, not just presentation. The
pinned D3D11 backend presents with sync interval 1 and exposes no client vsync
switch. A presentation-rate setting must first identify its engine seam and
supported policy, separately from simulation and any interpolation work.

Inspect the current engine API and master before proposing a client setting or
report. Define its persistence and visible acceptance on the intended refresh
rates before implementation; this row does not supply a ready engine change.

### Vsync setting (`GAP#L9`)

**Engine.** Labrador's `Renderer::set_vsync(bool)` and
`ApplicationOptions::vsync` (labrador#106, merged 2026-11-04) present with a sync interval of 0 on both
Direct3D backends when vsync is off, and with no tearing flag, so a windowed
game is still composed rather than torn. The pin is that merge on master, and
moves to the next tag that carries it.

**Game.** Options gains a `Vsync` On/Off row after Fullscreen
(`menu_text.items.vsync`, the forty-sixth item). It is saved with the other
display settings as the flat `"vsync"` key (save version 6; older saves read
as On). Apply hands it to the renderer straight away, without the display
trial, which is kept for resolution and window mode, and `main.cpp` sets it
before the first frame. To fit eight rows, Options' rows draw in their own
font, `main_menu.fonts.options` (`lato_black_36`), with
`options_spacing.y` at `82`. The other pages keep `lato_black_48`.

**What Off does here.** Gameplay still steps at `simulation::simulation_hz`, and nothing
reads `Application::step_position()`. With vsync off the engine draws as fast
as it can, and every frame between two steps shows the same picture. So Off
lowers input-to-display latency and costs GPU time. It does not make motion
smoother on a high-refresh display. Interpolation would be its own row.

**Accepted 2026-11-05.** The author accepted the setting as built. The check
on MattPC that was planned (Off on the 59.951 Hz display, both windowed and
fullscreen, against an `overlay.perf` capture: draws/s well above 60 and no
tearing in a window) was not performed. The painter's Options fixtures
describe the eight rows, and they and their leaves passed on MattPC in both
presets on 2026-11-04.

### Presentation-rate inspection slice (`GAP#L9`)

**Recorded and deferred (2026-10-29).** The inspection the boundary above
asks for, against the pin (v0.2.0, `1e60fb2`) and Labrador master (filed at
`b96bad6`, re-checked at `8e91aab`; none of the 22 commits between them touch
the cited lines):

- D3D11 calls `Present(1, 0)` (`engine/render/d3d11/device_resources.cpp:395`
  on both) and reports `requested_swap_interval = 1` (`d3d11/renderer.cpp:70` at
  the pin, `:50` on master). D3D12 is the same
  (`d3d12/device_resources.cpp:511` on both). Vulkan sets
  `VK_PRESENT_MODE_FIFO_KHR` only (`vulkan/device_resources.cpp:1157` at the
  pin, `:1178` on master).
- `ApplicationOptions` has `target_fps` (`engine/app/application.h:66` at the
  pin, `:69` on master) and no vsync or present-interval option on either.
- The game sets `target_fps = SIMULATION_HZ` (`game/main.cpp:52`), and nothing
  in `game/` or `scripts/` calls `Application::step_position()`
  (`application.h:295` at the pin, `:291` on master), so the client does no
  interpolation.

**Receipt.** One Debug `overlay.perf` run (`game/debug/commands/view_commands.cpp:55`)
on MattPC: visible 1920×1080 window, D3D11, host load not controlled,
`+seed 7 +stage movement_course +players 4 +bot all paint`, then `perf` and a
600-interval `perf.capture`. Windows reports the display as 59 Hz, which is
an integer truncation: `QueryDisplayConfig` gives 59951/1000 Hz on three paths
and 60/1 on one. The capture is complete and every row is engine-paired:

| Draws/s | p50 ms | p95 ms | p99 ms | Max ms | Updates | x2 frames |
|---:|---:|---:|---:|---:|---:|---:|
| 59.236 | 16.665 | 16.887 | 33.500 | 33.788 | 613 | 10 |

The ten ~33.5 ms intervals fall every 59 rendered frames (0-based rows 61
to 592, CSV `frame` 62 to 593),
each carrying two updates, while their `end` phase (9–11 ms) matches normal
frames, so the extra time is outside the measured Present-wait phase. A
59.951 Hz/60 Hz beat alone would drop a frame about every 20 s, not every
second; this run does not diagnose the cause. Row 0 (five updates) and row 2
(none) follow the capture start. The receipt, CSV/JSON, log and overlay
screenshot are under `out/validation/gapl9/`. CPU wall time, uncontrolled
load: it qualifies no visible pacing, which was
[`POL#25`](../polish/polish-frame-pacing.md#remaining-acceptance)'s to qualify (waived
2026-11-05, not performed).

**Deferred until** the author wants presentation decoupled from the 60 Hz step
(a high-refresh, uncapped or vsync-off mode), or attended visible captures
(`POL#25`'s, waived 2026-11-05) show the once-a-second long interval on an uncontended run. Either
way, the next step is an engine report for a present-interval option and,
for a decoupled rate, a client `step_position()` consumer; no client setting
precedes it. This chooses no refresh-rate policy, setting or persistence.

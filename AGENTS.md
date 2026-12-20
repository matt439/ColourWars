# AGENTS.md

This file provides guidance to AI coding agents when working with code in this repository.

## What this is

ColourWars is a local split-screen paint-shooter (up to four players, two teams,
score is painted surface) and the first client of the **Labrador** 2D game
engine, consumed as a submodule at `external/labrador`. This repository is an
ordinary C++ application that links the engine. The game uses a Win32 entry
point and Windows implementations of rendering, audio and gamepad input.

The engine now has **four render backends** — `d3d11`, `gl`, `vulkan` and `null`,
chosen at configure time by `LABRADOR_RENDER_BACKEND`, **three audio backends** —
`sdl3`, `webaudio` and `null`, chosen by `LABRADOR_AUDIO_BACKEND`, **two input
backends** for the pad — `sdl3` and `web`, chosen by `LABRADOR_INPUT_BACKEND`,
and **three window backends** — `win32`, `sdl3` and `web`, chosen by
`LABRADOR_WINDOW_BACKEND`. This repository sets none of them and gets the Windows
defaults, `d3d11`, `sdl3`, `sdl3` and `win32`. The rest are the engine's
business: `gl` and `vulkan` are the implementations that prove the render seam,
and each `null` records what it was asked to do so a headless test can read it
back. There is nothing to do here unless this game grows a reason to run without
a GPU or without a speaker.

The project was ColourWars, then ChromaClash, then ArtAttack, and has taken its
first name back. The identifiers have now followed: the engine swept its own
side in `6b5c0bd` (`artattack::` → `labrador::`, `artattack_settings` →
`labrador_settings`), and this repository did the same in the matching commit,
renaming the executable to `ColourWars.exe`, its Win32 class to
`ColourWarsWindowClass` and the content target to `colourwars_content`. Nothing
in either tree is named for the paint-shooter's middle name any more.

One thing deliberately still spells it: the historical documents —
`docs/review/` here and in the engine — are the reviews as written, so
rewriting them would make a record stop matching what was actually reviewed.
They also still say `mattmath::`, the math library's old namespace (the
author's name, not the game's), which became `labrador::` in engine `v0.3.0`;
this tree followed at that pin bump.

## Open work

[TODO.md](TODO.md) is the index of open work: **NOW** gives the order, and each
row points to the doc that owns its detail. A fresh thread starts there. Its
editing rules are at its end; the main one is that a row leaves in the same
commit that finishes it.

## Commits and pull requests

Commit completed, validated work on a local working branch. If starting from
`master`, create a working branch before committing. Continue that branch across
related tasks, accumulating commits until the user requests a pull request.

Open a pull request only when the user explicitly asks, covering the accumulated
work on that branch. Do not create a new branch or pull request for each commit,
or split dependent commits across separate pull requests unless asked. Keep work
local until the user authorizes a push.

`master` takes changes only through the required `gate` check, and a pull
request must be up to date with `master` to merge. When `master` moves, merge it
into the branch, wait for the new run and merge on its green; a merge queue is
not available on a personal account, so this step is the session's. Nobody
bypasses `gate`: the ruleset lists no bypass actors, the owner included,
because sessions act as the owner's account. Never add one, and never disable,
loosen or delete the ruleset to land a change, even for a single merge. If CI
itself is broken, the fix lands like any other change: a pull request runs its
own `ci.yml`, so a pull request that repairs CI goes green on the repaired
workflow. A pull request that weakens `gate`, `lint.py` or the jobs `gate`
needs in order to pass is a bypass in disguise, and its body must say so.

## Build and run

The manual build needs **VCPKG_ROOT** set for the toolchain in `CMakePresets.json`,
CMake 3.26 or newer, Ninja, Visual Studio 2022 or newer with the C++ workload,
and the Windows SDK. Configure and build from an x64 Developer shell
(`vcvars64.bat`) or Visual Studio's integrated CMake. For the desktop build helper
and full prerequisites, see [the development guide](docs/development.md#building).

```
git clone --recurse-submodules https://github.com/matt439/ColourWars.git
# or, on an existing clone: git submodule update --init --recursive

cmake --preset x64-debug            # or x64-release
cmake --build --preset x64-debug
out/build/x64-debug/game/ColourWars.exe
```

Two more presets are for checking, not playing. `x64-asan` is RelWithDebInfo
with MSVC AddressSanitizer over the game, the engine and the probes; its
`ColourWars.exe` needs the Developer shell's `PATH` to find the sanitizer's
runtime DLL, and it cannot be packaged. `x64-analyze` is Debug with `/analyze`,
built by `scripts/report-analyze.ps1` for its warning counts. Both are
described in
[docs/code-hygiene.md](docs/code-hygiene.md#sanitizer-and-static-analysis-presets-rev61).

### Developer console (Debug only)

Debug builds take launch arguments and have a console and a debug menu; Release
compiles out the console, menu, registry, commands and binds (the unreachable
`DebugMatchTarget`/`DebugPageTarget` interfaces, their adapters and a few plain
`Level`/`Player` members remain, so no layout depends on `_DEBUG`). Full reference: [docs/debug-console.md](docs/debug-console.md).

```
out/build/x64-debug/game/ColourWars.exe +stage movement_course +players 4
```

Each `+name` starts a statement; the match starts without menu navigation. In a
match **`** opens the console (the match freezes while it is open; Escape
closes), **F2**-**F4** collision, camera and paint overlays, **F5** restart,
**F6** pause, **F7** step, **F9** toggle
movement feedback. Anywhere, **F10**/**F11** or holding pad **Back+Start** opens
the debug menu. `help` lists the commands. The console also tunes
`tuning.json`/`presentation.json` live (`tune`; `tune.save` writes only the
edited tokens back to `game/content/`), puts scripted bots on idle seats
(`+stage movement_course +players 4 +bot all paint`), and records and replays
seeded matches bit for bit (`seed`, `record`, `play`). The F-keys are default
binds (`bind`/`binds`, kept in `%LOCALAPPDATA%\ColourWars\debug\binds.cfg`), and
`console.live 1` keeps the match running under the console. A repeatable review
is one command - `ColourWars.exe +exec review_feedback_ab +quit` - with the
scripts in `scripts/debug/`. The gate
`COLOURWARS_DEV_TOOLS` comes from `_DEBUG` in `game/debug/dev_tools.h` - never a
`/D` flag, so the acceptance probes agree on class layouts - and no existing
class has a member that depends on it. Code is in `game/debug/`; the CPU case is
`scripts/acceptance/debug_console.cpp` (its checks are in the same-named
folder; `run-acceptance.ps1` compiles a case's folder with it), which also
checks that the Release executable carries none of the console's RTTI names.

The build mirrors the reviewed runtime assets from `game/content/` beside the exe
([cmake/runtime_assets.cmake](cmake/runtime_assets.cmake), the `colourwars_content`
target, which runs every build so asset-only edits are picked up), so the game
runs from anywhere. It resolves content beside the executable, not against the
working directory — the engine's rule (`engine/app/content_root.h`), which
`Application::load_manifest` applies to the manifest and
[game/main.cpp](game/main.cpp) applies to startup reads for tuning, presentation
and locales. See [game/directory_consts.h](game/directory_consts.h).

## Tests

**There are no CTest targets in this repository, by design.** The engine test
suite lives with the engine, and Labrador puts its tests, benchmark and sample
behind `PROJECT_IS_TOP_LEVEL` — so consuming it as a submodule brings in the
library and nothing else. A `ctest` run from here is empty, not broken.

The game's own probes are not CTest tests either, and that is a choice rather
than an omission. `scripts/run-acceptance.ps1` compiles them only when asked,
so the default build stays the game, and it owns what CTest would not give
them: case selection, a Windows Job Object and deadline per probe, retained
logs and evidence, and `acceptance-summary.json`. They link the build's own
output rather than a copy of it: [game/CMakeLists.txt](game/CMakeLists.txt)
builds every game source but `main.cpp` into the `colourwars_game` static
library, the two platform adapters into `colourwars_rumble_gamepads` and
`colourwars_display_awake`, and links all three into the thin `ColourWars`
executable. A probe links `colourwars_game.lib` and chooses each adapter by
linking its library or defining the adapter's symbols itself.

Consumer acceptance checks live under `scripts/acceptance/`. From an x64 VS
Developer shell, `scripts/run-acceptance.ps1 -Preset x64-debug` (or
`x64-release`) builds the game and checks the game library for ammunition,
paint coverage and save regressions. `-Preset x64-asan` runs Release's list
under AddressSanitizer. They do not create a graphics/audio device
or touch the player's save. `scripts/check-startup.ps1` separately checks a
hidden game process, its per-monitor DPI awareness, isolated save, diagnostics
and graceful shutdown.

Check runs are silent. The game holds every sound at zero while
`COLOURWARS_MUTE` is set to anything but `0` (`game/config/sound_groups.h`), and
so do the opt-in probes that open a real audio device. Every script that starts
one of those dot-sources `scripts/lib/quiet-game.ps1`, sets the variable for its
children and restores the caller's value afterwards. Set `COLOURWARS_MUTE=0`
first to hear a run. The same variable also mutes a game you launch by hand.
The one exception is the Debug painter background fixture, which plays at 1-4%
so its mute checks still test something.

Each case is declared once, in `scripts/acceptance/cases.psd1`: its name, its
group (default, Debug-only or opt-in), extra sources, arguments, start rank,
whether it is slow in Debug, and `Quick`, `NeedsTrial` or `OwnLeg` where one
applies. A new case is a `.cpp` there plus one entry; the
runner and CI read the list and write no case names of their own. Probes share
`scripts/acceptance/support/probe.h`: `acceptance::require` throws on a failed
check, and `acceptance::run_probe` turns an escaping exception into a `FAIL`
line and exit code 1.

Use `-Cases ammo,text_wrap` to select a subset, including with `pwsh -File`.
PowerShell arrays also work; names are trimmed and case-insensitive, while
empty names, unknown names and duplicate selections are refused. `-ExcludeCases`
removes cases from the chosen/default list. `-OptIn` selects the opt-in group.
The two `NeedsTrial` cases take a private file and require `-CompileOnly`.
Compile them with `-OptIn -CompileOnly` or name them with `-Cases` and
`-CompileOnly`. `-QuickOptIn` selects the opt-in cases declared `Quick`.
`-OwnLegOnly` and `-SkipOwnLeg` split the list as CI's Debug legs do, and
`-SkipSlowDebug` (Debug only) leaves out the cases declared slow in Debug.
`scripts/check-acceptance-selection.ps1` checks these rules without starting
CMake, a compiler or the native helper.

`scripts/check-painter-selection.ps1` checks every focused painter selector,
false/conflicting switches, `-CompileOnly` routing and trial-path preflight in
PowerShell 5.1 and pwsh.
It uses private scratch files and starts no compiler, native probe or GPU.

Explicit `OutputDirectory` paths on the painter/acceptance runners and their
selection checkers, and painter `TrialPath`, use the caller's PowerShell
filesystem location when relative. The movement-feedback, paint-fx,
display-awake, frame-pacing, acceptance-process, stage-registration,
debug-console, finish-details, startup, failure-reporting, sandbox-release and
run-balance scripts follow the same `OutputDirectory` rule.
The selection checks cover separate
PowerShell/process directories, trial hashes and caller-state restoration.
If worktree-status collection is unavailable, painter's explicit
`-OmitWorktreeStatus` skips that query and records its omission in the receipt.

Each acceptance executable has a runtime deadline of 3,600 seconds, adjustable
with `-RunTimeoutSeconds`. Its merged output is retained while it runs in a
`*-run.log.raw` sidecar and decoded into the usual UTF-8 log on completion.
Timeout or cancellation cleans only that probe's private Windows Job Object;
compilation and the initial CMake build have no new deadline. Already-running
parallel compiles finish during cancellation; queued compiles are skipped.
`-CompileOnly` does not load the native process helper. Once setup reaches case
scheduling, the runner writes `acceptance-summary.json` even if a case fails or
the run is cancelled. It lists each case's compile and run times and outcome,
longest first. CI uploads it. From the same Developer shell,
`scripts/check-acceptance-process.ps1` qualifies ownership, deadlines, logging
and cancellation with isolated processes under PowerShell 5.1 and pwsh.

To run engine tests, configure the submodule as its own top-level project:

```
cmake --preset x64-debug -S external/labrador -B out/labrador/x64-debug
cmake --build out/labrador/x64-debug
ctest --test-dir out/labrador/x64-debug --output-on-failure
ctest --test-dir out/labrador/x64-debug -R <name>    # a single test
```

CI ([.github/workflows/ci.yml](.github/workflows/ci.yml)) always lints changed lines
for whitespace errors and conflict markers, and checks that relative links and
heading anchors in tracked Markdown outside `external/` resolve
(`scripts/ci/check_doc_links.py`). Pushes and pull requests that change
only Markdown or image/video files under `docs/images/` skip the Windows jobs.
Deleting a packaged Markdown file still runs full CI, as do code, scripts, schemas,
runtime assets and submodule changes. A pull request's run is the only full run
its change gets: when every Windows job passes, a `record` job uploads an artifact
named `passed-tree-<tree>` for the tree they built, and a push whose commit has
that exact tree skips the Windows jobs. A merge of a branch already up to date
with `master` is that tree, which the ruleset now requires; anything else, or a
failed lookup, builds in full, as do manual runs and `v*` tag pushes. The `gate`
job is the one required check: it always runs, and fails unless lint passed and
the Windows jobs passed or were rightly skipped. A pull request that moves the
engine pin must pin a revision on Labrador's `master` whose push run passed
there, which `lint.py` asks Labrador's API. Such a pull request stays red until
then, so a branch pin cannot merge; pin the merge commit or a tag, because a
commit that was never `master`'s tip never gets a push run. An author-authorized
version tag on `master` that matches `project(VERSION)` publishes that run's
checked Release ZIP and matching PDB. See [the release guide](docs/releasing.md#publish-only-after-the-author-authorizes-publication).
Change detection and its regression checks live in `scripts/ci/`.

Full CI runs five parallel Windows legs, each building for itself: Debug
`crossfeed`, the rest of Debug's cases, Debug's other checks, Release's cases
and Release's other checks. The acceptance legs run the default cases for their
preset and the Release leg also runs the `Quick` opt-in cases. They use
`-Parallel 4`. The slow Debug cases (`crossfeed`, `press_tower`, `menu_text`
and `debug_console`) run in full CI and can be left out locally with
`-SkipSlowDebug`.

The checks legs compile all opt-in cases and the painter with both pad readers.
The Debug leg also compiles the frame-pacing probe and
builds and queries the console's CPU menu model. Both presets run movement
feedback, paint effects, display-awake and startup checks. After a successful
build, independent check steps run even when earlier checks fail. The checks
legs configure WARP explicitly (`ENG#34`). Movement feedback and paint effects
use the hosted-software functional lane in both presets, with all pixel
assertions intact; they are not hardware or performance acceptance.
The default probes remain hardware-only, and pin/renderer changes require
separate strict Debug/Release real-GPU qualification before merge (see
[adapter evidence policy](docs/crt-trial.md#adapter-evidence-policy)). Content
failures, crashes and unexpected startup errors fail CI. Release builds the
redistributable ZIP separately with WARP disabled, checks its startup refusal
on the hosted runner and exercises its content with the WARP executable.

[nightly.yml](.github/workflows/nightly.yml) runs what is too long or too exact
for a pull request on `master`'s tip: the painter (plain matrix and leaves, through
`scripts/check-painter-sweep.ps1`) and every runnable opt-in case.
Two more legs came with `REV#61`: `asan` builds `x64-asan` and runs the default cases
under AddressSanitizer, and `analyze` uploads `scripts/report-analyze.ps1`'s
`/analyze` counts, annotates any warning outside the committed baseline and
cannot fail.
It is not a required check. A scheduled failure opens or updates one issue,
`Nightly sweep failed`, which the next green scheduled night closes, and its Configure keeps `master`'s vcpkg cache current for
pull requests. `scripts/check-painter/hosted-known-failures.txt` names any leaf
whose exact pins hold only on a real GPU. The painter uses `-HostedSoftwareFunctional`: every existing pixel
assertion runs on a truthfully classified D3D11 software adapter. This is not
hardware acceptance; the default local probes still require hardware. The
scheduled issue lifecycle records functional CI health only, not hardware
qualification. The runner has no audio endpoint, so
the job sets `COLOURWARS_NO_AUDIO_ENDPOINT` and the painter skips its music flow,
which therefore runs only on a machine with one.

### What a green pull request means

A green `gate` means the change is merge-ready: nobody needs to rerun the suite
afterwards, because that run repeats CI on the tree CI built. What neither CI
nor a rerun can prove stays a human check, named in the pull request body when a
change touches it, and is not a reason to rerun anything:

- how it looks on a real GPU (a periodic `check-painter-sweep.ps1` and plain
  `check-painter.ps1` on MattPC);
- physical pads and rumble, listening, and attended performance captures;
- anything needing a foreground desktop (`check-debug-console`,
  `check-finish-details`, `CI#1`);
- how it plays.

The [first-run review](docs/review/2026-11-10-first-run-review.md) ran the
PowerShell build helper from a fresh clone without a developer environment.
CI runs [build-helper fixtures](scripts/check-build.ps1) for tool discovery,
diagnostics and streamed output. The
[2026-12-16 pin qualification](docs/review/engine-reports.md#verification-of-the-2026-12-16-bump)
ran default acceptance in both presets and the visual, startup and package
checks on `v0.5.0` (`d3d11` / `sdl3` / `sdl3` / `win32`). A failing scheduled
nightly is the signal to look;
the rest of the time, nothing is owed.

## Audio: accepted replacement bank and optional fallback

A fresh clone includes `game/content/sounds/paint_exe.xwb` and its definition.
The build validates the tracked bank before staging it; normal game builds do
not need Python or FFmpeg. The 115 WAV masters (99 unchanged accepted masters
and 16 pending attended listening), retained CC0 recordings,
editable scores/recipes and per-wave provenance live under
[game/audio/paint_exe/](game/audio/paint_exe/README.md), which documents bank
reproduction with `scripts/audio/tools/XWBTool.exe`.

The existing game bindings use the replacement set. On 2026-11-05 the author
accepted its hooks and gameplay mix as they stand (`POL#23`) and waived the
listening and hardware checks (`ROAD#3`), which were not performed; a further
cue hook is new work.
The normal Release ZIP includes the validated bank, provenance and CC0 terms.
Private legacy audio must never be staged or packaged.

Absent the bank, `manifest.json` still marks it `"optional": true`: the loader
substitutes a silent bank and reports it once on stderr. Keep that fallback
working and check it separately from the normal release. See [NOTICE](NOTICE).

## The engine submodule

`external/labrador` pins an exact revision — a fact about this repository, not a
floating reference. `git submodule status` is the authoritative answer to which
revision; deliberately no SHA is written into docs, since it goes stale the first
time the pin moves. To move it, checkout the new revision inside the submodule,
**build before committing**, then `git add external/labrador`.

**The pin follows Labrador's releases.** When the engine tags a new minor or
major version (`v0.2.0` → `v0.3.0`, `v1.4.2` → `v2.0.0`), move the pin to that
tag **within a week of the tag**. A patch release may wait for the next reason
to move. A first client that sits a release behind is reporting against an
engine that no longer exists, and every week of drift makes the bump larger and
the report ledger staler. If the bump can't land in that week, because it
breaks the build or acceptance, the blocker goes in [TODO.md](TODO.md) and,
where the engine is at fault, in the report ledger. Don't just leave the pin
where it is.

Engine changes belong in the Labrador repository, not here. `labrador_settings`
and `labrador_strict_warnings` — the interface targets carrying mandatory
language/ABI settings and `/W4 /WX` warnings that every real target compiles
against — are defined by the engine and deliberately *not* copied here; two
definitions across two repositories would drift.

What this client owes the engine instead is a **report**, and there is a ledger
of them at [docs/review/engine-reports.md](docs/review/engine-reports.md): each
one a case where the API forced a bad answer, carrying as its exhibit the
workaround that is in this repository because of it. They are drafted here
rather than in the submodule because a report is a thing the client owes, and
this is the client. Reports are struck as the engine answers them — declined,
document-only and needs-more-evidence answers close a report too — and a pin
bump is when the answers become visible — so **after moving the pin, read that
file**: it records what each closure lets this repository delete.

The engine's own review documents live at `external/labrador/docs/review/` and
are historical, not current.

## Architecture

The overview is [docs/architecture.md](docs/architecture.md): the directory map,
the intended dependency direction, `GameData`, the state stack, `Level` and
`Scene`, the builders, the five startup JSON files and the main class chains.
[docs/oop-guide.md](docs/oop-guide.md) walks the hierarchies;
[docs/README.md](docs/README.md) and [scripts/README.md](scripts/README.md)
index the docs and the scripts. Keep those pages true when a change moves what
they describe. The rules that follow from that structure:

- **`GameData` is the shell's, not the objects'.** States, menu pages,
  `MenuContext`, `StagePreview` and `game/debug/` hold it; nothing in
  `game/objects`, `game/ai` or `game/carried` names it. A state unpacks it into
  a builder's constructor, and each object is constructed with only what it
  uses. Keep it that way: it is what lets the probes build a real `Level`
  against fakes.
- **Nothing in `game/objects` or `game/ai` includes a `states/` header**, and
  code outside `game/debug/` reaches the developer tools only through
  `debug_director.h`, `debug_targets.h` and `debug_overlay_draw.h` (and the
  `dev_tools.h` gate). `cmake/check_layer_includes.cmake` fails the build on a
  break of either rule or of the `GameData` one above.
- **The engine-free contract headers** (`game/contracts/`: `level_format.h`,
  `simulation.h`, the `*_contract.h`, `*paint*_geometry.h`,
  `paint_fill_region.h` and `match_variant.h` headers) include
  only the standard library and each other, because the editor compiles them
  without the engine's include path. A new one goes in that folder, where
  `cmake/check_contract_includes.cmake` fails the build on any other include.
  The `game/` root keeps only the shell; configuration, persistence, input and
  the match types have their role folders (docs/architecture.md).
- **A match is pushed above `GameMenu`, never in place of it.** When a page or
  state is added, add its stack shape to docs/architecture.md and to the
  comment at the top of `game/states/match/game_states.h`.
- **`Level::players_` is indexed by roster participant**, not by device slot
  (`player_num()`) or human pane; use `participant_for_view` and
  `view_for_participant` to cross between them.
- **C++ says *how*; data says *which* and *how much*.** A jump's shape is code,
  its three numbers are tuning. Anything whose value would change the code -
  animation states the code switches on, member defaults a builder overwrites -
  stays in C++. Moving a number into JSON so it can be a scripting layer is the
  failure mode to avoid. Tuning and presentation stay two files, and neither
  becomes a manifest entry.
- **Player-facing copy lives in `presentation.json`**, not in C++: that is the
  only text a locale can reach ([docs/localisation.md](docs/localisation.md)).
  `COLOURWARS_LOCALE=qps-ploc` runs the bracketed test locale.
- **Levels are never optional.** A stage the manifest names and the disk lacks
  is a content bug that must fail at startup, not three screens later.
- **Nothing seeds a save.** `Save` writes its own defaults on first run; the old
  `./save/save_data.json` path is only read once to carry an older save across
  ([game/directory_consts.h](game/directory_consts.h)).

## Conventions

Includes are written **from the repository root** — `#include "game/pch.h"`,
`#include "engine/render/camera.h"` — resolved by the one include directory
[game/CMakeLists.txt](game/CMakeLists.txt) adds. Engine files reaching for
`"game/..."` is caught by the engine's `check_engine_includes` target, which from
this tree is the only thing enforcing that direction.

Naming (from the engine's `docs/design/CONVENTIONS.md`, which the game follows):
`PascalCase` types, `snake_case` everything else, `snake_case_` private members,
bare `snake_case` public struct fields, `snake_case` enumerators
(`WeaponType::sprayer`), `SCREAMING_SNAKE` for macros only. Accessors are the
bare noun (`bounds()`, not `get_bounds()`); setters take `set_`.

The game is a *client* and is held to a client's standard, not the engine's.
Labrador's `PHILOSOPHY.md` governs engine code; game code meets the engine at
small interfaces and chooses its own grammar behind them. It still compiles under
`/W4 /WX`, and `game/pch.h` is the precompiled header for every translation unit.

Two rounds of full source review are recorded in the engine repository under
`external/labrador/docs/review/`; findings filed against `game/` there refer to
this code, written while the two repositories were one.

## The game is deliberately OOP-heavy — do not "fix" it

This code is full inheritance and virtual dispatch, several levels deep and
multiple where it suits: `ProjectileMist → DiffusingProjectile → Projectile →
MovingObject + AnimationObject + Collider`, `WeaponBucket →
RelativeVelocityWeapon → Weapon → TextureObject + SoundBankObject`,
`MainMenuStageSelect → RosterSetupPage → MainMenuPage → MenuPage → State +
SoundBankObject + DebugPageTarget`,
`StructurePaintable → Structure + PaintableObject` (and `Structure →
TextureObject + Collider`, with `Collider → CollisionObject`). `Player` even
holds two `DrawObject` subobjects, one through `AnimationObject` and one through `TextureObject`
([the guide](docs/oop-guide.md#players-two-drawing-bases)). **That is the
design, not drift.**

The engine says the opposite about itself and says so loudly, which is exactly
why this is worth stating. Labrador's **T11** makes inheritance and virtual
dispatch "tools of last resort, not the default modelling grammar" — and then
scopes itself, in its own words: T11 is *"not a licence for ... imposing this
style on the engine's users"*; it governs "the engine's own code and everything
it ships", while "game code meets the engine at small interfaces and chooses its
own grammar behind them — full OOP or full performance."

`PHILOSOPHY.md`, "The object model", is explicit that both ends are
first-class: a game may be "written in full OOP — one registered object per
entity, hierarchies as deep as its author likes — or for full performance",
and interface granularity is "the user's performance dial". It names this game
directly: *"The paint-shooter is a client rather than shipped code and is bound
by none of it."*

**The rule that follows, and the one that matters here:** a finding that holds
this code to T11 — "replace the hierarchy with values", "this should be a
variant", "too much virtual dispatch" — is misfiled. Per PHILOSOPHY, the honest
answer to it is "the engine's API made that awkward, fix the API" *in Labrador*,
or nothing at all. Read the `game/` findings in
`external/labrador/docs/review/` with that in mind; they were written while the
two repositories were one. Refactoring this game toward value-first C++ to match
the engine is not a cleanup, it is deleting the demonstration.

## What this game is for

It is the engine's **first and real client** — the proving ground. The README
puts it plainly: an engine with no client is a library of guesses, and this is
what keeps saying "this API is awkward" loudly enough to be worth fixing. Its
OOP-heavy shape is a load-bearing part of that: it exercises the full-OOP end of
the dial that the engine's own code never will.

It is **not** the copy-me template. That role belongs to the engine's
`samples/`, which `ARCHITECTURE.md` calls "the permanent second client that
keeps the boundary honest, and the template a new project copies" — and, unlike
this game, samples are shipped code and therefore *are* bound by T11. When
demonstrating engine usage, know which of the two you are pointing at.

## History

`master` runs back to 2023-12-19 — the ArtAttack repository's history filtered
to the game's side of the split. Most of it is under `ArtAttack/` rather than
`game/`; use `git log --follow` to cross the rename.

The first 119 commits (2022-12-30 to 2023-10-10) share no ancestor with
`master` and are deliberately not published: they carry Microsoft fonts and
third-party code that are not ColourWars' to redistribute. They used to be the
`original-2022` branch and now live only in the private
`matt439/ColourWars-2022-archive`. Do not push them back here.

# Code hygiene and maintenance

This is the live owner for `HYG` rows in [TODO](../TODO.md). The author asked
for source-file splits and comment audits on 2026-10-28. These are independent
maintenance slices alongside the gameplay backlog; they do not change its
arena/tuning order. Since 2026-10-29 it also owns the CI-gate rows `CI#2` to
`CI#8`; `CI#1`, the foreground debug-console check, stays with
[the debug console](records/debug-console-record.md#foreground-checks-ci1). It also
records the outcomes of three rows of the frozen 2026-11-10 project review,
`REV#6`, `REV#61` and `REV#62`, and the hygiene rows the 2026-11-12 TODO
audit found, `HYG#93` to `HYG#103`.


> Closed historical records were split to [Code hygiene closed records](records/code-hygiene-record.md) (`REV#18`).

## TODO audit follow-ups (2026-11-12)

On 2026-11-12 an audit of TODO.md found no `OPEN` rows and looked for work an
engineer could start without the author. These eleven survived its checks.
Each is small, changes no gameplay and flattens no hierarchy. Four
(`HYG#95`, `HYG#99`, `HYG#100` and `HYG#101`) take up what the
[`REV#61` record](#sanitizer-and-static-analysis-presets-rev61) lists as not
checked. Line numbers are from `68e3dc2e`.

### Evidence directories that fill the disk (`HYG#93`)

**Done** (2026-11-12). On 2026-11-12 the check output on MattPC had reached
about 570 GB: `out\validation` alone was 236 GB, `out\acceptance` 30 GB and
each `out\hyg*` run folder about 50 GB, with more in short scratch roots under
`C:\`. Each run took a fresh `-OutputDirectory` and kept everything it built,
the painter compiling `painter_visual.exe` and its `.obj` into every run folder
and the sweep giving each leaf its own. CI artifacts expire; nothing local did,
and neither [scripts/README.md](../scripts/README.md) nor
[development.md](development.md) mentioned cleanup.

Measured on one passing `DurationTextOnly` leaf at `220d4809`: the Release run
folder was 32 MB, of which the probe was 31 MB (`painter_visual.obj` 25 MB,
`.exe` 6 MB) and the evidence 1.4 MB (captures, contact sheets, `result.json`,
logs); in Debug the probe was 41 MB and the evidence 1.5 MB. So about 97% of a
passing leaf was the compiled probe.

- `check-painter.ps1` now deletes `painter_visual*` `.exe`, `.obj`, `.pdb` and
  `.ilk` from the run folder once a run has passed, after the probe process is
  disposed, and records the names and bytes in `result.json` as
  `removed_after_pass`. A failed run, and a `-CompileOnly` run, keep the probe.
  The sweep runs `check-painter.ps1` once per leaf, so it inherits this.
- [scripts/clean-validation.ps1](../scripts/clean-validation.ps1) is a dry run
  by default: it lists `out/validation`, `out/acceptance` and every `out/hyg*`
  folder (or `-Path`) with each kind of run (runs sharing a parent) by count,
  size and age, and what `-Apply` would remove. A run is a GUID folder or a
  painter sweep shard (`<preset>-<n>-of-<m>`, or a folder holding
  `sweep-summary.json`), which is kept or removed whole: the sweep writes every
  leaf of a shard under one `evidence/<preset>`, so counting leaves would keep
  the newest few and orphan the summary's references to the rest, failed
  leaves included. `-Apply` keeps the newest `-Keep` runs of each kind
  (default 3, by creation time, or a reused shard's summary time) and removes
  the rest; `-ReceiptsOnly` also trims the kept runs to their JSON, log and
  CSV files, except under a run whose `result.json` says `failed`, which keeps
  its probe as `check-painter.ps1` left it. It touches only runs, so a reused
  folder such as `out/acceptance/<preset>` is listed and left alone, and it
  refuses a drive root, a checkout and `out/build`.
- [scripts/check-clean-validation.ps1](../scripts/check-clean-validation.ps1)
  builds a synthetic tree (plain kinds, three sweep shards of five leaves with
  one failed leaf each, one shard unfinished without its summary, a failed
  standalone run, a reused per-preset folder and a named folder among runs) and
  checks that the dry run changes nothing and plans the right runs, that
  `-Apply` keeps and removes the right ones, shards whole, and nothing outside
  them, the `-ReceiptsOnly` trim and that it spares failed runs, `-Keep 0`, and
  the three refusals. It starts no build, compiler or game.
- [scripts/README.md](../scripts/README.md#disk-use) has a "Disk use" section,
  and [development.md](development.md#consumer-acceptance) points to it.

Checked on MattPC, 2026-11-12: `check-clean-validation.ps1` passed 47 checks
under pwsh 7 and Windows PowerShell 5.1, and failed as it should with
`clean-validation.ps1` mutated to keep one run too many, to trim receipts
instead of everything else, to count a shard's leaves as runs (as the first
version did, which review caught) and to trim a failed run. A Release and a Debug `DurationTextOnly` leaf
passed and left 1.4 and 1.5 MB with `removed_after_pass` naming the exe and obj
(31.9 and 41.2 MB removed); a Release `TurbulenceMoverOnly` run given an
invalid trial file failed and kept both. `check-painter-selection.ps1` passed
under pwsh 7 and Windows PowerShell 5.1. A dry run over this worktree's own
output listed its one remaining run. No `-Apply` was run on anyone's real
output; that, and how often, is the user's to choose with the dry run in front
of them.

### A build check for the layering rules (`HYG#94`)

**Done 2026-11-12; build only, nothing played differently.**
[cmake/check_layer_includes.cmake](../cmake/check_layer_includes.cmake) runs as
the `colourwars_check_layer_includes` target, wired like the contract check:
`colourwars_game` depends on it, so every build of the game or a probe runs it.
It fails, naming the file and the line, on a `game/states/` include under
`objects/`, `ai/` or `carried/`; a `game/` include under `carried/` other than
`game/pch.h` and `carried/`'s own headers (the facts' "nothing in the game but
the precompiled header" never counted a carried type including another); an
`objects/` include under `ai/` outside its allowlist (`aim_facing.h`,
`paintable_object.h`, `player_input_data.h`, `player_team.h`, `sub_type.h`,
`weapon_type.h`, the six it includes today); the identifier `GameData` under
the three folders once block and line comments are stripped; and a
`game/debug/` include outside `game/debug/` other than `debug_director.h`,
`debug_targets.h`, `debug_overlay_draw.h` and `dev_tools.h`. Only `game/` is
scanned; the probes under `scripts/acceptance/` may reach any debug header.

Run with `cmake -P` against copies of `game/` with one planted violation each,
it failed on all five rules (a states include in `objects/`, a `config/`
include in `carried/`, `player.h` in `ai/`, `class GameData;` in `ai/`, and
`debug_console.h` in `states/`) and passed on a copy that names `GameData` only
in comments and inside a longer identifier. A planted `states/` include in
`carried/moving_object.h` stopped the real Debug build at the check. Both
presets build with it in place. [architecture.md](architecture.md#dependency-direction)
now says the facts are checked by the build, and AGENTS.md names the script
beside the rules; the file-level include-cycle fact is still checked by hand.
The script has no regression test of its own, like the contract check.

The row as filed:

[architecture.md](architecture.md#dependency-direction) lists what
holds "(checked 2026-11-05)": nothing in `objects/`, `ai/` or `carried/`
includes a `states/` header; `carried/` depends on nothing in the game but the
precompiled header; `ai/` reaches `objects/` only through value headers and
`paintable_object.h`; `objects/`, `ai/` and `carried/` never name `GameData`;
and outside `game/debug/` the Debug seam is three headers. AGENTS.md calls the
`GameData` rule what lets the probes build a real `Level` against fakes. But
the same page says "Only `contracts/` has a checked boundary" (line 156): the
facts were checked once, by hand. A grep at `68e3dc2e` finds them all still
true, so a check would pass today and fail only on a regression.

First step: add `cmake/check_layer_includes.cmake` beside
`check_contract_includes.cmake`, wired into the build the same way
(`game/CMakeLists.txt:296`). It fails on a `game/states/` include under
`objects/`, `ai/` or `carried/`; an `objects/` include under `ai/` outside a
named allowlist (the value headers and `paintable_object.h`); any game include
under `carried/` but the precompiled header; the identifier `GameData` in code
(not comments) under the three folders; and a `game/debug/` include outside
`game/debug/` other than the three seam headers and `dev_tools.h`.

Done when the build fails on a planted violation of each rule and passes
without it, and architecture.md says "checked by the build" in place of the
date.

### Read the nightly `/analyze` count against a baseline (`HYG#95`)

**Done 2026-11-13: the first hosted night ran the comparison.** The
`REV#61` verdicts end: "a number other than nine on a later run is the thing to
read." Nothing read it. The nightly `analyze` leg runs with `continue-on-error`,
`report-analyze.ps1` fails only when the build does, and the `report` job opens
the issue only when a leg fails, so a tenth warning would have sat in a 14-day
artifact nobody opens.

[scripts/report-analyze-baseline.json](../scripts/report-analyze-baseline.json)
holds the nine accepted warnings (code, repository-relative file, line and
function), and `report-analyze.ps1 -Baseline <file>` compares this
repository's warnings with it; the engine's are Labrador's and are not
compared. Entries match by code and file, then by exact line; what is left in
a group pairs in line order as a moved warning, so an edit above a warning does
not report it, and the rest are new or vanished. The result goes to
`analyze-summary.json` (`baseline.new`, `baseline.vanished`), to the console,
as a `::warning` annotation on each new warning's file and line and a
`::notice` for each vanished one when `GITHUB_ACTIONS` is set, and as a table
in `GITHUB_STEP_SUMMARY` when that is set. `-WarningsLog <file>` recounts an
earlier run's `analyze-warnings.log` from the same checkout without building.
The nightly leg passes `-Baseline` and keeps `continue-on-error`: whether a new
warning should fail the night changes what the nightly signals, so it is a
separate call. A warning that is fixed or accepted is a baseline edit in the
same commit.

Checked on MattPC, 2026-11-12: a full `report-analyze.ps1` run at `220d4809`
found the same 11 distinct warnings as on 2026-11-10 (nine here, two in the
engine; `wWinMain`'s frame is now 34,988 bytes). Recounting its log, under
pwsh 7 and Windows PowerShell 5.1:

- against the committed baseline: "all 9 match the 9 accepted", nothing new or
  vanished;
- against a copy without `DebugPerf::reset`: one new C6262 at
  `game/debug/capture/debug_perf.cpp(304)`, with its annotation and summary row;
- against a copy with `Editor::choose_user_stage` moved seven lines and an
  extra entry in a file with no warning: the moved entry matched and the extra
  one was reported vanished.

The step summary was written to a local file in the GitHub format. Not seen
yet: the hosted nightly's job summary, which the pull request's own nightly
trial (the workflow's `pull_request` paths include the script and the
baseline) or the first night after merge will show.

Seen on 2026-11-13. The first scheduled night after the merge was
[run 43462006681](https://github.com/matt439/ColourWars/actions/runs/43462006681).
Its `analyze` leg ran with `-Baseline` and logged "/analyze client: 9 warning(s): C6011 x1, C6262 x8",
"engine: 2" and "/analyze baseline: all 9 match the 9 accepted". The step-summary
block is written on that same path whatever the verdict, so the job page carries the
"/analyze against the baseline" heading and that verdict. The page itself was not read through the API:
`gh` exposes neither job summaries nor a check-run summary for this job.

### Close the nightly issue on a green night (`HYG#96`)

**Closed by the 2026-11-16 scheduled run (UTC).** The `report` job opens or
comments on `Nightly sweep failed` when a scheduled night fails, and its body
said "Close this once a night passes". Nothing acted on a green night, so the
issue stayed open until someone noticed: issue #72, opened by the failure on
2026-11-09, was still open on 2026-11-12 after green nights on 2026-11-10 and
2026-11-11, against AGENTS.md's "the rest of the time, nothing is owed".

`nightly.yml` now has a `close` job. On `schedule`, when every leg succeeded,
it lists open issues whose title is exactly `Nightly sweep failed` and closes
each with a comment linking the green run; the issue body now says the next
green scheduled night closes it. A failed, cancelled or timed-out night still
goes to `report` and opens or updates the issue as before. The job is
schedule-only, so a pull request cannot exercise it: `workflow_dispatch` takes
a `close_trial` input that skips every leg and runs only the close path, with a
comment that says it was a manual trial. A manual run without the input runs
the legs and does not close anything.

Checked on MattPC, 2026-11-12: the workflow parses as YAML with the input,
the `windows` job's `!inputs.close_trial` guard and the `close` job's
condition as written; the job's script, run under bash with a stand-in `gh`,
reported "No open" for none and closed one and two listed issues with the
trial or green-night comment; and the same read-only `gh issue list` query and
`--jq` filter against the repository returned `72 OPEN`.

The 2026-11-13 scheduled night
([run 43462006681](https://github.com/matt439/ColourWars/actions/runs/43462006681))
failed in its `asan` leg. lodepng is a static library that came in with that day's
engine pin bump, and it broke the ASan link. The fix is under the `x64-asan` preset
below. The `report` job then commented "Failed again" on #72 and `close` was skipped,
as designed. The author later closed [#72](https://github.com/matt439/ColourWars/issues/72)
on 2026-11-13. The scheduled failure on 2026-11-14 opened
[#88](https://github.com/matt439/ColourWars/issues/88), the next failure added a comment,
and the green [2026-11-16 close job](https://github.com/matt439/ColourWars/actions/runs/43907043322/job/133457681529)
closed it with a [link to the passing run](https://github.com/matt439/ColourWars/issues/88#issuecomment-6923021623).
That scheduled sequence exercised the full issue lifecycle. All run dates here are UTC.

### Editor undo without copying its history (`HYG#97`)

**Done 2026-11-12; nothing the user can do changed.** `Impl::mutate` now
reserves room for one more snapshot (doubling the capacity when it grows, so
appends stay amortised), erases the redo tail and moves the new snapshot in,
then swaps the live document. Only the reserve can throw, and it runs before
anything changes, so a failed edit still leaves history and document as they
were. `LevelDocument::save` had the same copy (it duplicated the whole history
to replace one entry); it now prepares only that entry and swaps it in after
the file is replaced. No depth cap, as filed.

`check_long_history` in `scripts/probes/level_editor/editing_checks.cpp`
makes 600 edits after a save, undoes all of them (dirty until the last, clean
at the saved state), redoes them all back to the last edit, undoes to the
middle and branches there, checking the redo tail is gone and the branch
undoes back to the middle. `check-level-editor.ps1` passed in both presets
with it, the existing undo, redo and dirty checks included.

The row as filed:

Every edit in the level editor copies the whole undo history.
`Impl::mutate` (`editor/level_document_impl.h:74-91`) builds `next` from every
retained snapshot up to the current one (lines 84-85), appends the new one and
swaps. Each snapshot is the whole document's JSON, and shipped stages are
15 to 35 KB, so after a thousand nudges each further edit copies about 30 MB.
The comment says the copy exists so allocation happens before the swap; the
same guarantee holds without it.

First step: keep the order but replace the copy with
`history.reserve(history_index + 2)`, then erase the redo tail, then
`push_back` the snapshot, which cannot reallocate into reserved capacity. No
depth cap: capping undo changes what the user can do, and the dirty state
reads the history, so a cap is a separate call.

Done when the editor's undo, redo and dirty checks in
`scripts/acceptance/level_editor/` still pass, with a new one over a long run
of edits, and `check-level-editor.ps1` passes in both presets.

### Three members nothing calls (`HYG#98`)

**Done 2026-11-12; nothing played differently.** All three are deleted. The
rerun sweep listed every lower-case identifier declared in a `game/` header,
counted its tokens over `game/`, `editor/`, `scripts/` (the probes count as
callers) and the engine, and kept those found only in their own header and
source. Of the names with two tokens or fewer, every one but these three is
used (`display_awake_` is a member held for its lifetime; the rest are a
declaration and one use). A second pass for data members that are only ever
written found none but `display_awake_`. So the audit's three were the whole
list. `is_paused` went too: the gap audit's `LevelEffect` sketch that returned it
is not the design that shipped, because the hurt accent, elimination burst and
movement flecks landed as `combat_feedback`/`movement_feedback`
([combat](polish/polish-combat-feedback.md) and [movement](polish/polish-movement-contact.md)
feedback), not as an `AnimationObject` effect family.
`TextDropShadow` keeps its shadow colour and its getter; only the setter nobody
called is gone.

*(Follow-up, 2026-12-26, `CR26-185`: additional unused compatibility methods
and write-only `MovingObject::rotation_` in `game/carried/` were removed in
Wave 2A.)*

Both presets build under `/W4 /WX`. The default acceptance list (`-Parallel 4`)
passed in Release (81 cases) and in Debug with `-SkipSlowDebug` (78); the four
slow Debug cases were not run locally.

The row as filed:

After the [`HYG#73`](records/code-hygiene-record.md#dead-code-in-the-game-hyg73) sweep, a grep over
`game/`, `editor/`, `scripts/` and the engine finds three members only at their
own declaration and definition: `AnimationObject::is_paused`
(`game/carried/animation_object.h:58`, `.cpp:169`),
`TextDropShadow::set_shadow_color` (`game/carried/text_drop_shadow.h:45`,
`.cpp:65`) and `KeyboardKeysMenu::pending_bindings`
(`game/states/settings/keyboard_keys_menu.h:27`). None is in
[the OOP guide](oop-guide.md). The audit's scan was rough, so a proper sweep may
find more.

First step: rerun `HYG#73`'s unreferenced-symbol scan over `game/`, counting
the probes as callers, and delete what is truly unused. Before deleting
`is_paused`, read the frozen [gap audit](review/gap-audit.md)'s effect-family
sketch, whose `for_deletion()` returns it; keep it if that design is still the
intended one.

Done when both presets build and the default acceptance cases pass.

### The game, editor and opt-in cases under AddressSanitizer (`HYG#99`)

**Done 2026-11-12; no finding.** The `REV#61` record listed as not checked:
`ColourWars.exe` from `x64-asan` was built and never started, and the opt-in
cases, the painter, startup and the editor checks were not run under the
sanitizer. Each of the three this item named has now run once under
`x64-asan`, on MattPC with MSVC 14.51 under heavy parallel build load (so no
timing here is a measurement), and none produced a sanitizer report.
`check-level-editor.ps1` gained `-Preset x64-asan` for it. The results are
recorded in the `REV#61` section, under
[the game, editor and opt-in cases](#the-game-editor-and-opt-in-cases-under-the-sanitizer-2026-11-12).

### A heap-leak check over repeated `Level` builds (`HYG#100`)

**Done 2026-11-12.** MSVC's AddressSanitizer has no leak detection (`REV#61`,
not checked), and nothing else looked: no file under `game/`, `editor/` or
`scripts/` called `_CrtMemCheckpoint` or `_CrtSetDbgFlag`. A rematch or series
builds a new `Level` each round, so a per-round leak would grow over a long
couch session unseen.

`level_heap` is a new `debug-only` case in
[cases.psd1](../scripts/acceptance/cases.psd1)
([level_heap.cpp](../scripts/acceptance/level_heap.cpp)); it refuses to compile
without `_DEBUG`, since only the debug CRT keeps the counts. Against the probe
fakes (CPU assets, silent banks, no thread pool, so every allocation is on the
checked thread) it registers every stage the manifest lists, then builds a
`Level` on each with one keyboard player holding fire and three bots, two to a
team, plays 180 fixed steps and destroys it. One round over all 13 stages warms
the first-use caches; two more rounds run between two `_CrtMemCheckpoint`
calls, with tools, difficulties and the seed rotating per round.
`_CrtMemDifference` must then find no growth in normal or client blocks, by
count or by bytes, and the window must have allocated something. On growth the
case prints the totals and, up to 200 blocks, `_CrtMemDumpAllObjectsSince`
(allocation number, address, size, first bytes) on stderr. It first checks the
detector itself: one `new int` between two checkpoints reads as one block of
growth, and none once deleted.

[check-acceptance-selection.ps1](../scripts/check-acceptance-selection.ps1)
assumed `balance_runner` was the only Debug-only case and the last in Debug's
list; it now reads the Debug-only cases from the declarations and requires each
once in Debug's list and never in Release's.

Results (MattPC, `x64-debug`, under parallel build load):

- The case passes: 26 measured builds over 13 stages, 0 blocks and 0 bytes of
  growth, with about 1.0 GB allocated and freed in the window. No leak was
  found. It compiles in 4 seconds and runs in 5, so it is not slow in Debug.
- A planted leak of one block per build (`new int(0)` discarded at the top of
  `LevelBuilder::build_level`, not committed) failed it with `26 blocks,
  104 bytes` and the 26 four-byte blocks listed. The planted line was reverted
  and the case passed again on the rebuilt library.
- `check-acceptance-selection.ps1` passed under pwsh 7.

Not checked: leaks of the shell around a match (the state stack, menus,
`GameLevel`'s results and replay), which need a device; Release, whose heap
has no debug counts; and memory the two vcpkg DLLs allocate.

### One clang-tidy defect pass (`HYG#101`)

**Done 2026-11-12: 377 distinct findings, no defect, nothing changed.**
`REV#61` recorded that clang-tidy was not attempted, and the
[project review](review/2026-11-10-project-review.md) (line 1043) found nothing
outside `external/` that references it. clang-tidy's defect checks cover ground
`/analyze` does not, such as use after move, needless copies and slicing, which
matters in deep virtual hierarchies. It stays a one-off report, not a gate.

How it ran, on MattPC from `220d4809`: clang-tidy 22.1.3 from Visual Studio's
Clang component (`VC/Tools/Llvm/x64/bin`), over a `compile_commands.json`
exported by an `x64-debug` configure into a separate build folder with
`-DCMAKE_EXPORT_COMPILE_COMMANDS=ON` (built once, so generated headers exist).
The 262 translation units under `game/` and `editor/` were kept and their
`/Yu` and `/Fp` arguments removed, because clang cannot read MSVC's
precompiled header; `/FI` still includes `game/pch.h` as source. The probes
under `scripts/` and the engine were left out. The command for each file:

```
clang-tidy -p <filtered db> --extra-arg=/WX- --header-filter=hyg-tidy.(game|editor). --checks=-*,bugprone-*,performance-*,cppcoreguidelines-slicing,misc-redundant-expression <file>
```

No `modernize-*` and nothing that pushes value semantics, per AGENTS.md. Every
translation unit parsed (only `game/resource.rc` was refused, as not C++).
Deduplicated across the headers that each unit repeats, the pass reported 377
distinct findings in 27 checks: 309 in `game/`, 68 in `editor/`. None from
`cppcoreguidelines-slicing`, `misc-redundant-expression`,
`bugprone-use-after-move`, `bugprone-dangling-handle` or
`bugprone-undefined-memory-manipulation`. Each was read against its code, and
none is a defect that can be reached, so no source changed and no build or
acceptance case was rerun for it.

The bulk checks, read as classes:

| Check | Distinct | Verdict |
|---|---|---|
| `performance-enum-size` | 70 | Enums on `int` that would fit a byte. A layout preference; no hot array of them was found worth shrinking. Stands. |
| `bugprone-easily-swappable-parameters` | 86 | Adjacent `int`/`float` parameters (rectangle edges, ranges, coordinates). An API style finding with no call site found passing them swapped. Stands. |
| `bugprone-empty-catch` | 50 | The save, last-setup, profile and binding readers' field-by-field recovery (`HYG#59`), which keeps a default when one field fails; the `noexcept` paths in `atomic_file.cpp`, `fatal_report.cpp` and `rumble_gamepads.cpp`, where nothing may escape and failure is the return value; and three editor sites that keep the last good preview or leave a malformed record unmirrored, each commented. Stands. |
| `bugprone-throwing-static-initialization` | 28 | Namespace-scope `const` `Colour`, `Vector2F`, `RectangleF` and short string constants. The engine's math constructors are not `constexpr`/`noexcept`, which is the whole finding; none can throw. Stands. |
| `bugprone-derived-method-shadowing-base-method` | 27 | 26 are the two rapidjson SAX handlers in `editor/stage_registration.cpp`, which shadow `BaseReaderHandler` by design (CRTP). The other is `Player::velocity`, which exposes `MovingObject`'s protected accessor and returns it. Stands. |
| `performance-inefficient-string-concatenation` | 16 | Error and console messages built once. Stands. |
| `bugprone-narrowing-conversions` | 13 | `int` to `float` of small counts, indices and pixel sizes. Stands. |
| `performance-no-int-to-ptr` | 12 | Win32 `LPARAM`/`DWORD_PTR` reference data cast back to its object, the API's only shape. Stands. |
| `performance-inefficient-vector-operation` | 9 | `push_back` loops over short lists at load or console time. Stands. |
| `bugprone-misplaced-widening-cast` | 9 | `size_t(strip.begin + index)` and `size_t(view * count + participant)` in `structure_paintable.cpp` and `teammate_markers.cpp`: small `int` sums that cannot overflow before the cast. Stands. |
| `bugprone-float-loop-counter` | 8 | Drawing and bot loops stepping by a tile width, a cell, a period or half a body width, all positive and fixed, over world-sized ranges. Stands. |

The remaining checks, one by one:

- **`bugprone-parent-virtual-call` (6)**, the ball, grenade, jet, mist,
  planted and spray projectiles calling `AnimationObject::update` past
  `Projectile`/`DiffusingProjectile`: both of those declare `update` pure and
  define no body, so the animation base is the only update to reach. Stands;
  it is the hierarchy working as drawn.
- **`bugprone-unchecked-optional-access` (4).** `player.cpp:775` and `:806`
  read `fixed_slab_support_` and `ramp_support_` only after
  `fixed_slab_support_at`/`ramp_support_at` returned a point, and both return
  `nullopt` first when their optional is empty. `profiles_menu.cpp:218`
  (`finish_name_edit`) is reached only from `update_name_edit`, which runs
  only while `name_edit_` holds a value. False positives.
- **`bugprone-suspicious-stringview-data-usage` (4)**, `debug_command.cpp:34`
  and `:48`, `replay.cpp:46` and `:888`: each `data()` goes to
  `std::from_chars` with an explicit end pointer, so no terminator is read.
  False positives.
- **`bugprone-exception-escape` (6)**, the implicit move constructors of
  `ContentCatalog`, `DrawItem`, `LocaleFile`, `MenuText` and `DebugBinds` and
  a console lambda's: the throw found is `bad_array_new_length` inside the
  Debug STL's container move, which allocates an iterator-debugging proxy. Not
  a path a valid size reaches. Stands.
- **`performance-move-const-arg` (6).** Four `std::move(between_rounds)` of a
  trivially copyable `std::optional<Session>` in the menu pages, one of
  `LevelMatch` in `level_builder.cpp:133`, and `StageRegistrationError`
  moving its message into `std::runtime_error`, which takes it by `const&`.
  No effect, no harm, and the menu moves stay right if `Session` grows. Stands.
- **`performance-no-automatic-move` (5)**, **`performance-unnecessary-value-param`
  (4)**, **`performance-unnecessary-copy-initialization` (3).** `const` locals
  returned, `std::string` parameters taken by value (`LevelLoadedInfo`'s
  snapshot is passed an rvalue by its other constructor) and a
  `DebugMenuRow` and two 16-byte rectangles copied as locals. Off any measured path. Stands.
- **`bugprone-return-const-ref-from-parameter` (2)**, `resolved` in
  `animation_object.cpp` and `within_nesting_limit` in
  `level_loaded_info.cpp`: both are called only inside the full expression
  that uses the result, so no temporary dies first. Stands.
- **`bugprone-implicit-widening-of-multiplication-result` (2)**, `64 * 1024`
  and `1024 * 1024` constants. Stands.
- **`bugprone-branch-clone` (2).** `keyboard_keys_menu.cpp:160` gives the
  cancelling phase and the fallback the same "wait for neutral" status, and
  `main_menu_players.cpp:360` sends three different seats to `normal`. Both
  intended. Stands.
- **`bugprone-integer-division` (1)**, `game/contracts/simulation.h:20`: the
  truncation to whole 100 ns ticks is the point, and the comment above says
  so. Stands.
- **`bugprone-inc-dec-in-conditions` (1)**, `editor_canvas.cpp:557`, an
  `++current != end()` after a separate `!= end()` test. Well defined. Stands.
- **`bugprone-random-generator-seed` (1)**, `std::srand(time)` in
  `game/main.cpp` for the menus' Random picks; matches draw from
  `MatchRandom` (`HYG#39`). Stands.
- **`bugprone-bitwise-pointer-cast` (1)** and
  **`bugprone-multi-level-implicit-pointer-conversion` (1)**: `bit_cast` of
  `GetProcAddress`'s result to a function pointer in `window_dpi.cpp`, and
  `LocalFree(arguments)` in `editor/main.cpp`. The Win32 idioms. Stands.

Compiler warnings clang itself raised under the `/W4` flags, outside the
chosen checks and not errors under MSVC: 24 `-Woverloaded-virtual` (a `draw`
override hiding the other `draw` overloads of `AnimationObject` or the
engine's `TextureObject`; they differ in arity, or for `Weapon::draw(DrawList&,
bool)` take a `const RectangleF&` that does not convert to `bool`, so a call
meant for a hidden overload fails to compile rather than picking the wrong one,
and it is the hierarchy's shape), two `-Wswitch` on the `count` enumerator, three
`-Wmissing-field-initializers` on value-initialised aggregates and one unused
`this` capture in `game_commands.cpp:310`. None is a defect.

Not checked: the probes under `scripts/acceptance/` and the engine, and
`x64-release`'s preprocessing (the Debug database was used, so the developer
console was analysed too).

### Controls help against the default bindings (`HYG#102`)

**Done 2026-11-12.** The default controls were written three times: the code
(`PadProfile` and `InputBindings` in `game/input/input_bindings.h`, read by
`default_action_bindings`), the README's [Controls](../README.md#controls)
table and the table in [HOW-TO-PLAY.txt](HOW-TO-PLAY.txt), which ships in the
ZIP. Packaging checks only that HOW-TO-PLAY is present and matches its source's
hash (`cmake/check_runtime_staging.cmake`, `scripts/check-release-package.ps1`),
so a changed default would have shipped stale help.

The default-group acceptance case `controls_help`
(`scripts/acceptance/controls_help.cpp`, declared in
`scripts/acceptance/cases.psd1` with the repository as its argument) now ties
them together. It reads `default_action_bindings()` for the keyboard and mouse
(which includes the fixed Escape pause and Down drop) and the default
`PadProfile` for the pad, names each control with the game's own tokens
(`labrador::key_name`, `desktop_control_name`, `pad_control_name`), and
requires one of that token's help spellings ("left trigger" or "LT", "Escape"
or "Esc", "Left mouse button" or "Left click") as a whole word in the right
column of the action's row in both tables. Move and Drop on the pad are stick
readings, not bindings: the case requires "left stick" there and fails if
either ever gains a pad binding. Rows are found by their label's first word
(Move, Jump, Shoot, Sub, Drop, Pause) and cells by the Gamepad and Keyboard
headers, so rewording a cell's prose or the rows' order does not break it. A
default control with no help spelling in the case, or a new pad or keyboard
action, fails until the case and the tables are given it.

The case also proves it can fail: for every expected control it swaps that
control's spellings in its cell for another key and requires the matching
failure, and it requires a copy of HOW-TO-PLAY whose Jump row says Enter for
Space to fail. On 2026-11-12 it passed in x64-debug and x64-release, and a
README naming the right mouse button for Shoot failed it with the stale cell
named.

### Every script in the scripts index (`HYG#103`)

**Done** (2026-11-12). AGENTS.md says [scripts/README.md](../scripts/README.md)
indexes the scripts and must be kept true; until this row nothing checked it.
On 2026-11-12 `release-package-path.ps1`, dot-sourced by `build.ps1`,
`sandbox-release.ps1`, `check-release-package.ps1` and
[releasing.md](releasing.md), was the one tracked top-level entry under
`scripts/` the index did not name; its row was added the same day.

[scripts/ci/test_scripts_index.py](../scripts/ci/test_scripts_index.py), run by
the lint job's existing `unittest discover -s scripts/ci`, lists the tracked
top-level files and folders under `scripts/` with `git ls-files` and requires
each to be the first path component of a relative link in the index
(`[ci/](ci/)` and `[studies/](studies/README.md)` both name their folder). A
name in prose or a link that leaves `scripts/` does not count; the index names
itself. It reads whatever is tracked, so a new script fails it until it has a
row. Planting an untracked-then-intent-added `scripts/planted.ps1` failed the
test with `scripts/README.md does not link: planted.ps1`; removing it passed.

## Hygiene review (2026-11-05)

Moved to [Code hygiene closed records](records/code-hygiene-record.md#hygiene-review-2026-11-05).

## Architecture review (2026-10-30)

Moved to [Code hygiene closed records](records/code-hygiene-record.md#architecture-review-2026-10-30).

## Project review (2026-11-10)

These entries are not part of the architecture review above. They record the
outcomes of rows from the 2026-11-10 project review, whose findings are frozen
in [the review](review/2026-11-10-project-review.md) and are not edited there.
Each entry links its section of that record.

### Projectile target answers asked once (`REV#6`)

**Done 2026-11-10.** From the 2026-11-10 project review
([record](review/2026-11-10-project-review.md#small-per-frame-waste-on-the-match-hot-path-rev6)),
which scoped the fix to caching two per-level answers. No player-visible
effect. No gain is claimed: the performance captures were waived (`POL#25`),
so the saving is unmeasured, and the record itself calls the cost negligible at
20 to 41 collision objects an arena.

[LevelStructures](../game/objects/level/level_structures.h) now asks its projectile
targets two questions once, in `admit()`, and keeps the answers as a
[ProjectileTargetFlags](../game/objects/projectiles/projectile_target_flags.h): whether any
target is a `Structure` with a `mover()`, and whether any is tagged
`structure_fixed_slab`. `Level` passes them with the target list to
`Player::update_weapon_and_get_projectiles`,
`Projectile::resolve_launch_obstruction` and
`Projectile::resolve_movement_contacts`. Before, `Projectile::resolve_travel`
ran an `any_of` with a `Collider::of` cast over every target for each swept
shot each tick, and `resolve_sweep` an `any_of` over every target's tag for
each travel and each launch
([projectile_contacts.cpp](../game/objects/projectiles/projectile_contacts.cpp)). The two
predicates moved verbatim into `ProjectileTargetFlags::any_mover` and
`any_fixed_slab`. The flags are an optional, defaulted argument: a caller that
passes none, which is every probe, gets the scan where it always ran, with the
same casts and the same throw on a non-`Collider`. The one-target
`resolve_sweep` calls inside the translating and slab sweeps pass none either,
because one target's answer is not the list's.

`admit()` also keeps the `Structure*` of each target, and
`Level::refresh_views` walks that list to set the miniature mode instead of
casting every target on each of its up to four calls a frame. The order is the
same and `set_miniature` is a plain setter. `Collider::of` and the role lookup
are unchanged, as is every hierarchy; the lookups are asked once instead of
repeatedly.

The answers cannot go stale because the list cannot change. It is filled only
in `admit()`, which `Level::build_opening_frame` calls once at the end of the
constructor. After that the only collision objects `Level` adds to its scene
are projectiles (`update_players`, `burst_projectiles`, `admit_projectile`),
which are never targets; the idle drips and the Debug station labels are not
collision objects; and no game code removes a scene object. A planted
sprinkler or paint wall is a `ProjectilePlanted`, passed to the sweep as
Level's per-tick breakables list (`Level::breakables_`), never a projectile
target, so a sub appearing or breaking does not touch the list. A replay or
restart builds a new `Level` and admits again. Both answers are fixed per
object: `mover()` is decided by class and a structure's tag by
its constructor argument. So there is no invalidation hook, and none should be
added. `check_projectiles()` enforces it in Debug after every scene tick: once
the targets are admitted they must be the scene's non-projectile collision
objects in scene order, and the kept flags must equal a fresh scan, or it
throws `std::logic_error`. It found no disagreement.

The per-tick vectors the record lists are left alone, each for a reason.
`was_dead` and `by_participant` in `Level` hold at most four elements, reuse
would need new members, and `by_participant` is handed to the bot driver and
the seat filter. `take_rumble_events`, the round tape's per-step seat copy and
`MatchBotDriver`'s obstacle, support and ramp copies are returned or stored
values, so reusing a buffer would change an interface; the tape's copy is the
tape. None is obviously behaviour-neutral under bit-exact replays, which is
the record's own objection.

Both presets build under `/W4 /WX`. The full default acceptance list passed in
Release (80 cases) and in Debug (81, with the slow cases and the guard
running on every tick), including `moving_structure`'s replay checks,
`instant_replay`, `sub_weapons` and `debug_console`'s record and play, with no
pinned number edited. The Release `Quick` opt-in cases passed (12 cases), among
them the bot trials' replay fingerprints, and the opt-in cases compile in both
presets (16 each). Not run: `check-startup.ps1`, the painter and any performance
capture.

### Mutation probe for the save and user-stage readers (`REV#62`)

**Done 2026-11-10; one behaviour change, the level format's nesting limit.**
From the 2026-11-10 project review
([record](review/2026-11-10-project-review.md#no-mutation-probe-for-outside-file-readers-rev62)):
the two readers that take files from outside the build had only hand-written
negative fixtures.

[reader_mutations.cpp](../scripts/acceptance/reader_mutations.cpp) is a new
opt-in case, declared `Quick`, so every pull request and the nightly run it
in Release; CI only compiles it in Debug. It mutates each of the thirteen staged
levels 64 times and each of three saves 200 times (832 and 600 mutants;
iteration 0 of each source is the source itself and must load). The saves are
the defaults a first run writes, a save populated through `Save`'s own
setters (a profile, a remembered match, a record, display settings) and the
flat version-0 layout. The generator is a SplitMix64 in the probe with the
constant seed `0x5245563632`; a mutant depends on its source index and
iteration alone, so a failure names both and can be rebuilt. No clock,
`rand()` or `<random>` distribution is used to make a mutant.

Six operators, chosen by the generator:

- one to four bit flips or byte overwrites;
- truncation at any offset, zero included;
- one number token replaced from a fixed table: the edges of `int` and
  `float`, values on each side of every `level_format::limit`, exponents that
  overflow and underflow, spellings JSON does not allow (`NaN`, `Infinity`,
  `0x10`, `01`, `--1`) and values of another type;
- one member removed;
- one member's name repeated in its object, with its own value or another
  member's, placed first or last;
- one number, or a new root member nothing reads, wrapped in nested arrays or
  objects: for a level 1 to 64 deep or, as often, 64, 65, 100, 1,000, 10,000
  or 100,000 deep; for a save 1 to 64 deep.

A level mutant is written as the one file of a private stage folder and read
by `load_user_stages` against the manifest's catalog. The scan must not
throw, must answer once, and must either list the stage or return one refusal
line naming the file and a reason; the shipped list must be unchanged
afterwards. A save mutant replaces the private save and is read by
`Save::load_save_file`, which must not throw. What was loaded must then pass
its first readers (`checked_play_settings`, `InputBindings::validate`,
`PlayerProfiles::validate`, `LastMatchSetup::restore` against the shipped
list), and, unless the file was set aside as unreadable, `save_to_file` must
write it back as a file the reader takes whole. Each sweep must both load and
refuse at least one mutant, so a harness that refuses everything cannot pass.
Counts by operator are printed and not pinned: they move with every level
edit.

Everything is under one `acceptance::IsolatedSave` root in `%TEMP%`: the save,
the stage folder and the captured stderr. The player's save and stage folder
are never opened. A failed check copies the mutant beside the probe as
`reader_mutations-failed-<kind>-<source>-<iteration>.json`.

Hangs and crashes: a watchdog thread in the probe fails the case when one
mutant takes over 120 seconds, naming it; the runner's deadline
(`-RunTimeoutSeconds`) is only the backstop. The probe turns off the fault,
abort and Debug CRT assertion dialogs, none of which a probe or the runner
suppressed before, and an unhandled-exception filter names the mutant in hand.
Both paths were exercised with temporary edits that are not committed. Before
the level fix, deep nesting ended the run with
`FAIL reader mutations: crashed on level source 0, iteration 3` and exit code
`0xC00000FD`; with the save's bound lifted it ended with `crashed on save
source 0, iteration 13` and the same code; and with the deadline set to zero
it ended with `the per-mutant deadline passed on level source 0, iteration
14`. The runner reported the case failed each time.

One defect was found, by the first deep mutant. A level nested a few thousand
arrays deep overflowed the stack inside the reader and ended the process:
at startup for a shipped level, at startup or on opening Stage Select for a
file in the user stage folder. `LevelLoadedInfo` parses the file twice (the
engine's `parse_json`, then rapidjson again for the content hash) and walks
it once (`StageSemanticHash::append`), and all three recurse. The fix is a
limit in the level format, [`level_format::limit::max_nesting`](level-format.md#limits),
64 against a shipped maximum of 5, checked on the file's text before the
first parse (`check_nesting`). The level editor applies it at open, before its
own parse, which is the same recursive rapidjson parser (not driven to an
overflow here). Two files 100,000 deep, one of
arrays and one of objects, are named regression inputs that the probe runs
before its sweep. `user_stages` and the editor's document acceptance cover
the limit, the step past it and a deep file.

The save had the same overflow and it was not fixed here: `Save` reads
through the engine's `read_json_file`, whose parse was recursive at the pin of
the time, and no game code runs first. Engine master already parsed
iteratively, so this was ledger
[report 36](records/engine-reports-closed.md#36-json-parsing-recurses-once-per-nesting-level--8362e2d-spent-2026-11-13),
answered before it was drafted. It was spent at the 2026-11-13 pin bump
(`ENG#36`): the probe's `save_max_nesting` bound of 64 is gone, a save takes
the level's deep depths, and each loads or is refused without a crash.

Nothing else failed. No mutant made either reader throw past its contract,
hold a loaded value its first reader refused, or write a save it could not
read back.

Limits of the case: it tests the readers. No `Level` is built or stepped from
an accepted mutant beyond what `validate_stage_objects` builds, so a number
that loads and then misbehaves in play is not found here. The replay codec is
Debug-only and out of scope. The counts are a fixed sample: 64 mutants of a
35 KB level touch a small part of it. Because the inputs are the shipped
levels, a later level edit changes every mutant of that level and can surface
a reader defect in an unrelated pull request; that is the case working.

Both presets build under `/W4 /WX`. `reader_mutations` passed in Release
(12 and 21 seconds over two runs, with identical logs) and in Debug
(16 seconds) on MattPC; the spread is disk time, mostly the save's
replacing writes. The default acceptance list passed in Release (80 cases)
and in Debug with `-SkipSlowDebug` (77), the Release `Quick` opt-in cases
passed (13, this one among them), the opt-in cases compile in both presets
(17 each), `check-acceptance-selection.ps1` passed under Windows PowerShell
5.1, and `check-level-editor.ps1` passed in both presets. Not run: Debug's
four slow cases, `check-startup.ps1`, the painter and the nightly's `-OptIn`
run.

### Sanitizer and static analysis presets (`REV#61`)

**Presets, runner support and nightly legs landed 2026-11-10, and both hosted
legs passed on the pull request's nightly trial the same day.** From the 2026-11-10 project review
([record](review/2026-11-10-project-review.md#no-sanitizer-or-static-analysis-leg-rev61)):
nothing outside `external/` ran AddressSanitizer or `/analyze`.

Two configure and build presets were added to `CMakePresets.json`. Neither
changes a CMake file or anything under `external/`.

- `x64-asan` is RelWithDebInfo with `/fsanitize=address` and
  `/D_DISABLE_OPTIONAL_ANNOTATION`. Debug cannot be used: its `/RTC1` is
  refused alongside the sanitizer. RelWithDebInfo already writes debug
  information, so reports are symbolised and warning C5072 (ASan without debug
  information) cannot fire under the engine's `/WX`; `_DEBUG` is off, so class
  layouts and the case list are Release's. It is not Release, so
  `cmake/release_package.cmake` refuses to package it. Its linker flags turn
  incremental linking off, which the sanitizer does not support.
  `/D_DISABLE_OPTIONAL_ANNOTATION` works around an MSVC 19.52 `/O2`
  speculative-load bug (`microsoft/STL#6291`) where reading a guarded
  `std::optional<Entry>` triggers a false-positive `use-after-poison` on
  disengaged storage (first hit on hosted `windows-2025-vs2026` at
  `scripts/probes/level_editor_dpi/ramp_hit_checks.h:60`). `std::vector` and
  `std::string` container-overflow annotations remain active.
- `x64-analyze` is Debug, so the developer console is analysed too, with
  `/analyze /analyze:WX- /analyze:external-`. `/analyze:WX-` keeps analysis
  warnings as warnings under `/WX`; the build completes whatever they say.

The flags are in each preset's `CMAKE_CXX_FLAGS`, which therefore restates
CMake's own defaults (`/DWIN32 /D_WINDOWS /EHsc`). That reaches every target,
the engine's included, without touching `labrador_settings`, and it does not
reach `rc.exe` as a directory compile option would.

vcpkg uses an overlay triplet, [`x64-windows-asan`](../cmake/triplets/x64-windows-asan.cmake),
which is stock `x64-windows` except that lodepng is compiled with
`/fsanitize=address` (and, for C++, `/D_DISABLE_OPTIONAL_ANNOTATION` to match
the preset). `SDL3` (`SDL3.dll`) is a DLL, so only its import
library is linked and it keeps the stock flags; `stb` is header-only and
compiles directly with the preset flags. `lodepng`, which came in with
the engine's PNG loader at the 2026-11-13 pin bump, is the static library, so its
objects join the link. On the stock triplet the 2026-11-13 scheduled night
failed with LNK2038 (`annotate_string`, `annotate_vector` and `annotate_optional`
`0` against `1`). Building it with the matching flags keeps the STL's container
annotations in agreement across the link (`annotate_optional=0`, with
`annotate_string=1` and `annotate_vector=1`) without `_DISABLE_VECTOR_ANNOTATION`,
so container-overflow checks stay on. A new static vcpkg port joins the triplet's
`PORT` list. The cost is that nothing inside `SDL3.dll` is checked, and that
the asan leg's packages are keyed apart from the other presets'.

`run-acceptance.ps1 -Preset x64-asan` runs Release's default list. Through
`probe-build.ps1` the probes compile with `/fsanitize=address /Z7` (and
`/D_DISABLE_OPTIONAL_ANNOTATION` when the configured `x64-asan` cache carries
it; `/Z7` so parallel compiles share no `.pdb`), and the runner puts the configured
compiler's folder on the probes' `PATH`, because the runtime DLL
(`clang_rt.asan_dynamic-x86_64.dll`) ships beside `cl.exe` and must be that
toolset's; the preflight refuses a build configured without the flag or a
toolset without the DLL. The two existing presets are unchanged: a Release
`ammo.rsp` is identical before and after. `check-level-editor.ps1` takes
`x64-asan` too since [`HYG#99`](#the-game-editor-and-opt-in-cases-under-addresssanitizer-hyg99);
the other check scripts still take only the two original presets.

From an x64 Developer shell:

```
cmake --preset x64-asan
cmake --build --preset x64-asan
scripts/run-acceptance.ps1 -Preset x64-asan -SkipBuild -Parallel 4
scripts/report-analyze.ps1
```

`report-analyze.ps1` configures `x64-analyze`, rebuilds it from clean (only a
compile reports) and writes `build.log`, `analyze-warnings.log` and
`analyze-summary.json` under `out/validation/analyze`: the distinct C6xxx,
C26xxx and C28xxx lines, counted by code for this repository and for
`external/labrador`. It exits non-zero only when the configure or build fails.

What the local run found, on MattPC with MSVC 14.51 (2026-11-10):

- The preset built with no compiler or linker warning. All 80 default cases
  passed under AddressSanitizer with `-Parallel 4`, in 762 seconds against
  124 for an earlier Release run at the same setting, and no log holds a
  sanitizer report. The long cases were
  `crossfeed` (741 seconds), `press_tower` (401) and `menu_text` (279). No
  case was excluded and no defect was found.
- The leg can fail: a throwaway probe compiled with a generated response
  file's flags, reading one byte past a 16-byte heap block, exited 1 with
  `ERROR: AddressSanitizer: heap-buffer-overflow` and a symbolised stack. It
  is not committed.
- `/analyze` completed and reported 13 distinct warnings. Eleven are this
  repository's: eight C6262 (a function with a stack frame of 17 to 87 KiB, half
  of them about 64 KiB; four in `game/` outside the console, three in
  `editor/`, one in `game/debug/`), C6011 at `game/debug/tune/tune_target.cpp:103`, C6387 at
  `editor/window_dpi.cpp:13` and C28251 on the editor's `wWinMain`. Two are
  the engine's: C6262 in `engine/assets/json.cpp` and C28020 in
  `engine/audio/xwb_file.cpp`. The verdicts are below.

`nightly.yml` gained two legs. `asan` builds the preset and runs the default
cases; a failure joins the `Nightly sweep failed` issue like any other leg.
`analyze` runs the report with `continue-on-error`, uploads its logs and
cannot fail the night. Neither is part of `gate`.

Not checked:

- `pwsh`. The two selection checkers and the runner ran under Windows
  PowerShell 5.1 only.
- The game itself. `ColourWars.exe` from `x64-asan` was built and not
  started, and the opt-in cases, the painter, startup and the editor checks
  were not run under the sanitizer. Startup, the opt-in cases and the editor
  checks have since run, with no finding
  ([`HYG#99`](#the-game-editor-and-opt-in-cases-under-the-sanitizer-2026-11-12));
  the painter has not.
- Leaks. MSVC's AddressSanitizer has no leak detection. The Debug case
  `level_heap` now checks repeated `Level` builds with the debug CRT heap
  ([`HYG#100`](#a-heap-leak-check-over-repeated-level-builds-hyg100)).
- clang-tidy was not attempted. It ran on 2026-11-12 under
  [`HYG#101`](#one-clang-tidy-defect-pass-hyg101) and found no defect.

#### The game, editor and opt-in cases under the sanitizer (2026-11-12)

- **Startup.** `check-startup.ps1 -Executable` on the preset's game, from a
  Developer shell (the compiler's folder, which holds
  `clang_rt.asan_dynamic-x86_64.dll`, is on its `PATH`), passed twice: with
  `-RequireAudio`, and with `-Locale qps-ploc -UserStageFixture`. Its stderr
  held only the expected refusal of the broken user stage. A sanitizer report
  goes to stderr and ends the process, which the script fails on.
- **Opt-in cases.** `run-acceptance.ps1 -Preset x64-asan -OptIn -Parallel 4`
  ran the 15 runnable opt-in cases (the two `NeedsTrial` cases are left out,
  as in every preset). 14 passed with no sanitizer report; `bot_scan_cost` was
  the longest at 859 seconds. `bot_team_trials` reached the runner's
  3,600-second deadline four arenas into five, with no report. Rerun alone
  with `-RunTimeoutSeconds 14400`, it passed in 7,070 seconds with no report,
  so all 15 have passed under the sanitizer. Its one-hour default deadline
  does not fit this case under the sanitizer on a loaded machine.
- **Editor.** `check-level-editor.ps1` now takes `-Preset x64-asan`: the
  preset's `CMAKE_CXX_FLAGS` reach the editor and its acceptance targets, so
  the script checks for `/fsanitize=address` and the RelWithDebInfo build type
  as `probe-build.ps1` does, and puts the compiler's folder on `PATH` for the
  checks it starts. The whole check passed under the sanitizer, as did
  `x64-debug` after the change.

Not run under the sanitizer: the painter, which `HYG#99` did not take up,
`check-stage-registration.ps1` and `check-failure-reporting.ps1`
(still `x64-debug` and `x64-release` only), and the game past its title
screen: `x64-asan` is not Debug, so it takes no launch arguments, and driving
a match needs the foreground. The nightly `asan` leg runs the default cases, `reader_mutations`, and
`check-level-editor.ps1 -Preset x64-asan`; adding the full `-OptIn` list
would add over an hour for `bot_team_trials` alone.

#### The `/analyze` verdicts (2026-11-10)

Each of the eleven was read against its code. Two were fixed, nine stand, and
none was a defect that could be reached. The rerun reports 11 distinct
warnings: nine here (eight C6262 and C6011) and the same two in the engine. No
suppression was added, so the nine stay in the report, and a number other than
nine on a later run is the thing to read.

Fixed, both in `editor/` and neither changing what the editor does:

- **C28251, `editor/main.cpp`.** `wWinMain` now carries the annotations of the
  SDK's declaration (`_In_`, `_In_opt_`, `_In_`, `_In_`), as the game's does.
- **C6387, `editor/window_dpi.cpp`.** `user_function` passed
  `GetModuleHandleW(L"user32.dll")` straight to `GetProcAddress`, whose module
  parameter may not be null. It now returns no function when the module is
  missing, which both callers already treat as a Windows without that
  function. The editor imports `user32.dll`, so the branch is not expected to
  run.

The eight C6262 frames stand. No stack size is set anywhere: the executables
link with the default 1 MiB reserve, and the engine's pool
(`CreateThreadpool`) sets none, so its workers get the same. None of the eight
functions is recursive or is called from a recursion, and the largest is 9% of
that reserve.

| Frame | Bytes | What fills it | Where it runs |
|---|---|---|---|
| `Presentation::Validation::validate_results_contributions` | 89,384 | 1,001 cached percentage suffixes, each a string and six glyph pointers (the Debug layout; Release's string is smaller) | the main thread: startup, and Debug `reload` and `tune` |
| `LevelDocument::load` (`editor/level_document.cpp`) | 66,008 | a 64 KiB read chunk | the editor's main thread; the parse it then calls nests at most 64 deep, which `check_nesting` enforces first |
| `read_stage_snapshot` (`game/objects/level/level_loaded_info.cpp`) | 65,856 | a 64 KiB read chunk | the main thread, at startup and on a user-stage rescan; a leaf that returns before any parse |
| `Editor::choose_file`, `Editor::choose_user_stage` | 65,780 and 65,784 | the 32,768-character path buffer a file dialog needs for a long path | the editor's main thread, from a menu command |
| `MovementFeedback::draw_puff` | 40,000 | 1,225 spans, the fixed bound its comment derives | a draw, on the main thread or a pool worker |
| `wWinMain` (`game/main.cpp`) | 34,964 | the save, tuning, presentation and the other objects that must outlive `Application` | the bottom frame of the main thread, once |
| `DebugPerf::reset` | 17,456 | the temporary `DebugPerf` it assigns from | the main thread, on a console command; Debug only |

Moving any of these to the heap would add an allocation (in `draw_puff`, one a
frame for each puff) to guard a stack that is not near its limit.

- **C6011, `game/debug/tune/tune_target.cpp:103`, stands as a false positive.**
  The analysis follows `context` as null from the locale lookup at line 87 into
  the branch at line 99, but that branch is `can_check_resources(context)`,
  which returns false for a null `context`. The analysis does not look inside
  that function. `TuningTarget::validate` has the same shape and no warning,
  only because nothing earlier in it tests the pointer. Restating the null test
  at the call would be code written for the tool.

The two engine warnings are not reported to Labrador from here. Both were read
and neither is a defect:

- C6262 in `read_json_file` is the same 64 KiB read chunk on a 1 MiB stack.
  Unlike `read_stage_snapshot` it parses in the same frame, so the chunk sits
  beneath rapidjson's parse, which is recursive at the pinned revision and
  bounded by nothing. The chunk costs 6% of the reserve and does not decide
  whether a deeply nested file overflows: that is the save's overflow recorded
  under [`REV#62`](#mutation-probe-for-the-save-and-user-stage-readers-rev62), ledger
  [report 36](records/engine-reports-closed.md#36-json-parsing-recurses-once-per-nesting-level--8362e2d-spent-2026-11-13),
  already answered on engine master and not a new report.
- C28020 at `xwb_file.cpp:208` indexes the 16-entry `adaptation` table with
  `nibble`, which is `byte >> 4` or `byte & 0x0F` of an `unsigned char` and so
  0 to 15. The analysis does not carry that range through the conditional.

They are Labrador's to silence or leave, and its own build would show them
under the same flag.

Checked after the two edits: `x64-debug` and `x64-release` build,
`check-level-editor.ps1` passes in both, and the report was rerun from clean.
No file under `game/` changed, so no acceptance case was rerun.

The hosted legs ran on pull request 74's nightly trial (run 42753835866,
2026-11-10), which closed the row. `asan` passed in 34 minutes on the hosted
runner (`PASS acceptance (x64-asan)`), so the image carries the sanitizer
component and the leg fits its timeout. `analyze` passed in 5 minutes and
reported the same eleven warnings as the local run: nine here (C6262 x8,
C6011 x1) and two in the engine.

## Scope and working rules

File length identifies candidates to inspect, not a maximum or a reason to cut
a cohesive implementation. Preserve the game's inheritance, public signatures,
names, layouts and behavior. Engine and vendored code are outside this pass.
Keep historical review documents as written.

For a split, move whole definitions and their private helpers together wherever
possible. Preserve evaluation, callback, RNG, diagnostic and floating-point
operation order. Do not combine a split with bug fixes, renaming, broad
formatting, a new abstraction model or gameplay changes. An extraction that
needs new private parameters must say so; it is not a literal source move.

Register new game translation units in [game/CMakeLists.txt](../game/CMakeLists.txt),
with the existing PCH, include and warning conventions. The
[acceptance runner](../scripts/run-acceptance.ps1) already compiles a case's
same-named folder of `.cpp` files. Header-based visual/document fixtures have
their own inclusion context; preserve it or wire an explicit replacement.

Review the moved definition bodies and narrow build/include changes, then build
Debug and Release and run the existing checks named in each scope. Do not add
tests that merely mirror a move. Comment-only work needs caller/implementation
review and a comment-only diff, not a new runtime test suite. Keep structural
changes and behavioral defects in separate commits when implementation lands.

## Long-file audit (2026-11-05)

Moved to [Code hygiene closed records](records/code-hygiene-record.md#long-file-audit-2026-11-05).

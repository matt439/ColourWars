# Reports to file against Labrador

> The running list of API complaints this client owes the engine. Each one is a
> case where the game wanted something ordinary and the API forced a bad
> answer, and each carries an **exhibit**: the workaround that is in this
> repository, in a file you can open, written because the engine offered
> nothing better.
>
> **Two are live (27 and 39).** Report 27 was filed 2026-11-05 as
> [labrador#122](https://github.com/matt439/Labrador/issues/122), with 26 as its
> rider. Labrador issues `#122`–`#125` (covering 26, 27, 30, 33 and 34) were
> closed `answered` on 2026-12-13; 27's throwing-transport rumble fixture still
> lacks an exception-injection equivalent and remains tracked under `ENG#27`.
> **26 is closed** on the engine's declined Registry rider. **39** is an unfiled
> draft from the 2026-11-13 pin bump. On 2026-11-13 the author moved **35** to the
> [parked list](../records/engine-reports-closed.md#what-is-deliberately-not-here), to ride with the next audio
> report, and withdrew **37**; the bump that day spent **36**, and `PIN#2`
> parked **38** beside 35.
> **Thirty-five are closed** (1–26, 28–34, 36 and 37) and kept below as outcomes
> each — what was asked, what the engine answered (shipped, document only,
> declined or waiting on evidence), and what this repository spent the answer
> on, if anything. A report is closed when it is answered, whether or not the
> answer was the one asked for, or when this repository withdraws it with a
> reason, as it did 29 and 37.
>
> They are drafted here rather than in the submodule on purpose. AGENTS.md puts
> engine *changes* in the Labrador repository; a report is a thing this client
> owes it, and this is the client.

**Audited 2026-08-15 against `6b5c0bd`.** What that removed and what it turned
up is at the bottom, under [What the audit changed](../records/engine-reports-closed.md#what-the-audit-changed).
Reports 7 and 8 were filed off the audited file and answered the same day, in
`343433c` and `f94ac81`.

**Re-checked 2026-08-27 against `c8176ef`.** Sixty-five commits, and they
closed nothing here — see
[What the 2026-08-27 bump changed](../records/engine-reports-closed.md#what-the-2026-08-27-bump-changed) at the
bottom. Report 6's citations moved again, because the audio seam landed
underneath them, and are corrected below.

**Re-checked 2026-09-17 against the then-current pin `984cf13`.** Twenty-nine
commits, and again nothing closed — but one of them reached this repository's
loading order and had to be finished here. See
[What the 2026-09-17 bump changed](../records/engine-reports-closed.md#what-the-2026-09-17-bump-changed).

**Re-checked 2026-09-26 against `d356841`.** This pin adds only the UTF-8
file-loading fix to the prior pin. Executable/content paths, JSON, binary
assets and XAudio2 wave banks now preserve Unicode at filesystem boundaries;
ColourWars applies the same convention to profile saves. No audio-bus report
closed. Report 6 now records the existing client mixing exhibit instead of
claiming it has not been written.

**Moved 2026-09-26 to `4cefb68`**, upstream master that day, and re-read under
[What the 2026-09-26 bump changed](../records/engine-reports-closed.md#what-the-2026-09-26-bump-changed). Nothing
closed.

**Re-checked 2026-10-14 against `52e809a`** (`v0.1.0` and three documentation
commits), seventy-five commits on. Every live report was read against master and
every exhibit against this tree: nothing closed, a dozen citations had drifted
and are corrected below, and the camera entry under
[What is deliberately not here](../records/engine-reports-closed.md#what-is-deliberately-not-here) turned out to have
been answered by this repository. See
[What the 2026-10-14 bump changed](../records/engine-reports-closed.md#what-the-2026-10-14-bump-changed).

**Packaging draft added 2026-10-15 against published master `52e809a`.**
`git ls-remote origin refs/heads/master` in the engine confirmed that revision;
its CMake files still have no install/export rules or content-staging helper.
[Report 15](../records/engine-reports-closed.md#15-runtime-packaging-and-content-staging-are-repeated-in-the-client--document-only-48fb236)
updates gap-audit F8 against the release machinery this game has since built.
The engine's PI-09/PI-10 already reserve filing and a decision; PI-11 is a
conditional implementation story, not an implemented answer.

**Moved 2026-10-22 to upstream master `0c15f34`.** Two commits: the engine's
agent brief became `AGENTS.md` imported by `CLAUDE.md`, plus website
explorations. Under `engine/` only a comment in `engine/CMakeLists.txt`
changed, so nothing closed and no citation here moved; both presets, consumer
acceptance and the startup check pass on the new pin.

**Moved 2026-10-22 to upstream master `19cf650`**, in `6a5d83c`. Fifteen
commits, and they answered every live report, 6 and 9-22: each has a recorded
decision and all fifteen are now [closed](#closed). One source break, from
report 13's answer. See
[What the 2026-10-22 bump changed](../records/engine-reports-closed.md#what-the-2026-10-22-bump-changed).

**Moved 2026-10-25 to upstream master `1e60fb2`** (`v0.2.0`). Fifteen commits,
and one of them, `814f2ee`, answered report 24 the day it was drafted, without
it being filed. See
[What the 2026-10-25 bump changed](../records/engine-reports-closed.md#what-the-2026-10-25-bump-changed).

**Re-checked 2026-10-29 against upstream master `b96bad6`**, fetched that day;
the pin stays at `1e60fb2` (`v0.2.0`), 182 commits behind. `42bc478` answers
report 23 and `cadc962` answers report 25, both on 2026-10-27, and neither is
in `v0.2.0`. Labrador's `docs/review/colourwars-reports/README.md` ("Filing
recheck, 2026-10-27") records both as answered without a public issue, which
closes its `PI-09` filing queue. Neither report needs filing. Their workarounds
are deleted at the first minor tag that carries the answers, under the pin
policy in AGENTS.md. Report 26 is unanswered on master (`3a14f11` only
rewrote `Registry`'s comments). Master also has source breaks and a manifest
rule that will stop this game at that bump; they are scoped under
[Preparing the next bump (2026-10-29)](../records/engine-reports-closed.md#preparing-the-next-bump-2026-10-29).

**Decided 2026-11-03, against upstream master `aa8f5a2`** (2026-11-01), twelve
commits past `47be5a3` and still no tag since `v0.2.0`. None of the twelve
touches `registry.h`, `engine/collision` or the render backends' device
creation, and none changes behaviour in `engine/scene` or `engine/input`:
`ff24323` drops a no-op `using namespace labrador;` from `scene.cpp` and the
input sources, and `2f1d4b7` corrects comments, `gamepad_reader.h` among
them. On the author's 2026-11-03 decision, which accepted every
recommendation put to it, 27, 30 and 33 are to be filed, 26 rides with 27, 28 is
fixed in Labrador rather than filed, and 29 is withdrawn. Each report below
records its call and what would reopen it.

**Moved 2026-11-03 to `v0.3.0`** (`0f4f503`), the tag's day, 243 commits past
`v0.2.0`. It carries the answers to 23, 25, 31 and 32. 23 and 32 were spent at
the bump, 31 and 25 on 2026-11-05. 28's engine fix
did not ship.
See [What the 2026-11-03 bump changed](../records/engine-reports-closed.md#what-the-2026-11-03-bump-changed).

**Moved 2026-11-04 to upstream master `e7fc50e`** (`v0.3.0` plus nine commits),
in `59c630e`, to carry labrador#106's `Renderer::set_vsync` and
`ApplicationOptions::vsync` (`843ba27`) for the
[`GAP#L9` Vsync setting](../records/feature-roadmap-record.md#vsync-setting-gapl9). The pin
goes back to a tag at the next release that carries them. `e7fc50e` only passes
the present interval through the D3D12 descriptor probe's macro in `bench/`, so
it is part of that change, not a separate answer. `c06ccf3` is OCA-45's
headless test of the minimal sample's pad-slot choice, and the other six are
documentation. Outside `engine/app` and `engine/render` the nine change no
engine source: `engine/input`, `engine/collision` and `engine/scene` are
untouched, and no backend's device-creation refusal text changed. No report
closed. All nine are in master `11292fa`, where the 2026-11-05 rechecks below
find 26, 27, 30, 33 and 34 still unanswered; 28 has no recheck there and
stands as the 2026-11-03 bump left it.

**Filed 2026-11-05, against upstream master `6189072`** (confirmed with
`ls-remote`; its eight commits since `11292fa` change only `CHANGES.md`). The
author accepted every open decision that day: 27 (with 26 as a rider), 30 and
33 went through the Engine request form and 34 through the Bug form, each
rewritten to the publication gate below with synthetic code and engine paths
only. Labrador had no earlier issue, so none duplicates another. 28 was closed
as declined, with `game/carried/` as the migration.

**Re-checked 2026-11-12 against upstream master `3fe88f64`** (confirmed with
`ls-remote`; 95 commits past the pin `e7fc50e`, no tag since `v0.3.0`, and a
green `build and test` push run on 2026-11-10). Labrador issues #122 to #125
are open with no answer, and nothing in the 95 commits answers 26, 27, 30, 33
or 34. Report 38 is drafted against it, the parked list below is amended, and
the next bump's preparation is under
[Preparing the next pin bump (2026-11-12)](../records/engine-reports-closed.md#preparing-the-next-pin-bump-2026-11-12).

**Decided 2026-11-13, against upstream master `1dc8533`** (confirmed with
`ls-remote` and `gh api`; still no tag since `v0.3.0`). The author accepted
every recommendation put to it: 35 is parked to ride with the next audio
report, 37 is withdrawn and [closed](#closed), 38 waits on `PIN#2`, the
mouse-button ask under [What is deliberately not here](../records/engine-reports-closed.md#what-is-deliberately-not-here)
is drafted as a comment on labrador#122 and waits for the author's approval
of its text, and engine `REV#60` leaves the parked list once the game's
`POL#49` first-run read lands. That read landed and the note was drafted
the same day. Labrador#122 had no comments that day. The subsequent engine
release answered the reduced-motion request. [Client follow-up](../records/engine-reports-closed.md#first-run-reduced-motion-preference-pin4).

**Moved 2026-11-13 to upstream master `1dc8533c`**, 129 commits past
`e7fc50e`, still untagged since `v0.3.0`, with a green `build and test` push
run. It carries the answer to 36, which was spent at the bump; issues #122 to
#125 were still open with no comments, and nothing in the 129 commits answers
26, 27, 30, 33 or 34. `PIN#2` parked 38 and the bump drafted 39. See
[What the 2026-11-13 bump changed](../records/engine-reports-closed.md#what-the-2026-11-13-bump-changed).

**Moved 2026-11-17 to `v0.4.0` (`f525bc6c`)**, 105 commits past the previous
pin `d44101a0`. Report 26 closes on the local upstream decision declining
name forgetting; report 27's supported scripted source replaces five reader
fixtures, while the throwing rumble transport retains its link fixture.
Report 30 has an exception type but no backend migration, so its message
match stays; 33, 34's remaining selection change and 39 remain open. These
local decisions do not claim tracker responses or closure. See
[What the 2026-11-17 bump changed](../records/engine-reports-closed.md#what-the-2026-11-17-bump-changed).

**Rechecked 2026-11-20.** The pinned `v0.4.0` is still the latest tag.
Upstream `master` is one documentation commit ahead. The four filed issues
linked above are open with zero comments. The pin already supplies the
reduced-motion query and sample shape outlines. Retire both unfiled asks and
consume the query under [PIN#4](../records/engine-reports-closed.md#first-run-reduced-motion-preference-pin4).
[Release](https://github.com/matt439/Labrador/releases/tag/v0.4.0) ·
[Changes since the tag](https://github.com/matt439/Labrador/compare/v0.4.0...f7b717c42199c1f5098a8c3fccbc17e970f1df67).

**Moved 2026-12-16 to `v0.5.0` (`f2a5429a`)**, from `aceb1307` (`v0.4.0-34`).
Labrador issues `#122`–`#125` were closed `answered` on 2026-12-13. The bump
moves audio and gamepad input from XAudio2/DirectXTK and XInput to SDL3, adds
`stb`, links `labrador_strict_warnings` explicitly, updates packaging/probe/crash
module expectations to `SDL3.dll`, and sets explicit `ApplicationOptions::view_capacity`
and non-`const SoundBank*` where required. See
[What the 2026-12-16 bump changed](../records/engine-reports-closed.md#what-the-2026-12-16-bump-changed).


> Closed historical records were split to [Closed Labrador engine reports](../records/engine-reports-closed.md) (`REV#18`).

## The rule that governs this file

**Check the engine's master before filing, not the pin.** `external/labrador`
is pinned to a revision; the engine is not. Report 1 was drafted against the
pin and described a bug the engine had fixed the day after that pin was taken —
four days before anyone wrote the report down. Every citation below was checked
against `6b5c0bd`, and `6b5c0bd` will not be master for long.

## Publication gate (`ENG#PUBLISH`)

**Disclosure scope approved (2026-10-20):** the author approved minimal
engine-focused reports with reproducible examples. This resolves `ENG#PUBLISH`.
Use Labrador's established [issue-tracker route](../../external/labrador/CONTRIBUTING.md#asking-a-question-or-requesting-a-change),
choosing the bug or engine-request form appropriate to the finding. Labrador's
`PI-09` tracks filing; its older seven-draft count does not supersede the
live ledger below.

Each report should contain only the relevant engine API/behaviour, the checked
upstream-master commit and necessary build conditions, minimal reproduction
steps or a small standalone example, actual and expected results, and a short
description of the client workaround an engine answer would remove. Use
synthetic content where an example needs assets or data. Keep the full private
drafts, unrelated game source, game assets and private captures/data out of the
public report. Requests beyond what the example demonstrates remain proposals
to scope separately.

**None of the approved drafts was ever filed, because none needed to be.**
Thirteen were present at approval; report 21 later added a fourteenth and
report 22 (2026-10-22) a fifteenth. Labrador read all fifteen from this
repository and recorded a decision on each (`cacf112`) before any went through
the issue route, then answered them by `19cf650`, and all fifteen are
[closed](#closed). The 2026-10-21 provenance recheck of fourteen exhibit
sources against `52e809a` (under `out/validation/crossfeed-20261020/`) is
historical with them; every exhibit it covered has been deleted.

**The route is now for future reports**, and report 23 (2026-10-22), found
while spending 16, is the first. Its minimal request and guarded example were
prepared and qualified locally on 2026-10-24. The read-only upstream-master
check at 02:24:30 UTC resolved to the same pin `19cf650`. The current task
forbids filing; separate author authorization and a fresh upstream recheck
are required before using the established route above.
This supporting work does not change TODO's level-first priority.

**2026-10-29:** the route is no longer needed for 23 or 25. Engine master
answered both without a filing (see the 2026-10-29 recheck above), so the
route now applies only to report 26 and to later drafts.

**2026-11-03: filing authorized.** The author authorized 27, 30 and 33 as
Engine requests, with 26 attached to 27 as a rider rather than filed alone.
28 does not go through the route: the author maintains both repositories, so
it is fixed by an engine commit instead of an issue the author would file
against his own engine. 29 is withdrawn. The issues are not posted yet; their
public drafts are written to the rules below, and each still needs the fresh
upstream recheck before it goes.

Before authorized filing, refresh engine master from upstream and recheck the
concrete client exhibit against that revision. Record the checked commit with
the report. A cached `origin/master` ref or local branch is not evidence of
live upstream master. An answered claim is withdrawn with a reason; an
unanswered one is filed only with the details and destination the author has
authorized.

## Why the exhibits matter more than the asks

`PHILOSOPHY.md` declines speculative frameworks, and the engine has been
consistent about it: `gamepad.h` used to say there was no action map because
no client had "a rebinding screen to fill such a table from". When this client
grew one, the engine did not take the exhibit as a reason to build the map; it
re-took the absence on firmer ground, the boundary table that gives bindings to
the game (report 21, [Closed](../records/engine-reports-closed.md#21-digital-action-evaluation-remains-client-code--declined-197aff1)).
That is the right call, and it means a report saying "an engine should have X"
is worth nothing. A report saying "here is the code I wrote because it did not" is worth
something.

So each report leads with the workaround. The evidence for this being the right
shape is the strike rate: **of the seven reports filed with exhibits, six were
implemented the day they were filed.** The seventh needed no filing — the
engine had already fixed it.

The fifteen after those (6, 9-22) were answered without being filed, all in
the 2026-10-22 bump: eight accepted, most of them narrowed (6, 11, 13, 14, 16,
17, 20, 22), one split (12), four document only (9, 10, 15, 18), one waiting on
evidence (19) and one declined (21). Every one had an exhibit, and the
declines and document-only answers were argued against the exhibit, not
against the ask.

Report 6 got its client-side mixing exhibit and was answered before it was
filed ([Closed](../records/engine-reports-closed.md#6-no-audio-bus-master-gain-listener-or-voice-cap--accepted-narrowed-19cf650)).

---

# Live

| # | Report | Exhibit | Status |
|---|---|---|---|
| 27 | Scripted pad input without replacing engine members | [`rumble_adapter.cpp`](../../scripts/acceptance/rumble_adapter.cpp) retains a throwing transport fixture; the other five reader fixtures use the supported source | `v0.4.0`'s `ScriptedGamepadSource` spent 2026-11-17 for snapshots and the Application path; exception injection has no supported equivalent. [#122](https://github.com/matt439/Labrador/issues/122) closed `answered` on 2026-12-13; the fixture remains tracked under `ENG#27` |
| 39 | A float written as `FLT_MAX` does not read back | the [`boundary_factor`](../../scripts/acceptance/gameplay_tuning.cpp) check, moved one float below `FLT_MAX` | the parser is unchanged at `v0.5.0`; drafted, not filed; the author chooses the issue route or an engine fix (`ENG#39`) |

The live client items are listed above. The author waived the startup captures
requested in [report 19](../records/engine-reports-closed.md#19-no-public-later-show-convenience-for-a-hidden-application--needs-more-evidence-cacf112)
on 2026-11-05. The fullscreen workaround the
audit flagged under [What is deliberately not here](../records/engine-reports-closed.md#what-is-deliberately-not-here)
has since been driven and fixed — keyboard support made the Options page
reachable on a machine with no pad.

---

## Owed from the architecture review (2026-10-30)

The [2026-10-30 architecture review](2026-10-30-architecture-review.md#engine-reports-owed)
found six places where the engine's API forced the answer this repository has,
and working its `HYG#49` found a seventh (33).
Each is numbered here so TODO can point at it. All seven were drafted on
2026-10-30 against engine master `47be5a3`, below report 26, each fact-checked
by a second reader. 31 and 32 were answered unfiled and released in `v0.3.0`,
and are [closed](#closed). The author decided
the other five on 2026-11-03: 27, 30 and 33 are to be filed as Engine requests, with
26 as a rider on 27; 28 was to be fixed in Labrador directly, and `v0.3.0`
shipped without the fix, so on 2026-11-05 the author closed it as declined
([Closed](#closed)); 27, 30 and 33 were filed that day as
[labrador#122](https://github.com/matt439/Labrador/issues/122) to
[#124](https://github.com/matt439/Labrador/issues/124); 29 is withdrawn and
[closed](#closed), its client-side change `HYG#52` (done 2026-11-03) in
[code hygiene](../records/code-hygiene-record.md#a-typed-projectile-list-in-level-hyg52).

| # | Report | Exhibit at `96c65373`, with later consumption noted |
|---|---|---|
| 27 | No headless or recording pad backend; a consumer test could substitute `GamepadReader` only by redefining it | historically the `namespace labrador` blocks in `action_bindings.cpp`, `input_bindings.cpp`, `keyboard_jump_capture.cpp`, `painter_visual.cpp`, `rumble_adapter.cpp` and `toggle_fire.cpp`. At `v0.4.0` only [`rumble_adapter.cpp`](../../scripts/acceptance/rumble_adapter.cpp) retains its block, to inject transport exceptions; the other five use `ScriptedGamepadSource`. The pad-coverage "XInput is the only pad reader" entry under [What is deliberately not here](../records/engine-reports-closed.md#what-is-deliberately-not-here) stays |
| 28 | Public types and members removed with an engine-only caller count, against the rule from report 7 as extended by `c369e8b`; the deprecation-release ask is declined by policy | `game/carried/` and the `HYG#25` removed-member list |
| 29 | ~~`Scene` gives no typed access to short-lived objects and no retirement notice~~ withdrawn 2026-11-03, see [Closed](#closed) | the tag test and downcast loops at `game/objects/level/level.cpp:442-452` and `:606-614`; since `HYG#42` (2026-10-30) those loops ask each object for its role, and the downcast they paid is the one cross-cast in [`Collider::of`](../../game/objects/terrain/collider.cpp), which every scene walk and every contact now pays instead |
| 30 | ~~A device-unavailable startup failure can be classified only by its message text~~ answered and consumed, see [Closed](#consume-typed-renderer-refusals-mutable-contacts-and-release-adapter-selection) | `game/fatal_report.cpp:115` and the exact-text checks at `scripts/sandbox/logon.ps1:218` and `:248`; `scripts/check-startup.ps1:225` and `:248` held the same match until 2026-11-04 |
| 31 | ~~`JsonValue` cannot report keys nobody read, so a misspelled optional key is silent~~ answered in `v0.3.0` and spent 2026-11-05, see [Closed](#closed) | the optional `has()` reads in `game/config/tuning.cpp` (`:461`, `:477`, `:484` and others) |
| 32 | ~~Word wrap by measured width is client code; the engine backlog's OCA-77 premise ("no caller in either client wraps by width") is false~~ answered and spent in `v0.3.0`, see [Closed](#closed) | `game/config/text_wrap.h` and its caller `WrappedTextDropShadow` |
| 33 | ~~`CollisionObject::on_contact` hands the other party over `const`, so a response that changes both parties has no route back to the other one~~ answered and consumed, see [Closed](#consume-typed-renderer-refusals-mutable-contacts-and-release-adapter-selection) | [`Projectile::answer_paint_contact`](../../game/objects/projectiles/projectile.h), the one `const_cast` in `game/`: a painted surface's answer reaches the projectile through it, where it used to reach `mutable` flags through a `const` method (`HYG#49`, 2026-10-30) |

## 27. No headless or recording pad backend - **draft with link-seam exhibit**

**Filed 2026-11-05** as [labrador#122](https://github.com/matt439/Labrador/issues/122) (Engine request), checked against master `6189072`, with report 26 as its rider.

**Partly answered and spent at `v0.4.0`, 2026-11-17.** `0696db59` adds
`ScriptedGamepadSource` beside the configured backend in the same engine
library, selected by reader construction or
`ApplicationOptions::scripted_gamepad_source`. The source owns copied
snapshots and bounded input/output records and must outlive its borrowing
reader or Application. `action_bindings`, `input_bindings`,
`keyboard_jump_capture`, `toggle_fire` and the focused painter now use it;
their five reader-member substitutions are gone. The painter publishes its
authored snapshots before each real `Gamepads::poll`, while its ordinary
build keeps the configured reader. Scripted output is explicitly unavailable
where the earlier fixtures always refused it.

`rumble_adapter.cpp` keeps its CPU-only reader fixture to inject exceptions
from both vibration and stop. The supported source can accept/refuse and
record output, but cannot inject those failures; removing the fixture would
remove existing assertions that the game adapter swallows them without
retry. That remaining exhibit keeps report 27 live. The Registry rider is
[closed](../records/engine-reports-closed.md#26-registry-cannot-forget-a-name---draft-with-rescan-exhibit) on its
declined local decision. Issue #122 is still open without a tracker response.
The original filing and its earlier counts below remain dated history.

**Shipped unanswered, 2026-11-03.** `v0.3.0` carries `PI-21`'s vibration with
no pad seam beside it, so the growth this draft predicted has happened. At the
bump each of the four blocks gained `vibrate` and `stop_vibration` (two lines
each), and the rehearsal (`HYG#24`) had built the duplicate-symbol failure
that the caveats below call inferred: with the members missing, the linker
pulled `gamepad_reader.cpp.obj` and reported `LNK2005`/`LNK1169`. The
filing still stands: the extension is now evidence rather than a prediction,
and the "file before the tag" reason and the **Reopen** condition below are
spent. The record below is as decided before the tag.

**Author's decision 2026-11-03: file now as an Engine request, with report 26
as a rider.** It is the strongest of the architecture-review drafts: four live
workarounds that rest on link order rather than an API, a known growth point
(`PI-21`'s `vibrate`/`stop_vibration`) at the next bump, and the engine's own
OCA-45 note admitting the same gap for samples. Master's `gamepad_reader.h:14-16`
keeps the concrete class because a vtable on the frame path is "a tax nothing
has asked to pay"; the four exhibits are that ask. Filing before the tag that carries `PI-21` gives the engine the
chance to land a seam beside vibration, so this repository deletes the blocks
at that bump instead of extending them. The filing keeps the caveat below that
the duplicate-symbol outcome is inferred, not built. Not posted yet. Rechecked
2026-11-03 at master `aa8f5a2`: unanswered; in the input area `2f1d4b7`
corrected comments and `ff24323` dropped no-op `using` directives, neither
changing behaviour. The four blocks have drifted to
`action_bindings.cpp:19`, `input_bindings.cpp:10`,
`keyboard_jump_capture.cpp:23` and `painter_visual.cpp:85`. Rechecked
2026-11-05 at master `11292fa`: unanswered; the only input-area commit,
`afdc9f9`, adds an engine-internal browser-transport test
(`tests/input/web_vibration_tests.cpp`) with a fake actuator, and no reader a
consumer can set. On 2026-11-12 `REV#31`'s probe added a sixth block,
`toggle_fire.cpp:15`, which a seam would delete with the rest. **Reopen** and
hold the filing if a trial build against master (`HYG#24`) shows the four
blocks need only two trivial extra definitions and the engine says the next tag
is imminent; then file after the bump with the real extension as evidence.
Drop it only if the probes stop needing to drive `Gamepads`.

**Checked against upstream master `47be5a3` (2026-10-30): still unanswered.**
`LABRADOR_INPUT_BACKEND` accepts only `xinput` and `web`
(`engine/CMakeLists.txt:360-379`), and `engine/input/` has only those two
backend folders. Render and audio each have a `null` backend that records what
it was asked to do. Input has none. `GamepadReader`
(`engine/input/gamepad_reader.h`) is still one concrete class with a private
`Impl`, and its implementation is chosen at build time. `Gamepads` takes only
that class (`engine/input/gamepads.h:36`). The engine's backlog has hit the same
wall from the sample side. The OCA-45 notes in `docs/product/STORIES.md` say,
of `samples/minimal`, that `Gamepads` "is built only over the real backend's
GamepadReader ... so a headless test is not available without new seams".
SM-40 (closed 2026-10-27) and G125 add a headless test of the XInput
*translation*, `gamepad_state_from_xinput`. They do not add a reader a consumer
can script. The engine's own `InputTests` build the real reader and use empty
slots only (`tests/input/vibration_tests.cpp:279-280`). A search of the
repository's issues and PRs for `GamepadReader` found nothing relevant.

This is not the "XInput is the only pad reader" entry under
[What is deliberately not here](../records/engine-reports-closed.md#what-is-deliberately-not-here). That entry is
about pad coverage: a GameInput backend for DualSense, DualShock or Switch Pro,
under `ROAD#2`. It stays, and its "no exhibit" still holds for that subject.
This report is about a test seam. It has an exhibit, in five places.

### Exhibit

Five acceptance probes need to set a slot's state without a pad, a window or
XInput. Each one does it by redefining every `labrador::GamepadReader` member,
`Impl` included, in its own translation unit. The probe's object file then wins
over `LabradorEngine.lib`'s `xinput/gamepad_reader.obj` at link time:

- [action_bindings.cpp:18-39](../../scripts/acceptance/action_bindings.cpp) feeds `action_test_pads::states` through `sample()` and keeps a `suspended` flag.
- [input_bindings.cpp:9-26](../../scripts/acceptance/input_bindings.cpp) does the same thing with `binding_test_pads::states`.
- [keyboard_jump_capture.cpp:23-37](../../scripts/acceptance/keyboard_jump_capture.cpp) defines a reader whose slots are always empty, only so a `Gamepads` can be built.
- [painter_visual.cpp:78-112](../../scripts/probes/painter_visual.cpp) uses `painter_scripted_pads::states` under `COLOURWARS_PAINTER_SCRIPTED_PADS`. `scripts/check-painter.ps1:413` passes that define only for the scripted-pad variants, so the other painter binaries keep XInput.
- [rumble_adapter.cpp:42-69](../../scripts/acceptance/rumble_adapter.cpp) records every `vibrate` and `stop_vibration` in `rumble_adapter_pads::trace`, and can refuse or throw, so the real rumble adapter drives a real `Gamepads`. It joined when report 25 was spent (2026-11-05), and is the one block that exercises the vibration members the bump added.

### What happens

This substitution depends on the engine's private layout and on link order, not
on any API. It also breaks whenever the seam grows. On master,
`GamepadReader` has two more members, `vibrate` and `stop_vibration` (PI-21,
`cadc962`), and `Gamepads::vibrate`/`stop_vibration` call them
(`engine/input/gamepads.cpp:111`, `:119`). At the next pin bump, each of the
four blocks has to define them as well. If a block misses one, the linker
should pull the XInput object to resolve it, and that object defines the other
members a second time. This is inferred from the source; nothing has been built.
Every consumer that wants to drive `Gamepads` in a test meets the same problem.

Reproduction: in a test target that links `LabradorEngine` (xinput), try to put
`GamepadState{ .connected = true, ... }` into slot 0 of a `Gamepads` without a
physical pad. No public way exists. The only route is to define
`labrador::GamepadReader` yourself, as the five files above do.

### The ask

A pad reader that a consumer's test can link next to the normal engine build
and set per slot. A test must be able to set what `read(slot)` answers, and it
must see `suspend`/`resume` and any vibration requests. It must also not need a
second engine build, because the probes link the same `LabradorEngine` as the
game. A `null` reader that records what it was asked, like the render and audio
ones, would do, but only if it ships beside the normal backend and not in its
place through a configure-time choice. A scripted reader in its own library, or
a constructor seam on `Gamepads`, would also do. The spelling and the mechanism
are the engine's call.

### What an answer lets this repository delete

All five `namespace labrador` blocks. The four state arrays they read
(`action_test_pads`, `binding_test_pads`, `painter_scripted_pads`,
`rumble_adapter_pads`) become calls to the engine's setter, and
`rumble_adapter_pads::trace` becomes the reader's own vibration record. This
repository would also no longer have to edit five probes whenever
`GamepadReader` gains a member. The PI-21 bump was the first time that was
needed. `COLOURWARS_PAINTER_SCRIPTED_PADS` can stay if it still
selects scripted pads over physical ones.

Filing is authorized (2026-11-03); the public issue is drafted from this text
with synthetic content only, after a fresh check of upstream master.

---

## 30. A device-unavailable startup failure can be classified only by its message text - **draft with string-match exhibit**

**Answered and consumed.** See [the pin record](#consume-typed-renderer-refusals-mutable-contacts-and-release-adapter-selection). The filing and prior pin notes below are preserved as records.

**Filed 2026-11-05** as [labrador#123](https://github.com/matt439/Labrador/issues/123) (Engine request), checked against master `6189072`.

**Partial API in `v0.4.0`, checked 2026-11-17.** `28ae5a6e` adds
[`RenderDeviceUnavailable`](../../external/labrador/engine/render/device_unavailable.h),
derived from `std::runtime_error`, but no backend yet throws it. OCA-120's
backend classification and qualification remain open. A type existing does
not replace the client's string match until the actual refusal uses it, so
`FatalReport` and the sandbox checks keep their workaround. Issue #123 has
no tracker response. The older filing below records the state before this
partial API.

**Author's decision 2026-11-03: file now as an Engine request.** The exhibit
spans four places in two languages, and the failure record and the sandbox
receipt depend on it; CI stopped doing so on 2026-11-04, when it dropped the
missing-adapter skip. The filing states the cost more exactly than the draft
below: what fails quietly is `last-error.log` on players' machines, which
stops recording `no_hardware_device`, and a change of backend does the same.
The ask is narrow, matches the engine's own T6 "refuse loudly with a named
reason" (`STORIES.md:1707`, `:1713`), and helps adopters whom the release guide
teaches to match on prose. Not posted yet. Rechecked 2026-11-03 at master
`aa8f5a2`: device creation unchanged since `47be5a3`; the client `strcmp` is
at `game/fatal_report.cpp:117`. Rechecked 2026-11-05 at master `11292fa`:
unanswered; `2474720` edited only the comment above the Vulkan throw
(`vulkan/device_resources.cpp:558-559`), and the cited engine lines and the
client `strcmp` still hold. **Reopen** and hold the filing if the engine
signals it is reworking device creation under T6 (for example a WARP or
software-fallback policy change), then file against the new shape. Drop it if
the author decides ColourWars will only ever ship D3D11 and accepts patching
three files on a rewording.

**Checked against upstream master `47be5a3` (2026-10-30): still unanswered.**
That is 214 commits past the pin `1e60fb2` (`v0.2.0`). The Direct3D 11 backend
still refuses a machine with no hardware adapter by throwing a plain
`std::runtime_error("No Direct3D hardware device found")` in Release
(`engine/render/d3d11/device_resources.cpp:161-165` on master; `:164` at the
pin). The other backends' equivalent refusals are also plain
`std::runtime_error`s, each with different text:
- `engine/render/d3d12/device_resources.cpp:226`: `No Direct3D 12 hardware device found`
- `engine/render/vulkan/device_resources.cpp:560`: `This machine has a Vulkan loader but no Vulkan device. ...`
- `engine/render/vulkan/device_resources.cpp:667` (`:647` at the pin): `No Vulkan device on this machine can run this backend:` plus one line per device
- the OpenGL backend's driver refusals in `engine/render/gl/wgl_context.cpp`, each with its own message

No exception type, error code or category marks "no usable device". The one
engine exception subclass on this path, `com_exception`
(`engine/render/throw_if_failed.h:50`), carries a COM `HRESULT` for any failed
call, and its own comment says a catch site cannot tell one from another.
`Renderer::device_info()` (`engine/render/SEAM.md:85-88`) classifies a device
as hardware, software or null only after one has been created. The engine's
own release guide (`website/src/content/docs/docs/guides/windows-release.mdx:225-238`)
tabulates the refusals by their message text, so the text is the only
interface there is. Nothing in master's `CHANGES.md`, `docs/product/BACKLOG.md`
or `docs/design` plans a typed refusal. `GAP-REGISTER.md:2741` mentions the
D3D11 refusal only as a raw string the sample shows in a message box. Two
read-only `gh` issue listings on Labrador (all states, and a search for
"device") exited 0 with no rows. Filing still needs separate author
authorization.

**Exhibit** (client at `f5303302`). This repository has to tell one startup
failure apart from the rest, in two places:

- [`FatalReport::capture`](../../game/fatal_report.cpp) at `:115-118` compares
  `what()` with `std::strcmp` against `"No Direct3D hardware device found"`. On
  a match it records `cause_0_reason=no_hardware_device` in `last-error.log`.
  `scripts/acceptance/fatal_report.cpp:108-112` pins that match.
- `scripts/sandbox/logon.ps1` holds the same literal at `:193` and compares
  against it at `:218` and `:248`. The literal is also in
  [docs/failure-reporting.md](../failure-reporting.md) (`:34-38`).

**What happens.** The classification depends on English prose that the engine
is free to reword, and nothing tells the client when it does. If the wording
changes, the reason quietly disappears from the failure record. Switching
backend has the same
effect. A `d3d12` build refuses with `No Direct3D 12 hardware device found`,
and a Vulkan build refuses with one of two other messages, so none of them is
recognised. Release has no WARP fallback by design (T6), so this refusal is the
failure a player without a usable GPU will actually see. That makes it the one
a client most needs to recognise.

**The ask.** Let a consumer recognise "no usable graphics device", whatever
the backend, without reading the message text. For example, each backend's
device-creation refusal could throw a distinct exception type or carry a
`std::error_code` in an engine category. The `what()` text can stay as it is.
The spelling, and whether a missing audio device shares the same type, are
engine decisions.

**What an answer lets this repository delete.** The `strcmp` at
`game/fatal_report.cpp:115` goes, and a type or code test replaces it. The
exact-text checks at `scripts/sandbox/logon.ps1:218` and `:248` also go. In
their place the script would read the `cause_0_reason` that `last-error.log`
already records, which it does not check today. (`check-startup.ps1` held the
same match until CI stopped allowing the skip it served.) The acceptance check
would test the reason instead
of the literal. Filing is authorized (2026-11-03); the public issue is drafted
from this text with a synthetic repro.

---

## 34. `RenderDeviceKind::hardware` describes a software rasteriser - **draft with hosted-runner exhibit**

**Answered and consumed.** See [the pin record](#consume-typed-renderer-refusals-mutable-contacts-and-release-adapter-selection). The filing below describes the earlier adapter selection.

**Filed 2026-11-05** as the Bug [labrador#125](https://github.com/matt439/Labrador/issues/125), checked against master `6189072`; the filing asks the engine not to keep the current behaviour for this client's sake.

**Exhibit.** A GitHub `windows-latest` runner has no GPU. Every retained run
of `check-movement-feedback.ps1` there logs
`DEVICE ... kind=hardware ... name=Microsoft Basic Render Driver vendor=5140 device=140`:
the D3D11 backend sets the kind from `DXGI_ADAPTER_FLAG_SOFTWARE` alone
(`external/labrador/engine/render/d3d11/renderer.cpp:53-54`), and that adapter
does not set the flag. Vendor 5140 is 0x1414, Microsoft. Release's refusal of
software adapters skips only flagged ones
(`engine/render/d3d11/device_resources.cpp:480-484`), so Release starts there.

**What happens.** `device_info()` tells a client it has hardware when it has a
CPU rasteriser. A game that picks quality from the kind picks wrongly, and any
receipt that records the kind says `hardware` for a machine with no GPU. The
engine already treats this adapter as software elsewhere: the GL backend's
`names_software` (`engine/render/gl/renderer.cpp:42-55`) matches
`microsoft basic render`, and Vulkan's matches llvmpipe, lavapipe and
SwiftShader, while D3D11 and D3D12 (`d3d12/renderer.cpp:69-70`) read only
`DXGI_ADAPTER_FLAG_SOFTWARE`. So the same machine reports `software` under
`gl` and `hardware` under `d3d11`. Checked 2026-11-05 at master `11292fa`:
unanswered; `2474720` runs the GL and Vulkan device tests on software
rasterisers in CI but leaves the Direct3D kind alone.

**The catch for this client.** Our coverage relies on the label. Release
startup and Release movement feedback pass on the runner only because of it,
so a fix that reclassifies this adapter stops every pull request at the pin
bump, loudly, because CI no longer allows a skip. The strict gates at
`scripts/acceptance/painter_visual.cpp:452` and
`scripts/acceptance/paint_fx_visual.cpp:621` would fail the nightly the same
way. `scripts/acceptance/frame_pacing.cpp:206` has the gate too, but is only
compiled on hosted runners. This repository has to decide what those gates
accept before such a fix lands.

**2026-11-15 integration answer.** The new pin includes the correct classification.
PR CI now has a separate explicit hosted-software movement-functional lane,
with unchanged pixel assertions and truthful device evidence; strict default
hardware checks remain, with Debug/Release real-GPU qualification mandatory
for this pin/renderer change. See [adapter evidence policy](../crt-trial.md#adapter-evidence-policy).
Nightly painter/paint-fx policy remains unchanged and needs separate work;
this does not claim those hosted hardware-only gates pass.

**Rechecked at `v0.4.0`, 2026-11-17.** The classification fix was already
consumed at the previous pin `d44101a0`. Both movement configurations and
the nightly painter/paint-fx now use explicit hosted-software functional
lanes; ordinary local probes remain strict hardware-only, under the
[adapter evidence policy](../crt-trial.md#adapter-evidence-policy). The
remaining upstream SM-98 decision selects ordinary Release refusal of known
software with explicit test opt-in, but that selection implementation is
not in this tag. The earlier 2026-11-15 paragraph records that integration's
scope, rather than the present nightly policy. Issue #125 remains open.

**The ask.** Report the Basic Render Driver as software (or add a kind that says
what it is), and say in `SEAM.md` what the kind promises. Whether Release should
still start on it is the engine's call under T6.

**What an answer lets this repository delete.** Nothing yet: it replaces an
accident with a stated policy. The comment at the movement check in `ci.yml` and
the `AGENTS.md` note go.

---

## 33. `on_contact` hands the other party over `const` - **draft with const_cast exhibit**

**Answered and consumed.** See [the pin record](#consume-typed-renderer-refusals-mutable-contacts-and-release-adapter-selection). The filing below describes the removed cast.

**Filed 2026-11-05** as [labrador#124](https://github.com/matt439/Labrador/issues/124) (Engine request), checked against master `6189072`; the cast is now at `game/objects/projectiles/projectile_contacts.cpp:557`.

**Rechecked at `v0.4.0`, 2026-11-17.** The local upstream PI-25 decision
selects mutable `other` with deterministic dispatch and deferred lifetime
rules, but the public callback still takes `const CollisionObject&` in this
tag. The client cast remains, and issue #124 has no tracker response. The
original draft below records the earlier absence of that plan.

**Author's decision 2026-11-03: file now as an Engine request.** The exhibit is
small, live and the single exception to the rule `HYG#49` just enforced
everywhere else; a grep on 2026-11-03 still finds it the only `const_cast` in
`game/`. A client side channel is not taken instead: it is the worst answer for
an OOP client, because it moves a pairwise response out of the virtual where it
belongs. The engine may decline under T8 or the "told exactly once" rule. A
decline closes this report and settles `HYG#49`'s exception: the `const_cast`
stays for good, and the comments at `game/objects/terrain/collider.cpp:24-26` and
`projectile.h:88-93` say so instead of pointing here. Filing now, beside the
engine's open IDEA#9 contact-helper decision, lets it weigh both contact-shape
questions together. Not posted yet. Rechecked 2026-11-03 at master `aa8f5a2`:
nothing touches `engine/collision`. Rechecked 2026-11-05 at master `11292fa`:
unanswered; only `narrow_phase` changed (`f6752ca`, OCA-80 circles). IDEA#9 is
still an open decision there, and the engine's
`docs/2026-11-04-decision-recommendations.md` advises deferring it until a
second client, so this filing should not count on the two being weighed
together. **Reopen** and withdraw it if the author
decides the one documented `const_cast` is acceptable for good. Hold it, and
attach it to that discussion, if Labrador opens IDEA#9 or contact-manifold work
that would change `on_contact`'s shape anyway.

**Drafted 2026-10-30. Upstream checked the same day at master `47be5a3` (2026-10-30): not raised or planned upstream.** On master, `CollisionObject::on_contact` (`engine/collision/collision_object.h:49-50`) is still `on_contact(const CollisionObject& other, const Vector2F& normal, float penetration)`. The pin `1e60fb2` (`v0.2.0`) has the same parameter. Since the pin, only `e0536cc` (constant spelling) and `afac4a9` (2026-10-27, which moved the math library into `namespace labrador`, so `mattmath::Vector2F` became `Vector2F`) have touched `collision_object.h`, `contacts.h` or `contacts.cpp`. Neither changes `other`. Master's `CHANGES.md`, `docs/product/BACKLOG.md` and `docs/product/STORIES.md` mention neither `on_contact` nor a mutable other party. Master's other `on_contact` mentions don't plan such a change either: `docs/api-teachability.md:143`, `docs/product/JOURNEYS.md:91`, `docs/review/all-findings.md:3750`, the rtcd notes on pair-once and NaN normals, and the website guides (`guides/your-collision.mdx:88,187,435`, `concepts/game.mdx`, `concepts/tick.mdx`). A `gh` search of `matt439/Labrador` issues for `on_contact` and `const_cast` returned nothing. This is a local draft, not a filed issue. Line numbers in this repository are at ColourWars `f5303302`.

### Exhibit

The one `const_cast` in `game/` is in [`Projectile::answer_paint_contact`](../../game/objects/projectiles/projectile_contacts.cpp). It is declared at `game/objects/projectiles/projectile.h:94` and defined at `game/objects/projectiles/projectile_contacts.cpp:540-544`, with the cast at `:543`:

```cpp
void Projectile::answer_paint_contact(const Projectile& toucher,
    bool painted, bool captured)
{
    const_cast<Projectile&>(toucher).note_paint_contact(painted, captured);
}
```

Before `HYG#49` (`de2b6195`, 2026-10-30), the same answer reached `mutable` flags through a `const` `note_paint_contact`. That commit made the game's rule "const means draw-safe" and removed every `mutable` member. That left this cast as the one place where the game breaks the rule on purpose.

### What happens

A paint shot hits a paintable surface. Only the surface knows the outcome: whether it painted any tiles, and whether it took any from the other team. `StructurePaintable::on_projectile_contact` (`game/objects/terrain/structure_paintable.cpp:140`, answer at `:243`) and `FixedSlabPaintable::on_projectile_contact` (`game/objects/terrain/fixed_slab_paintable.cpp:191`, answer at `:210`) work that out while they paint. The projectile needs the outcome for two things. It decides its impact sound in `Projectile::flush_paint_audio` (`projectile_contacts.cpp:565`), which runs only once the contact batch is complete (`projectile.h:85-86`). It also decides whether to draw a blocked-shot mark in `take_blocked_contact` (`:556`).

The game's contacts reach the engine through `Level` -> `scene_->resolve()` (`game/objects/level/level.cpp:453`) -> `dispatch_contacts`. That calls `on_contact` once on each party (`engine/collision/contacts.cpp:112-115` on master, `:113-116` at the pin). Each side receives the other as `const CollisionObject&`. The projectile's own half, `Projectile::on_structure_contact` (`projectile_contacts.cpp:518-528`), can see that it hit geometry, but not what the surface painted. The surface keeps no per-shot result, and only its own half sees the outcome while it paints. So the answer has to cross to the projectile inside that call, and the signature only allows that through a cast.

The write is defined, because every projectile is owned non-const by its scene or by a probe. The caller holds both parties mutably too. `Contact::a`/`b` are non-const `CollisionObject*` (`engine/collision/contacts.h:21-22`), and the game's own sweeps call both halves on non-const objects (`projectile_contacts.cpp:438-439`, `:514-515`). The pair is mutable up to the call and becomes `const` only at the virtual's signature.

**Reproduction.** Take any two `CollisionObject`s where the response to a contact changes both parties and only one party can compute it, for example a surface that absorbs a shot and tells the shot how much it absorbed. The responding party is handed `const CollisionObject& other`. The contact gives it no defined way to change `other`. What is left is a `const_cast`, `mutable` state on `other`'s class, or a side channel outside the contact (the answer queued by identity and settled by the game after `resolve`).

### The ask

A defined way for a contact response to change the other party, through the contact itself. It might be a non-const `other` in `on_contact`, or a separate hook for responses that reach across the pair. Whether that is a signature change, an overload or a contact object, and how it fits the "each is told exactly once" rule (`collision_object.h:39-41`), are engine decisions. The ask is only that a game can answer a contact on both sides without a `const_cast`, `mutable` state, or a side channel of its own.

### What an answer lets this repository delete

- `Projectile::answer_paint_contact` and its `const_cast`. The two surface callers would call `note_paint_contact` on the other party directly.
- The paragraph at `projectile.h:88-93`.
- The exception named in `Collider::on_contact`'s comment (`game/objects/terrain/collider.cpp:24-26`).

After that, the game has no `const_cast` and no `mutable`.

Filing is authorized (2026-11-03); the public issue is drafted from this text
with the synthetic absorber-and-shot repro. This draft itself does not file,
comment on or open anything upstream.

---

## 39. A float written as `FLT_MAX` does not read back - **draft, not filed**

**Found 2026-11-12** by [`PIN#1`](../records/engine-reports-closed.md#rehearse-against-engine-master-pin1) and
rechecked 2026-11-13 at the bump to master `1dc8533c`. Not filed: whether it
goes through the issue route or is fixed by an engine commit is the author's
call (`ENG#39`).

### Exhibit

[`scripts/acceptance/gameplay_tuning.cpp`](../../scripts/acceptance/gameplay_tuning.cpp),
the `boundary_factor` check: it used to load `wind_stop_factor` at exactly
`FLT_MAX` and now loads the largest float below it, as do the two rejections
that reach the game's finite stop-speed product check, with a comment naming this
report. The Debug `tune.save` path, which writes `tuning.json` with
RapidJSON's writer, can make the same round trip.

### What happens

RapidJSON's writer prints `FLT_MAX`, widened to a double, as
`3.4028234663852886e38`, which is that double exactly. `parse_into`
(`engine/assets/json.cpp:61-62`) parses with
`kParseDefaultFlags | kParseIterativeFlag`, without
`kParseFullPrecisionFlag`, and the default algorithm reads that text back as
`3.402823466385289e38`, one double step above. `JsonValue::number`
(`json.cpp:247-251`) then refuses it as "out of range for a float". A
standalone parse of the same text with full precision reads it back exactly.

### The ask

A number the engine's own writer could have written for a float reads back
as that float: parse with full precision, or compare the range after rounding
to `float`. The spelling is the engine's.

### What an answer lets this repository delete

The `nextafter` in `gameplay_tuning.cpp`, whose check goes back to `FLT_MAX`
itself, and the comment that names this report.

---

# Closed

Thirty-five reports: thirty-two answered, one declined by this repository's author and two withdrawn. Twenty-four were
spent here in code: 23 and 32 at the 2026-11-03 bump, 31 and 25 on
2026-11-05, 36 at the 2026-11-13 bump, and 30, 33 and 34 at the current pin. Eight spent nothing in code: 1 was fixed before it was
filed; 9 and 10 were answered as document only, and those two changed only
comments and docs; 15 was answered as document only, 17 changed only a
manifest comment, 19 needs more evidence and 21 was declined — an answer that
leaves the workaround where it is still closes the report. 26 was declined by
the engine's retained-slot decision in `v0.4.0` and keeps its existing policy.
29 was withdrawn by
this repository, because its exhibit was the game's own choice, 37 because the
engine never promised what it asked for, and 28 was
declined by the author once `v0.3.0` shipped without its fix. Kept as outcomes rather than as
reports: what was asked, what the engine answered, what this repository did
with it. The original bodies are in git — see
[What the audit changed](../records/engine-reports-closed.md#what-the-audit-changed) for reports 1–5, `a7da897`
for 7 and 8, the parent of `487b8d2` for 13 and 21, `d9f1656` for 11, 16,
17 and 19, the parent of `d1c6063` for 9, 10 and 14, the parent of
`83544c2` for 18, 20 and 22, the parents of `d647cf8`, `b4f2201` and
`1553ba5` for 6, 12 and 15, the parent of the commit that moved the pin
to `1e60fb2` for 24, `8bfa00f7` for 29, and the parent of the commit that
moved the pin to `v0.3.0` for 23, 25, 31 and 32, and the parent of the commit
that closed it (2026-11-05) for 28, and the parent of the commit that closed it
(2026-11-13) for 36 and 37.

## Consume typed renderer refusals, mutable contacts and Release adapter selection

The candidate Labrador pin has a [green master push](https://github.com/matt439/Labrador/actions/runs/44702006998).
The three implementation answers are in master. Their public issues remain
open.

- **30.** [Labrador classifies startup refusals](https://github.com/matt439/Labrador/commit/4237f55ccabfdf4c1bf317e0963f0a146eb964a3)
  with `RenderDeviceUnavailable`. [Fatal reporting](../failure-reporting.md)
  writes `render_device_unavailable` while preserving the diagnostic.
  The sandbox and hosted Release check read that record.
- **33.** [Labrador accepts a mutable contact participant](https://github.com/matt439/Labrador/commit/f26feaedb1a1b224e6aa456233742f0936802f31).
  The collider still dispatches by game object type. Paintable surfaces call
  `Projectile::note_paint_contact` directly and the cast is gone.
- **34.** [Ordinary Direct3D Release refuses known software adapters](https://github.com/matt439/Labrador/commit/bee6a28ece6ac72bf7a052c39ab9691ba2746ab5).
  Hosted raster checks opt into WARP. The published ZIP and PDB come from a
  separate ordinary Release build. Hosted checks inspect that ZIP and verify
  its refusal, then exercise the inspected content in a separate WARP startup
  fixture. The [adapter evidence policy](../crt-trial.md#adapter-evidence-policy)
  requires strict Debug and Release hardware checks on the final tree.

**Local qualification, 2026-11-22.** The strict Debug and Release movement
feedback and paint-effects checks passed on the NVIDIA GeForce RTX 5080 (vendor
`10DE`, device `2C02`). The WARP Release movement and paint-effects checks
and the focused Results painter passed with software kind and the Microsoft
Basic Render Driver (vendor `1414`, device `008C`). Both Release builds started
with the test locale. The ordinary Release ZIP passed inspection and its
separate missing-bank startup. The WARP build's install target refused
packaging with the expected diagnostic.

Across the default runs and focused reruns, all 92 Debug and 90 Release CPU
cases passed. The focused runs covered the Results fixture adjusted for the
new action row and the Debug UTF-8 balance case that follows the parallel batch.

The receipts are under `out/validation/todo-followups/` in
`qualified-movement-feedback`, `qualified-paint-fx`, `warp-movement`,
`warp-paint`, `warp-painter-results-final`, `warp-startup`,
`qualified-package-startup`, `final-package-fallback-startup`,
`final-acceptance`, `results-final` and `balance-final`.
The required hosted gate covers the ordinary
package's typed startup refusal on a runner without a usable hardware adapter.

## 23. ~~Resizing a hidden window activates it~~ — `42bc478`

Moved to [Closed Labrador engine reports](../records/engine-reports-closed.md#23-resizing-a-hidden-window-activates-it--42bc478).

## Verification of the 2026-12-16 bump

On MattPC (`d3d11` / `sdl3` / `sdl3` / `win32`):

| Check | Result |
|---|---|
| Configure and build | Debug (414 targets) and Release (413 targets) game and editor passed with `/W4 /WX`, `check_layer_includes`, `check_contract_includes`, and `check_wave_bank` |
| Shared probe helpers | `check-probe-helpers.ps1` passed 88 checks |
| Default CPU acceptance | Release passed 90/90 cases; Debug passed 87/87 fast cases plus `debug_console` |
| Release package | CPack ZIP built; `check-release-package.ps1` passed 25 checks on 69 files (`SDL3.dll`, `SDL3-LICENSE.txt`, `stb-LICENSE.txt`) |
| Startup | Release, Debug, and extracted Release ZIP (`-SystemOnlyPath`) passed `-RequireAudio` with per-monitor v2 DPI awareness and graceful shutdown |
| Real-GPU visual checks | `check-movement-feedback.ps1` and `check-paint-fx.ps1` passed in both Debug and Release on NVIDIA GeForce RTX 5080 |
| CI Python & docs | `python -m unittest discover -s scripts/ci` passed 79/79 tests; `check_doc_links.py` resolved all local Markdown links |

## Closed

All closed reports (1–26, 28–34, 36–37) and historical pin-bump notes live in [engine-reports-closed.md](../records/engine-reports-closed.md).

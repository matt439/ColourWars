# TODO: open work

An index of open work, one row per item; each row points to the doc that owns the detail. The
rules for editing it are at the end, in [How to read this file](#how-to-read-this-file). A fresh
thread starts here: read **NOW**, then the owner of the row it picks up.

## NOW

**The only ordering in this file.** Keep this block to the current aim and the next few actions;
results go in their owners, and `git log` is the changelog.

All rows marked `OPEN` in the 2026-11-20 queue are complete. The unbuilt workshop
practice-target spec (`ROAD#41`) is listed as `DEFERRED` below.

**Author calls** (every `DECISION` row):

- `POL#16`: review Crossfeed's December 13 drafting canvas and the November 14 backdrops for Close Quarters, Press Tower and Slab Yard on a real GPU and in play. Decide on Close Quarters' centre cover material.
- `POL#35`: review Crossfeed's 6 localised captions and signage alongside `POL#16`.
- `ROAD#13`: play the Umbrella and judge its six-tool balance, canopy feedback and four new cues.
- `REV#37`: judge PR `#105`'s shooter-side `player.hit_confirm` combo audio and `hit_confirm`/`kill_confirm` physical-pad rumble in play.
- `REV#42`: attended listening sign-off for Crossfeed's `music.crossfeed` loop (plus PR `#105`'s new `music.hurry_up` and `music.results` tracks).
- `REV#43`: judge PR `#105`'s ±7% deterministic gameplay pitch variation in play.
- `REV#50`: judge PR `#105`'s attacker-paint elimination burst in play.
- `ENG#PARKED`: Labrador `#122`–`#125` closed `answered` on 2026-12-13; decide whether to file the drafted mouse-button naming request as a new issue or drop it.
- `ENG#39`: file the `FLT_MAX` round-trip draft as an issue, or fix it in the engine.
- `ENG#40`: file the atomic `write_json_file` draft as an issue, or drop it.
- `ENG#41`: file the Windows `user_save_directory` `%LOCALAPPDATA%` / lazy-create draft as an issue, or drop it.
- `ROAD#44`: decide whether to keep circle collision shapes for the ball and grenade after a play comparison.

## Art direction, characters and the UI

**Owner:** [docs/polish-plan.md](docs/polish-plan.md) §1, §4 and §6. It records the 2026-10-09
switch to Paint.exe Maximalism and the accepted 2026-10-15 round-2 art rules. The pixel-kit
questions in the polish sub-docs are superseded, not open.

| id | status | sev | size | item |
|---|---|---|---|---|
| `POL#16` | DECISION | MED | S | Review Crossfeed's December 13 drafting canvas (`#F2F2EC` + style-board gags) and the November 14 backdrops for Close Quarters, Press Tower and Slab Yard on a real GPU and in play. Decide whether Close Quarters' centre cover stays a paint tin. Also defers repacking `sprite_sheet_1.dds` (82.1% unused legacy DXT4 blocks, `CR26-130`) until lossless source art is repacked. [Backdrops](docs/polish/polish-terrain.md#per-arena-backdrops-pol16-2026-11-14). |
| `POL#35` | DECISION | LOW | S | `CrossfeedGagsLayer` shipped 6 localised captions/signage; review wording alongside `POL#16`. [Terrain](docs/polish/polish-terrain.md#stage-approval-and-remaining-environment-work-2026-10-20). |

## Comparable-game gaps

**Owner:** [docs/feature-roadmap.md, Comparable-game gaps](docs/feature-roadmap.md#comparable-game-gaps-2026-10-27)
and [Backlog audit additions](docs/feature-roadmap.md#backlog-audit-additions-2026-11-12) (2026-11-12).
Features that Splatoon and couch party shooters have and ColourWars lacks, rated medium value
or above (2026-10-27). The owner records the gaps left out by choice and the excluded modes.

| id | status | sev | size | item |
|---|---|---|---|---|
| `ROAD#13` | DECISION | LOW | S | Umbrella built with bots, canopy, art and four cues. Author to judge balance and mix in an attended match. [Play review](docs/feature-roadmap.md#umbrella-tool-proposal-road13). |
| `ROAD#14` | UNSCOPED | LOW | L | Map pickups or power-ups (TowerFall chests, Smash items), behind a match toggle and with bot awareness. No longer blocked by `POL#27`. [Gap](docs/feature-roadmap.md#comparable-game-gaps-2026-10-27). |
| `ROAD#28` | DEFERRED | LOW | L | Cycling and paint-driven lifts are done. Left: deliberate bot lift routing. Lifts appear only on the two explicit trials. Resume when a Random arena needs a bot lift route. [Boundary](docs/feature-roadmap.md#unscoped-paint-object-contracts-road28-road29). |
| `ROAD#29` | DEFERRED | LOW | M | Growing sponges were parked on 2026-11-13. When a Random arena wants a sponge, resume G1-G7 from the [contract draft](docs/feature-roadmap.md#growing-sponge-contract-draft-road29)'s recommendations. |
| `ROAD#23` | DEFERRED | MED | L | Non-XInput pads (PlayStation, Switch Pro). Labrador `v0.5.0` replaced XInput with SDL3 (`SDL_Gamepad`), adding DualSense, Switch Pro, 8BitDo and other SDL3-mapped controllers; physical-pad qualification and non-Xbox button prompts resume when such a pad is in hand or a store release is chosen (`REV#68`). [Input](docs/feature-roadmap.md#input). |
| `ROAD#24` | DEFERRED | LOW | M | Pad aim assist against the one mouse seat. Deferred until attended play shows pad seats consistently losing to the mouse seat (story B8); relates to `POL#3`, `POL#18` and `ROAD#5`. [Input](docs/feature-roadmap.md#input). |
| `ROAD#41` | DEFERRED | LOW | M | Workshop practice targets remain an unbuilt design draft (2026-11-20); deferred until wanted for solo practice. [Design](docs/feature-roadmap.md#practice-targets-in-the-workshop-road41). |
| `ROAD#42` | UNSCOPED | LOW | M | Weapon Select could show each tool's shot shape, drawn from its tuning, beside the text (story A6). No problem has been observed; it may wait on `POL#16`. [Item](docs/feature-roadmap.md#shot-shapes-on-weapon-select-road42). |
| `ROAD#44` | DECISION | LOW | M | Compare rectangle and circle hit feel with Debug `shots.round`. Decide whether to make circles the default and rebaseline, or remove the switch. [Measurements](docs/feature-roadmap.md#circle-shapes-for-round-projectiles-road44). |

## Engine demonstration

**Owner:** [docs/review/gap-audit.md, Class 2](docs/review/gap-audit.md#class-2--gaps-in-the-role-as-the-engines-demonstration),
a frozen review, with live [menu and demonstration scopes](docs/feature-roadmap.md#per-player-menu-focus-gapd1).
These add to the hierarchies, never flatten them (AGENTS.md); D6 is `GAP#4.2`.

| id | status | sev | size | item |
|---|---|---|---|---|
| `GAP#D2` | DEFERRED | MED | M | Additional widget/page bases need a concrete caller beyond OptionRow; scope only when an accepted page requires one. [Boundary](docs/feature-roadmap.md#other-demonstration-gaps). |

## Engine reports

**Owner:** [docs/review/engine-reports.md](docs/review/engine-reports.md), the live ledger. Check
engine master before filing. The ledger records which workarounds each pin bump can remove.

| id | status | sev | size | item |
|---|---|---|---|---|
| `ENG#PARKED` | DECISION | LOW | S | Labrador `#122`–`#125` were closed `answered` on 2026-12-13, so the mouse-button naming draft awaits the author's call on filing a new issue or dropping it. The ledger lists the other parked requests and what would justify filing them. [Parked requests](docs/records/engine-reports-closed.md#what-is-deliberately-not-here). |
| `ENG#27` | DEFERRED | LOW | S | The throwing rumble transport still needs a link fixture. Replace it when Labrador supports exception injection. [Ledger](docs/review/engine-reports.md#live). |
| `ENG#39` | DECISION | LOW | S | `FLT_MAX` written to JSON reads back one double step above it, so `gameplay_tuning` tests one float below. Drafted 2026-11-13, not filed. Author: issue route or engine fix. [Report](docs/review/engine-reports.md#39-a-float-written-as-flt_max-does-not-read-back---draft-not-filed) |
| `ENG#40` | DECISION | LOW | S | `write_json_file` writes non-atomically, so `game/save/atomic_file.cpp` keeps `replace_file_atomically`. Drafted at `v0.5.0`, not filed. [Report](docs/review/engine-reports.md#40-write_json_file-writes-non-atomically---draft-not-filed) |
| `ENG#41` | DECISION | LOW | S | Windows `user_save_directory` ignores `%LOCALAPPDATA%` and eagerly creates directories, so `game/directory_consts.cpp` reads `_wdupenv_s` directly. Drafted at `v0.5.0`, not filed. [Report](docs/review/engine-reports.md#41-windows-user_save_directory-ignores-localappdata-and-eagerly-creates-directories---draft-not-filed) |

## Developer console

**Owner:** [docs/debug-console.md, Not done](docs/debug-console.md#not-done). Script control
flow and a console over the menus are deliberately not done and get no rows.

| id | status | sev | size | item |
|---|---|---|---|---|
| `DBG#1` | DEFERRED | LOW | M | Resume only when a concrete field/caller is selected; fifty-eight colour paths are qualified. String/font edits and missing-key insertion need separate scopes. [Scope](docs/records/debug-console-record.md#remaining-live-tuning-work-dbg1). |
| `DBG#2` | DEFERRED | LOW | L | Replays hold only on the same build, machine and step; across rounds is done ([record](docs/records/debug-console-record.md#replays-across-rounds-dbg2)). |
| `DBG#4` | DEFERRED | LOW | S | Typing in the live console blanks the whole keyboard seat; typed keys are play keys and the engine declined input capture (report 9), so any per-key gate is client policy. [Not done](docs/debug-console.md#not-done). |

## Project review (2026-11-10)

**Owner:** [docs/review/2026-11-10-project-review.md](docs/review/2026-11-10-project-review.md),
a frozen record, so this file holds each row's status and, for a row promoted to `OPEN` by the
2026-11-12 audit, its first step. It compared the project with Splatoon, couch arena games, other
paint games and similar C++ projects; every row was checked against the code and the recorded
decisions, and nothing was built or played. Its
[last section](docs/review/2026-11-10-project-review.md#proposed-and-not-given-rows) lists what
was proposed and given no row. Here `UNSCOPED` means examined by the review but never designed.

**Release, README and repository**

| id | status | sev | size | item |
|---|---|---|---|---|
| `REV#10` | DEFERRED | MED | S | PR `#105` wired `player.step_enemy` audio on enemy paint; a visual tank-state cue stays deferred. Reopens if play/listening shows players still miss why they slowed, as a choice between a visual cue and milder `POL#30` amounts. [Item](docs/polish-plan.md#decide-which-splatoon-mechanics-to-borrow-pol30). |
| `REV#16` | DEFERRED | LOW | S | Actions are pinned by major tag with no Dependabot, and the nightly's legs each rebuild. Each Dependabot pull request would need the owner to merge it and run the full gate; per-leg builds are a recorded choice. [Record](docs/review/2026-11-10-project-review.md#ci-action-pins-and-nightly-rebuilds-rev16). |

**Bots, stages and records**

| id | status | sev | size | item |
|---|---|---|---|---|
| `REV#19` | UNSCOPED | LOW | M | PR `#105` added health, `match_time_remaining` and unlocked `PaintFill` awareness to `MatchBot` (no live score by design). Further tactical behaviour slices stay undesigned. [Record](docs/gameplay-tuning.md#sight-distance-ladder-rev19-2026-11-12) |
| `REV#20` | UNSCOPED | MED | L | Six primaries share `MatchBot`, now with weapon-specific combat spacing, strafe-jumping and Umbrella canopy defence (PR `#105`). Broader per-tool roles and exact event counters remain unscoped. [Record](docs/review/2026-11-10-project-review.md#one-bot-policy-plays-all-five-tools-rev20). |

**Player-facing UX**

| id | status | sev | size | item |
|---|---|---|---|---|
| `REV#28` | DEFERRED | MED | L | No bot takeover of a missing seat for now (2026-11-13). Trigger: a series lost to a pad that cannot return; then only the between-rounds version, which relaxes the `ROAD#20` roster lock. [Calls](docs/feature-roadmap.md#project-review-calls-2026-11-13), [record](docs/review/2026-11-10-project-review.md#bot-takeover-for-a-missing-seat-rev28). |
| `REV#29` | DEFERRED | MED | M | No split-pane HUD text floor (2026-11-13). Trigger: a player finds the text unreadable, or `POL#16` rebaselines the HUD fixtures; then an opt-in Options Normal/Large row, not a floor. [HUD](docs/polish/polish-hud.md#split-pane-text-size-rev29-2026-11-12). |
| `REV#30` | DEFERRED | MED | M | Direct entry from Home to solo Movement Course. How to play explains the route, and Play a bot launches 2-click 2v2 Quick Play. [Guide](docs/review/2026-11-15-first-match-guide.md), [proposal](docs/review/2026-11-10-project-review.md#direct-entry-to-the-practice-course-rev30). |
| `REV#32` | UNSCOPED | LOW | M | Home has no play-again shortcut. GAP#6.1 already pre-fills every setup page and Join cannot be skipped, so it saves about four confirm presses for a conditional Home row and a second route into Join and Stage. [Record](docs/review/2026-11-10-project-review.md#play-again-with-last-setup-rev32). |
| `REV#36` | DEFERRED | LOW | M | Revisit the `POL#17` respawn-grace fallback if play shows spawn pressure, including from sprinklers. Choosing a team spawn remains undesigned. [Record](docs/review/2026-11-10-project-review.md#respawn-grace-and-spawn-choice-rev36). |

**Presentation and feedback**

| id | status | sev | size | item |
|---|---|---|---|---|
| `REV#37` | DECISION | LOW | M | PR `#105` wired shooter-side `player.hit_confirm` audio (ascending combo pitch) and `hit_confirm`/`kill_confirm` rumble pulses. Awaits attended listening and physical-pad rumble sign-off. [Record](docs/polish/polish-combat-feedback.md#shooter-side-confirmation-tally-rev37-2026-11-12) |
| `REV#38` | DEFERRED | MED | M | Reveal paint strips stay as drawn (2026-11-13). Trigger: `POL#16` changes how paint is drawn, or a viewer at couch distance cannot see where the paint is. [Capture](docs/polish/polish-match-accents.md#paint-strip-weight-in-the-reveal-rev38), [record](docs/review/2026-11-10-project-review.md#paint-strips-are-hairline-thin-in-the-reveal-rev38). |
| `REV#40` | DEFERRED | LOW | M | Persistent damage on the figure as accumulating enemy-colour smears; health shows only on the HUD meter. Needs authored smear art, so deferred with `POL#16`; may not read in quarter panes and erodes team-colour identity. [Record](docs/review/2026-11-10-project-review.md#show-damage-on-the-figure-as-enemy-paint-rev40). |
| `REV#42` | DECISION | LOW | M | PR `#105` added and wired Crossfeed's dedicated `music.crossfeed` loop (end sting still shares `music.end_sting.close_quarters`). Awaits attended listening sign-off alongside `music.hurry_up` and `music.results`. [Audio](docs/audio-inventory.md#63-decisions-and-what-is-still-open). |
| `REV#43` | DECISION | LOW | S | PR `#105` added ±7% deterministic pitch variation (`pitch_variation.h`) at 12 gameplay sound sites, reversing the earlier centred-pitch decline. Awaits author play/listening sign-off. [Calls](docs/feature-roadmap.md#project-review-calls-2026-11-13). |
| `REV#50` | DECISION | LOW | S | PR `#105` shipped attacker-paint elimination bursts (12 painting drops + backdrop splat) in `tuning.json` and `level_combat.cpp`, reversing the earlier decline. Awaits author play sign-off. [Calls](docs/polish-plan.md#decide-which-splatoon-mechanics-to-borrow-pol30). |
| `REV#44` | UNSCOPED | LOW | M | Series end is the normal Results page plus a winner line and the win ledger. A round-by-round strip, a match-point announcement and series-wide awards were never designed. [Record](docs/review/2026-11-10-project-review.md#series-conclusion-is-the-ordinary-results-page-rev44). |
| `REV#45` | UNSCOPED | LOW | M | More paint-flavoured awards ahead of splats would extend `ROAD#12`, but none of the tallies is collected today. Never designed. [Record](docs/review/2026-11-10-project-review.md#wider-awards-set-and-a-consolation-call-out-rev45). |

**New features from the comparison**

| id | status | sev | size | item |
|---|---|---|---|---|
| `REV#48` | UNSCOPED | MED | M | Debug `replay.timelapse` (2026-11-12) and Reveal CRT time-lapse (PR `#105`) are done. Left: a player-facing End row, not designed; needs pacing, HUD, clock, sound and End-paper layout rulings. [Owner](docs/feature-roadmap.md#whole-round-time-lapse-rev48). |
| `REV#52` | DEFERRED | LOW | L | Paint-keyed bounce pad as a paint object beside ROAD#28 and ROAD#29: static, launches the team holding its top paint. New class, format kind, art, cue and trial stage. Deferred behind `ROAD#28`'s bot routing. [Record](docs/review/2026-11-10-project-review.md#paint-keyed-bounce-pad-object-rev52). |
| `REV#53` | UNSCOPED | LOW | L | Eraser stage object that returns tiles to neutral (Splasher water, de Blob). Breaks the paint-only-arrives invariant that wet strips, paint objects, bot finishing, underfoot and awards assume. Never designed. [Record](docs/review/2026-11-10-project-review.md#eraser-stage-object-that-clears-paint-rev53). |
| `REV#58` | UNSCOPED | LOW | L | Rotation for five to eight people (Nidhogg 2 tournaments): profile names, who sits out, per-person standings. Needs a second ledger beside the team-win Session and a per-person winner rule. Never designed. [Record](docs/review/2026-11-10-project-review.md#party-rotation-for-more-than-four-people-rev58). |
| `REV#59` | DEFERRED | LOW | L | Bots-only attract match behind the title. PR `#105` added animated painters and dripping ledges (`MenuPaintBackdrop`) behind Title/Home; a full bots-only `Level` attract match stays deferred behind spectator-view and stack work. [Record](docs/review/2026-11-10-project-review.md#attract-match-behind-the-title-rev59). |
| `REV#60` | DEFERRED | LOW | M | Fill the spare quadrant of three-human matches with territory-free content (clock, rosters), the row the ROAD#17 decline invited. Must repeat what panes show; needs a draw region and 3P painter cover. With POL#16. [Record](docs/review/2026-11-10-project-review.md#territory-free-use-of-the-spare-3p-quadrant-rev60). |

**Tooling, editor and distribution**

| id | status | sev | size | item |
|---|---|---|---|---|
| `REV#66` | UNSCOPED | LOW | L | Recent files and autosave remain unscoped conveniences from the [editor review](docs/review/2026-11-10-project-review.md#editor-lacks-multi-select-and-recent-files-rev66). |
| `REV#67` | DEFERRED | LOW | M | No signing or separate checksum (2026-11-13). An itch.io page with a butler publish step waits for the first non-pre-release tag or a wanted store page. [Calls](docs/feature-roadmap.md#project-review-calls-2026-11-13), [record](docs/review/2026-11-10-project-review.md#distribution-is-one-unsigned-github-zip-rev67). |
| `REV#68` | DEFERRED | LOW | L | No document scopes a Steam release (store page, Remote Play Together, prompts, Deck pass); a note beside `ROAD#23`. Deferred behind `REV#67`'s itch.io trigger. [Record](docs/review/2026-11-10-project-review.md#steam-release-is-not-scoped-rev68). |

## Areas with no open rows

A new row for one of these gets its section back.

| area | owner | a row returns with |
|---|---|---|
| Tooling, CI and docs (`CI`) | [code-hygiene.md](docs/records/code-hygiene-record.md#promote-stable-nightly-checks-ci7) | a new CI workflow or tooling maintenance item; `CI#7` promoted hosted-software paint effects to PR CI on 2026-12-16 |
| Match setup, practice and stage records | [Menu presentation](docs/menu-presentation.md), [Movement Course](docs/arenas/movement-course.md), [Stage records](docs/feature-roadmap.md#stage-records-and-the-sectioned-save-gap62) | a new setup, workshop or stage-record issue |
| Levels and the editor (`ED`) | [level-editor-record.md](docs/records/level-editor-record.md) | a new stage-authoring or editor workflow issue |
| Release preparation (`REL`) | [releasing.md](docs/releasing.md) | a new packaging or release qualification item |
| First-run review (`FTR`) | [2026-11-10-first-run-review.md](docs/review/2026-11-10-first-run-review.md) (frozen) | a new first-run finding |
| Code hygiene (`HYG`) | [code-hygiene.md](docs/code-hygiene.md#todo-audit-follow-ups-2026-11-12) | a new maintenance finding |
| Audio replacement | [polish-plan.md §5](docs/polish-plan.md#5-replace-the-entire-audio-set) | a missing cue hook or a mix defect; `POL#23` was accepted and `ROAD#3` waived 2026-11-05 |
| Game gaps (gap audit Class 1) | [docs/review/gap-audit.md](docs/review/gap-audit.md) (frozen) | a new finding; `ROAD#5`, `ROAD#7`, `ROAD#9`, `ROAD#10`, `GAP#4.2`, `GAP#5.1`, `GAP#L9` and `GAP#L11` were accepted or waived 2026-11-05 (no translation language chosen) |
| Backstory build | [backstory.md, Building it](docs/backstory.md#building-it) | a missing or regressed story beat; pop, sigh and chair integration are complete |
| Design process (`DES#1`-`DES#4`) | [design-process.md](docs/design-process.md) | a new story, persona or journey, or a check gap a later trace finds; `DES#4`, the code re-review, was the last (2026-11-03) |
| Closed engine reports | [engine-reports.md, Closed](docs/review/engine-reports.md#closed) | a pin bump that answers a live report and leaves a workaround to delete |
| Feature-roadmap increments 1–5 | [feature-roadmap.md](docs/feature-roadmap.md) | a sixth increment, or a regression from the `ROAD#2` session |
| 2026-09-26 review fixes | `docs/review/2026-09-26-*.md` (frozen) | a new review round |
| Splatoon borrowings (no live score, random pairs) | gap audit 1.1, 2.1; [`ROAD#8`](docs/records/feature-roadmap-record.md#more-team-palette-pairs-road8) | only the author reversing the decision; `REV#14` (2026-11-13) took the two exempt pairs out of the roll and kept the random-pair model |
| Startup content validation | gap audit 8.1, `game/config/content_validation.cpp` | a content kind added without validation |
| Content pipeline | [Text scope](docs/menu-presentation.md#remaining-text-slices-gap84), [art/content policy](game/art/README.md#runtime-content-separation-gap86) | a new authored text role or accepted runtime-content requirement; the scoped `GAP#8.4` extraction is complete |
| Code TODO/FIXME markers | `game/`, `editor/`, `scripts/`, `cmake/` | a new marker, which should be a row here instead |
| OOP showcase (`OOP#1`) | [oop-guide.md](docs/oop-guide.md) | a new hierarchy, extension point or registration the guide no longer describes; never a request to flatten one. Sub weapons and [Add a sub weapon](docs/oop-guide.md#add-a-sub-weapon) were added 2026-11-12 |
| Feel and feedback (`POL`) | [polish-plan.md §8](docs/polish-plan.md#8-further-improvements-to-prototype); [Movement Course](docs/arenas/movement-course.md) | a new feel or feedback defect; `POL#3`, `POL#18`, `POL#19`, `POL#38`, `POL#39` and `POL#45` were accepted or waived 2026-11-05, and `POL#49` (Reduce effects from Windows on a fresh save) was built 2026-11-13 |
| Movement Course icon (`ED#6`, retired) | [level-editor.md](docs/level-editor.md#movement-course-icon-ed6-retired) | an accepted screen actually displays stage icons; current Stage Select uses a live preview |

---

## How to read this file

Rules for writing it: read them before editing a row, not before picking one.

**This file is an index, not a work order.** One row per open item: an id, a status, two grades,
one clause and a pointer. Why an item matters, its repro, its design and its acceptance belong in
the owner; a second copy here goes stale unnoticed.

1. **A row leaves this file in the same commit that finishes it.** Update the owner (for a live
   doc) and delete the row; no closed rows stay here. An emptied section becomes one line under
   [Areas with no open rows](#areas-with-no-open-rows).
2. **A live owner is the source of truth for status.** For rows owned by a review marked frozen,
   record status here and close it in the commit that finishes the work. Keep the review as written.
3. **When part of an item lands, replace the clause with what's left;** don't append to it. Keep a
   row under about 350 characters.
4. **New work starts in an owner.** Add it to the doc it belongs to (the polish plan, the
   backstory, the ledger, the console's Not done), then give it a row here. Engine work belongs
   in Labrador; what this repository owes it is a report in the ledger.
5. **Keep NOW in sync with the rows.** Update author calls as `DECISION` rows change. The author
   sets the order of work, and completed items leave the list.
6. **Keep readiness honest.** `OPEN` needs a concrete local next step in its owner. A human
   acceptance session is `DECISION`, a named dependency is `BLOCKED`, and a broad capability
   wishlist stays `UNSCOPED` or `DEFERRED`. Implementation does not close a human review gate.

**`id`:** a stable handle, not an order; a retired id is never reused. Gap-audit rows keep the
audit's own section number (`GAP#4.2`, `GAP#D3`, `GAP#F8`), ledger rows the report number
(`ENG#23`); the rest are `PREFIX#n` by owner: `STORY` backstory, `POL` polish plan, `ED` level
editor, `ROAD` feature roadmap or the feature's own guide, `DBG` developer console, `HYG` code hygiene,
`OOP` OOP guide, `DES` design process, `REV` the 2026-11-10 project review, `FTR` the
2026-11-10 first-run review, `REL` the release guide, `PIN` the ledger's client work for an engine pin,
`DOC`/`CI`/`TOOL` the named file.

**`status`**, a closed list:
- `OPEN`: ready to work.
- `DECISION`: the next step needs the author: a call, files only they can supply, or their
  hardware (a pad, a clean PC). Always named in NOW.
- `BLOCKED`: waits on another row, named in the clause.
- `DEFERRED`: paused by priority; its owner's condition applies.
- `UNSCOPED`: noticed, never examined. For the 2026-11-10 review rows it means examined there
  but never designed.

**`sev`**, the cost of leaving it open, not difficulty:
- `CRIT`: wrong or undefined behaviour today, or blocking the head of the queue.
- `HIGH`: a visible defect, or a missing piece the current aim depends on.
- `MED`: a real gap, but bounded or latent.
- `LOW`: housekeeping, doc debt, convenience.

**`size`:** engineer-hours: `S` ≤2 h · `M` 2–6 h · `L` 6–20 h · `XL` >20 h.

**Out of scope for rows:** findings that hold the game to the engine's T11 ("flatten the
hierarchy", "make it a variant") are misfiled (AGENTS.md), and a missing-bank silent fallback is correct.

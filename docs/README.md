# Documentation

What is in `docs/`, grouped by what you would come for. Open work is indexed in
[TODO.md](../TODO.md), and each row there points to the doc that owns it. The
[README](../README.md) covers playing and troubleshooting. The
[development guide](development.md) covers building and checks, and the
[release guide](releasing.md) covers preparing and publishing a Release ZIP.

## Players

| Doc | What |
|---|---|
| [HOW-TO-PLAY.txt](HOW-TO-PLAY.txt) | current source-build player guide, covering startup, controls, settings and removal. Each Release ZIP includes its own version beside the executable |
| [crt-trial.md](crt-trial.md) | the optional CRT setting in current builds, its restart behavior and renderer qualification |
| [If something goes wrong](../README.md#if-something-goes-wrong) | help with startup, downloads, controllers and building; where to report an error |
| [level-editor.md](level-editor.md), [level-format.md](level-format.md) | building and sharing a stage of your own; the editor currently needs a source build |
| [backstory.md](backstory.md) | why the arena is an unsaved picture in a paint program |

Everything below is maintainer material: code, development tools, design
records and reviews. The open-work index is [TODO.md](../TODO.md).

## Reading the code

| Doc | What |
|---|---|
| [CONTRIBUTING.md](../CONTRIBUTING.md) | contribution workflow, the game/engine boundary and reporting a bug |
| [architecture.md](architecture.md) | the directory map, dependency direction, services, state stack, builders and startup data |
| [oop-guide.md](oop-guide.md) | the class hierarchies as an OOP example, one shot from input to score, adding a weapon or a scored object |
| [failure-reporting.md](failure-reporting.md) | how `wWinMain` reports an escaping exception |
| [code-hygiene.md](code-hygiene.md) | maintenance scopes and records for the `HYG` rows and most `CI` rows |

## Using the tools

| Doc | What |
|---|---|
| [development.md](development.md) | source builds, acceptance, packaging, engine pin, audio and repository history |
| [Scripts index](../scripts/README.md) | build, validation, capture and research commands and where they write evidence |
| [releasing.md](releasing.md) | clean candidate checks, publication steps and release records |
| [Shipped v0.1.0 package check](review/2026-11-15-shipped-package-qualification.md) | the 2026-11-15 published ZIP inspection and isolated startup evidence, with its acceptance limits |
| [debug-console.md](debug-console.md) | the Debug-only console, debug menu, launch arguments, live tuning, bots, record and play, scripts: the reference |
| [shader-playground.md](shader-playground.md) | compare CRT monitor presets and other full-screen looks in Debug, adjust their parameters and edit the game-authored HLSL shader |
| [debug-console-record.md](records/debug-console-record.md) | how each `DBG` row was done or why it waits, and `CI#1` |
| [level-editor.md](level-editor.md) | `ColourWarsEditor.exe`, the desktop level editor |
| [level-editor-record.md](records/level-editor-record.md) | how each `ED` slice was built and checked: the 2026-10-28 shortlist and the `ED#7`-`ED#27` backlogs |
| [level-format.md](level-format.md), [level.schema.json](../game/contracts/level.schema.json) | the level file format and its schema |
| [gameplay-tuning.md](gameplay-tuning.md) | `tuning.json`: its key rules, tool angles and accepted ranges, the headless balance runner (`TOOL#1`-`TOOL#3`) and the two-bot team measurement (`REV#22`) |
| [menu-presentation.md](menu-presentation.md) | `presentation.json`'s menu geometry, artwork and text |
| [localisation.md](localisation.md) | locales: the overlay files, what they may change, fallback, font coverage and numbers |

## Design and direction

| Doc | What |
|---|---|
| [feature-roadmap.md](feature-roadmap.md) | features, release and hardware acceptance; scopes most `ROAD` rows |
| [polish-plan.md](polish-plan.md) | the presentation, game-feel, audio and arena plan and its accepted art rules; scopes the `POL` rows |
| [design-process.md](design-process.md) | personas, user stories and journeys (`DES` rows) |
| [backstory.md](backstory.md) | the fiction: a grey, unsaved picture with one palette slot |
| [audio-inventory.md](audio-inventory.md) | the sound inventory and direction behind the replacement bank |
| [level-design-research.md](level-design-research.md) | combat-map research that led to Crossfeed |
| [classic-paint-research.md](classic-paint-research.md) | what the old Microsoft paint programs could draw, for the art rules |
| [drawing-mistakes-research.md](drawing-mistakes-research.md) | whether the art should carry deliberate mouse-drawing mistakes, and the human tests that decide which |

## Arenas

| Doc | What |
|---|---|
| [crossfeed.md](arenas/crossfeed.md) | Crossfeed, the accepted reference arena |
| [press-tower.md](arenas/press-tower.md) | Press Tower, the accepted King of the Hill arena |
| [turbulence.md](arenas/turbulence.md) | Turbulence, its accepted slab trial and the mover, gate, ferry and lift comparisons |
| [sluice-works.md](arenas/sluice-works.md) | Sluice Works, the Random paint-gate arena, its two routes and play-review evidence |
| [close-quarters.md](arenas/close-quarters.md) | Close Quarters, the first playable blockout |
| [movement-course.md](arenas/movement-course.md) | the Movement Course and its stations |

## Polish increments

Each records one implemented presentation or feel increment: what changed,
how it was checked and what is still open.

| Area | Docs |
|---|---|
| Camera, movement and frame pacing | [foundation](polish/polish-foundation.md), [movement feedback](polish/polish-feedback.md), [movement contact](polish/polish-movement-contact.md), [view shake](polish/polish-view-shake.md), [frame pacing](polish/polish-frame-pacing.md), [reduced effects](polish/polish-reduced-effects.md) |
| Figures, tools and paint | [painter](polish/polish-painter.md), [tools](polish/polish-tools.md), [paint effects](polish/polish-paint-effects.md), [weapon feedback](polish/polish-weapon-feedback.md), [combat feedback](polish/polish-combat-feedback.md), [blocked shots](polish/polish-blocked-shots.md), [aim marker](polish/polish-aim-marker.md), [terrain](polish/polish-terrain.md) |
| Match presentation | [HUD](polish/polish-hud.md), [countdown](polish/polish-countdown.md), [monitor scenes](polish/polish-monitor.md), [closing and reveal accents](polish/polish-match-accents.md) |
| Menus | [main menu](polish/polish-main-menu.md), [pause menu](polish/polish-pause-menu.md), [results](polish/polish-results-menu.md) |
| Retired workshop studies | [style candidate](polish/polish-style-reference.md), [native-pixel kit](polish/polish-style-kit.md), [playable comparison](polish/polish-playable-kit.md), [refinement](polish/polish-refine.md) |

## Closed records

[records/](records/) holds closed historical records split out of the live
manuals (`REV#18`):

| Record | Split from |
|---|---|
| [code-hygiene-record.md](records/code-hygiene-record.md) | [code-hygiene.md](code-hygiene.md) |
| [debug-console-record.md](records/debug-console-record.md) | [debug-console.md](debug-console.md) |
| [engine-reports-closed.md](records/engine-reports-closed.md) | [review/engine-reports.md](review/engine-reports.md) |
| [feature-roadmap-record.md](records/feature-roadmap-record.md) | [feature-roadmap.md](feature-roadmap.md) |
| [level-editor-record.md](records/level-editor-record.md) | [level-editor.md](level-editor.md) |
| [menu-presentation-record.md](records/menu-presentation-record.md) | [menu-presentation.md](menu-presentation.md) |
| [polish-plan-record.md](records/polish-plan-record.md) | [polish-plan.md](polish-plan.md) |

## Reviews

[review/](review/) holds records, frozen as written, and the live
[engine-report ledger](review/engine-reports.md). The 2026-08-11
[gap audit](review/gap-audit.md) supplies the `GAP` IDs. The
[2026-10-30 architecture review](review/2026-10-30-architecture-review.md), the
[2026-11-05 code hygiene review](review/2026-11-05-code-hygiene-review.md), the
[2026-11-10 project review](review/2026-11-10-project-review.md) (`REV`) and the
[2026-11-10 first-run review](review/2026-11-10-first-run-review.md) (`FTR`)
record their findings as of those dates. [TODO.md](../TODO.md) gives their
current status and points to any live scope. The directory also holds the three
2026-09-26 fix records ([fixes](review/2026-09-26-fixes.md),
[follow-up fixes](review/2026-09-26-follow-up-fixes.md) and
[gameplay/input/layout fixes](review/2026-09-26-gameplay-input-layout-fixes.md)),
the five 2026-11-15 records
([first-match flow](review/2026-11-15-first-match-flow.md),
[first-match guide](review/2026-11-15-first-match-guide.md),
[local duel results](review/2026-11-15-local-duel-results.md),
[quick-match prototype](review/2026-11-15-quick-match-prototype.md) and
[shipped-package qualification](review/2026-11-15-shipped-package-qualification.md)),
and the [hidden-window-resize request and
exhibit](review/hidden-window-resize/README.md)
([sanitized request](review/hidden-window-resize/sanitized-request.md), `ENG#23`).

`images/` holds the screenshots and clips the docs embed.

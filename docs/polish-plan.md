# ColourWars polish and level-design plan

Status: implementation started on 2026-10-08. Camera/movement foundations and a
takeoff/landing feedback prototype are implemented. The superseded workshop
kit and its runtime comparison were retired on 2026-10-15; the historical
style studies and authored Movement Course route trials remain. The Paint.exe art
rules are accepted as of 2026-10-15. Initial braking, released-aim and route
policies (`POL#4`) and stronger takeoff/landing puffs (`POL#5`) are implemented;
their values remain tunable. Production artwork remains open; movement feel and
the arena choices were accepted by the author on 2026-11-05 (below).
Direction agreed on 2026-10-08. Source baseline: game revision `9d35ad1`.

First increment: resolution-independent camera framing, configurable jump buffering
and ledge grace, and an explicitly selectable Movement Course (excluded from Random).
See [implementation and evidence](polish/polish-foundation.md) and
[course routes and remaining trials](arenas/movement-course.md).

Second increment: [movement feedback and evidence](polish/polish-feedback.md), plus
[the workshop style candidate and grid/framing study](polish/polish-style-reference.md).
The generated reference is concept art, not a runtime atlas or accepted arena.

Third increment: [editable workshop kit and framing evidence](polish/polish-style-kit.md).
That increment retained the kit as a separate art study.

Fourth increment: [playable workshop comparison and evidence](polish/polish-playable-kit.md).
That historical increment offered original, rotating-tool and authored-tool
presentation, animated team masks, hands, badges and native tiled terrain.
Its runtime comparison was retired on 2026-10-15.

Fifth increment: [workshop refinement and course trials](polish/polish-refine.md).
It changed the arms to fixed-length bones, added hysteresis to posed-tool
direction changes, and moves larger light badges behind the head. It lifts
dark-team masks to a luminance floor. It shows that standing contact is
pixel-flush, retains the Movement Course route trials as CI acceptance, and
captured feedback on and off while the camera moved. Its workshop candidates
have since been retired; movement feel was accepted as built on 2026-11-05.

Direction changed on 2026-10-09: the author chose **Paint.exe Maximalism**
(crude, mouse-drawn box-head figures, embraced deliberately) over the workshop
pixel-art kit, which the second to fifth increments above built and which is
now superseded. On 2026-10-15 the author confirmed all five round-2 picks:
Zoom 400% values, Tool Props terrain, airbrush cast shadows, a black keyline
under paint, and figure variant E with a head accent for teammates. These are
the accepted rules in §1. Gameplay style comes first, UI after; where this
plan says pixel art below, read Paint.exe Maximalism. The author also chose to
retire the workshop kit on 2026-10-15 (`POL#2`): its comparison modes, F8 binding,
runtime/source atlas, build/check scripts and dedicated cases are removed.
Historical images, clips and study records remain, with sources in Git history.

The theme, picked on the same style board, is a grey, unsaved picture with one
palette slot left and two team colours fighting for it. [The backstory](backstory.md)
records it, and its build on 2026-10-12 and 13 delivered the respawn redraw,
grey scenery with each team on its own half, the opening (monitor, person,
preview flicker, undo, leaving, push through the glass; A, B or Start skips; a
quick rematch), the reveal (back into the monitor, the person hovers each
colour, clicks the winner, the coverage shows and the person leaves, or closes
the program when nobody painted) and the figures acting. Solo practice skips
both ends, and the results page keeps the team bars, headline, contributions
and artwork visible after the reveal.
Its accepted pop, sigh and chair-creak sounds are integrated as of 2026-10-15.
Open work and its order are in [TODO.md](../TODO.md).

**The author's calls of 2026-11-05.** Every open decision this plan owned was
accepted as it stood, except where noted: the Turbulence slab trial and Press
Tower joined Random in place of the original Turbulence and King of the Hill
(`POL#21`, `POL#31`); paint underfoot ships on (`POL#30`); fractional display
scaling is kept (`POL#34`); the low-paint cue, cursor marquee, footer-band
overlaps, practice workshop, P3 movement, five-tool values and audio mix stand
at their current values and are no longer provisional (`POL#38`, `POL#39`,
`POL#45`, `POL#19`, `POL#3`, `POL#27`, `POL#23`). The attended checks that
could not be run were **waived by the author on 2026-11-05 and not performed**:
the finish review and fresh-player observations (`POL#24`), the physical-pad
sessions (`POL#18`, the pad half of `POL#3`), the performance captures and
hardware baseline (`POL#25`), and the startup captures for Labrador (`GAP#5.1`).
Arena selection cleared `POL#16` for a later art pass.


> Closed historical records were split to [Polish plan closed records](records/polish-plan-record.md) (`REV#18`).

## Goal and direction

Make ColourWars look and play like a finished local multiplayer paint game,
with a distinctive, consistent art style and levels designed around movement,
painting and encounters. The first deliverable is one complete, polished match
that establishes the standard for the rest of the game.

The quality target is a good, deliberately crafted indie game: cohesive art,
responsive controls, distinctive tools, thoughtful levels and convincing detail
throughout an ordinary play session. Functional completeness is one part of that
standard; finish also requires iteration on timing, transitions and personality.

The user's direction is explicit:

- Use a consistent art style throughout the game (pixel art as first given;
  Paint.exe Maximalism since 2026-10-09).
- Replace the generic character of the newer weapon designs with distinctive
  paint tools, designed together with their wielders and firing animations.
- Add substantial environmental and background detail, depth and identity.
- Design better levels as well as improving their artwork.
- Improve both visual presentation and game feel.
- Replace every existing sound effect and music track. The user has identified
  copyright concerns and considers the current audio unsuitable for the game.
- Add small, expressive feedback effects to ordinary actions, especially jumping
  and landing, so movement and interaction feel tactile as well as responsive.
- Give quiet moments life too: for example, a paint droplet should occasionally
  form at the muzzle and fall while the player stands still. Treat these small
  details as part of the intended quality level throughout the game.

Aim for expressive characters, satisfying liquid paint and places that feel
constructed and inhabited. Detail should communicate materials, function and
history while keeping players, projectiles and painted surfaces easy to read.

### What the indie-game standard means in practice

- Moving, jumping and painting in an otherwise empty room should be enjoyable.
  Review control response, poses, contact, sound and recovery together.
- Tools should communicate their materials and working mechanism. Liquid sloshes,
  paint beads, a hose follows movement and a roller turns against the ground.
- Ordinary actions need a complete visual phrase: an immediate response, a clear
  action/contact and a small recovery or settling motion. Let new input interrupt
  decorative poses so animation never makes the controls wait.
- Quiet scenes should feel inhabited through occasional, purposeful motion.
  Reserve the strongest contrast and movement for information needed during play.
- The finish must hold through transitions: start and stop firing, land and move
  again, empty and refill, die and respawn, pause and resume, finish and rematch.
- Visual and audio style, timing and level readability need human review at playing
  size. A checklist of implemented effects does not establish the quality target.

Small details should reinforce ColourWars' identity as a messy contest with physical
paint tools. Choose them for material, weight, state or personality, and evaluate
how they work together in the reference match.

## Starting point

This plan comes from current source and the retained 2026-10-08 validation
captures. It does not establish how the game feels on physical controllers;
fresh two- and four-player playtests are part of the work.

Useful work already exists: explicit joining, reconnect pause, palette options,
labelled HUDs, controls cards, stage previews, saved settings, best-of sessions
and per-player paint contribution. Build on those systems.

At the source baseline, the visible gap was consistency and depth: the textured menu, shaded weapon art,
simple characters and largely flat arena geometry speak different visual
languages. The gameplay code also offers concrete polish opportunities:

- Camera framing followed pane pixels at scale 1, so changing
  resolution changes the amount of world visible.
- Jumping required a press while grounded; there was no jump buffer or short
  grace period after walking off a ledge.
- Damage reduces health and plays a sound, with little visual response. Death
  removes the character, and respawn restores it at its spawn.
- All five projectile types use the same animation, despite different behaviour.
- Surface splashes and the animated results reveal already exist, but need the
  same art and feedback treatment as the rest of the game.

The private legacy audio bank has been retired from live content and packaging.
The accepted distributable replacement set now supplies the game's existing
audio bindings; [NOTICE](../NOTICE) records its sources. The in-game mix was
accepted as it stands on 2026-11-05 (`POL#23`), with a silent fallback when the
bank is missing.

Relevant implementation references:
[player](../game/objects/player/player.cpp), [camera and match flow](../game/objects/level/level.cpp),
[tuning](../game/content/tuning.json), [presentation](../game/content/presentation.json),
[weapon artwork](../game/art/README.md), [level editor](level-editor.md) and
[completed feature increments](feature-roadmap.md).

## Development order (2026-10-17)

The author set the order of the remaining work and clarified the map / tuning
sequence on 2026-10-20. The completed art-stage approval remains in force; the
research, new-map implementation and tuning can proceed without another
approval gate. A style lock is a
working baseline for the next iteration, not a permanent freeze on art or tuning.

1. **Establish the gameplay art style (approved for this stage, 2026-10-20):**
   the painter and tools (`POL#7`), the player and shot cues (`POL#14`) and the
   material, prop and background kit (`POL#9`), judged in the current arenas.
   The author has seen and approved the implemented treatment for this early
   development stage, with the explicit qualification that nothing is final.
2. **Research, create a new map, then tune movement and weapons together.**
   Record primary-source comparisons, concrete level examples and transfer
   limits before choosing values ([research](level-design-research.md)). Create
   an original new map (`POL#17`) with the current movement and weapon baseline;
   refining the preserved CQ draft does not replace this deliverable. Measure
   intended routes, score geography, spawn approaches, firing breaks and panes.
   Once it is playable, tune movement (`POL#3`) and all five tools (`POL#27`)
   together against that map and Movement Course: scale, exposure, projectile
   speeds/ranges/arcs, cadence, painting and recovery. Iterate geometry when
   observations identify a layout issue. Fit the approved kit and inspect
   1-4P/heavy-paint composition. Reference-arena acceptance follows actual play;
   then apply the process to the other arenas (`POL#21`). The author accepted
   the current values on 2026-11-05; later level and art work may still retune them.
   **The author accepted Crossfeed as the reference arena on 2026-10-25**
   ([record](arenas/crossfeed.md#author-arena-acceptance-2026-10-25)); its
   unreviewed spawn-pressure and readability checks moved to `POL#24`, which
   the author waived on 2026-11-05 (not performed). On the same day the author
   accepted the current P3 movement and five-tool values and the other arena
   choices (`POL#21`, `POL#31`).

UI artwork follows the gameplay style, as before. Audio, release and engine
work are outside this sequence and keep their own rows.

**Stage approval (2026-10-20).** The author approved the current painter and five
tools (`POL#7`), player/shot cues (`POL#14`) and environment kit (`POL#9`) for this
stage. Their current-arena review rows are complete. The small-view treatment,
static landmarks and retained parallax comparison are implemented; shipped
backdrops remain static. The latest sequence opens the researched new-map pass
(`POL#17`), followed by coupled movement / weapon tuning (`POL#3`, `POL#27`). Re-check the
treatment in the new composition during that work; future iteration remains
expected. No new test matrix, device session or detailed observations are
implied by this approval. The reference-match finish review (`POL#24`) was
waived by the author on 2026-11-05 and not performed.

The [November 14 backdrops](polish/polish-terrain.md#per-arena-backdrops-pol16-2026-11-14)
for Crossfeed, Close Quarters, Press Tower and Slab Yard await the author's
real-GPU and in-play review under `POL#16`, along with the Close Quarters
centre cover decision. UI art follows later. Sluice Works joined Random on
2026-11-20 and has its own [couch play guidance](arenas/sluice-works.md#play-review).
The listening/mix choices (`POL#23`) were accepted
as they stand on 2026-11-05; the physical-pad sessions and the attended
performance/hardware acceptance (`POL#25`) were waived the same day and not
performed.

## 1. Establish the art and display rules

**Art rules accepted by the author on 2026-10-15 (`POL#1`).** Use Paint.exe
Maximalism: crude, mouse-drawn box-head figures, embraced deliberately. The
confirmed round-2 choices are:

| Element | Accepted treatment |
|---|---|
| Values | Zoom 400% |
| Terrain | Tool Props |
| Cast shadows | Airbrush |
| Paint edge | Black keyline under paint |
| Figures and teammate identity | Variant E, rebuilt from parts on 2026-10-18 with no teammate accent (below) |

These names refer to the [round-2 visual study](../game/art/references/style-board/index.html)
([original artifact](https://claude.ai/artifact/9J5kQgRMvVtXPe6r6cJ7vP), a private Claude artifact),
supplied by the author on 2026-10-15 and retained with the
[production sources](../game/art/README.md). The names do not specify numeric colours, sprite dimensions or
finished assets. The workshop kit and its pixel-grid choices remain historical
comparison evidence, rather than the production art standard.

The [classic Paint research](classic-paint-research.md) (2026-10-17) records what
Windows 3.1 Paintbrush and Paint 95/98 looked like, their tools and their pixel
facts, and lists the open decisions on making the style achievable in a real
paint program.
The author's choices from it: assets are achievable in **Windows 98 Paint**, in
24-bit colour, with at most **28 colours per level**, characters, team paint and
HUD included, and no dithering by default. The match's random team pair takes 2
slots, leaving 26 for everything else, and those 26 must work with every pair.
The author chose the greys-plus-muted-hues family, **Muted Day**, on 2026-10-18;
the palette below settles the earlier mockup question.

**Figure and level palette chosen by the author on 2026-10-18.** In the
[box-head builder](https://claude.ai/artifact/47ANdGfpipyeFa1W527cJq) (a private Claude artifact) the author
picked this build, each part a few strokes in Windows 98 Paint:

| Slot | Part | Drawing |
|---|---|---|
| Head | `h_ears` | 9x8 white rectangle with a 1x2 ear either side, level with the eyes |
| Hat | `t_cap_back` | 9x4 team-colour cap, top corners erased, brim line running 3 px past the back |
| Eyes | `tall` | two 1x2 vertical strokes, columns 5 and 9 |
| Mouth | `smirk` | 3 px line, one pixel up at its right end |
| Body | `b_overalls` | 9x9 team box, white shirt in the top 3 rows leaving two team straps, 1 px leg split in the bottom 2 rows |
| Arms | `a_stub` | 2x2 team sleeves with a black edge, 2x2 white hands, front hand one pixel forward |
| Legs | `e_tubes` | the current outlined 3 px team tubes with black boot rows |
| Teammate mark | none | |

There is no teammate mark: teammates already share the team colour, so the
bobble/antenna/fork/flag head accents are withdrawn. Characters use black,
white, the team colour and the level's dark grey only.

The level palette is **Muted Day**, the greys-plus-muted-hues family, which
settles the question above. Its 26 non-team roles:

| Role | Hex | Role | Hex | Role | Hex |
|---|---|---|---|---|---|
| keyline | `000000` | pencil_body | `9A9186` | metal_dark | `6E7275` |
| paper | `C9D3D9` | pencil_shade | `756E65` | shadow | `9CA2A2` |
| bg_far | `C3C8C0` | pencil_wood | `C9AE8C` | shadow_deep | `7E8382` |
| bg_mid | `A7B09E` | graphite | `3E3E40` | face | `FFFFFF` |
| bg_line | `8E958C` | ruler_fill | `B5AFA3` | hud_paper | `F4F2EC` |
| bg_detail | `F2F1EA` | ruler_marks | `45423E` | hud_ink | `2A2A2A` |
| ground_fill | `8C8A86` | eraser_fill | `B8958C` | highlight | `FFFFFF` |
| ground_top | `B4B1AA` | eraser_shade | `8F716A` | prop_accent | `945E52` |
| ground_shade | `6A6865` | metal_light | `B8BCBE` | | |

Six team pairs are defined in `presentation.json` (with `pink_green` and
`blue_yellow` marked `in_random: false`). The production
painter is drawn to this build ([painter](polish/polish-painter.md#the-authors-build-2026-10-18));
the Muted Day palette is applied by the [terrain kit](polish/polish-terrain.md) (`POL#9`).

Build the gameplay style first: a small reference containing a character, two
contrasting weapons, a painted platform, background materials and effects.
Inspect it at actual gameplay sizes, especially four-player split-screen. Carry
the accepted treatment into the HUD and menus after the gameplay composition
works.

Record the production details as the reference is built:

- Character proportions, weapon scale and team-colour regions.
  The in-world team cue must remain readable at four-player size.
- Palette roles: quiet background, readable terrain, distinct characters and
  bright paint. Check every supported team palette.
- Consistent world art scale, keyline weight, airbrush shading and truthful
  collision silhouettes beneath the Tool Props terrain.
- Authored world framing for each layout and behaviour at other aspect ratios.
- Display scaling, camera alignment and weapon rotation treatment while keeping
  simulation aim continuous.
- Typography and UI scaling that remain readable at the smallest supported size,
  once the gameplay style is established.

Reauthor the newer weapons and, afterwards, menu artwork to this standard. Keep
editable sources and reproducible atlas generation. The engine already exposes
point filtering and a camera helper accepting world units; use those seams and
review scale, fractional placement and rotation in motion.

**Exit condition:** one gameplay composition looks coherent in single-player and
four-player views. Slow camera movement and aim sweeps remain stable and readable
at 720p, 1080p and QHD. Record the supported scaling behaviour and any letterboxing.

### Display scaling record

**Decided 2026-11-05: keep fractional scaling (`POL#34`).** The author chose the
first candidate below, the current behaviour, so no code changed: no camera
snapping, integer cell scale or letterboxing. This source/evidence record is
based on `c030c054` (2026-10-26), with the same camera, render and presentation
paths as the qualified `87593628` native captures.

The active-gameplay camera uses
`min(screen_height / 1080, pane_pixel_width / 1280)` with the current
`presentation.json`. Two-player panes are stacked; four-player panes are
quadrants. The nominal values at the three 16:9 sizes are:

| Window | Players | Pane pixels | Gameplay scale | 4-world-unit cell, pixels | World extent |
|---|---:|---|---:|---:|---|
| 1280x720 | 1 | 1280x720 | 2/3 | 8/3 | 1920x1080 |
| 1280x720 | 2 | 1280x360 | 2/3 | 8/3 | 1920x540 |
| 1280x720 | 4 | 640x360 | 1/2 | 2 | 1280x720 |
| 1920x1080 | 1 | 1920x1080 | 1 | 4 | 1920x1080 |
| 1920x1080 | 2 | 1920x540 | 1 | 4 | 1920x540 |
| 1920x1080 | 4 | 960x540 | 3/4 | 3 | 1280x720 |
| 2560x1440 | 1 | 2560x1440 | 4/3 | 16/3 | 1920x1080 |
| 2560x1440 | 2 | 2560x720 | 4/3 | 16/3 | 1920x540 |
| 2560x1440 | 4 | 1280x720 | 1 | 4 | 1280x720 |

[PlayerCamera](../game/objects/player/player_camera.cpp) uses whole-pixel pane edges,
continuous translation and arena bounds; view shake is a separate render offset.
It adds no gameplay bars. Other aspect ratios use the same minimum: a narrow
pane can become width-limited and show more vertical world. Odd pane edges are
truncated consistently by `Viewport::pixel_rect()`. At these standard sizes,
four-player cell sizes are already integral; that alone does not align camera
translation, moving sprites or rotated tools to a pixel grid. One/two-player
4-unit columns can alternate 2/3 pixels at 720p and 5/6 at QHD as the camera pans.

Menus and HUD have separate scale rules. [MenuPage](../game/states/menu_page.cpp)
fits its 1920x1080 design to the full window, independent of player count; the
scrim covers centered surplus at other aspect ratios. The gameplay HUD uses
pane-local coordinates and `min(pane_width / 1920, pane_height / 1080)`.
Its bar positions/sizes use pane fractions, while text, padding and paper
keylines use that scalar ([InterfaceGameplay](../game/objects/level/interface_gameplay.cpp)).

| Window | Fullscreen menu / 1P HUD scale | 2P HUD scale | 4P HUD scale |
|---|---:|---:|---:|
| 1280x720 | 2/3 | 1/3 | 1/3 |
| 1920x1080 | 1 | 1/2 | 1/2 |
| 2560x1440 | 4/3 | 2/3 | 2/3 |

World materials and menu/HUD chrome use point sampling; UI typography uses
linear sampling. The renderer already truncates each projected sprite-rectangle
edge toward zero, while glyph geometry retains fractional positions/scales.
Those renderer contracts are distinct from snapping the camera. Small overview
and stage-preview paths can select miniature terrain below 0.25 camera scale;
active gameplay retains ordinary terrain, even in a narrower, lower-scale pane.
Stage Preview independently frames its authored world bounds inside its menu pane.

**Candidates the author chose between** (the first was kept):

- **Retain fractional scaling (chosen 2026-11-05):** retain the current pane coverage, world extents
  and continuous camera. The existing uneven column widths, subpixel placement
  and rotated-pixel treatment remain part of the visual review.
- **Snap the render camera to screen pixels:** retain the current scale and world
  extent, but quantize translation. For 1/2P, a screen pixel spans 1.5 world
  units at 720p, 1 at 1080p and 0.75 at QHD; for 4P it spans 2, 4/3 and 1
  world units respectively. This can stabilize camera phase;
  it does not make fractional cell widths uniform or solve moving/rotated art.
  Rendering, pointer mapping and overlays need a consistent transform, with
  continuous simulation/aim and a review of the stepped scrolling feel.
- **Integer cell scale with an inset pane:** choose the largest whole number of
  pixels per 4-world-unit cell that fits the current world extent, align the
  render camera/pane, and center the unused area as bars. This illustrative
  choice preserves world framing rather than changing the map/weapon sightlines.

| Players | Active pane at 720p | At 1080p | At QHD |
|---|---|---|---|
| 1 | 960x540 | 1920x1080 | 2400x1350 |
| 2 | 960x270 | 1920x540 | 2400x675 |
| 4 | 640x360 | 960x540 | 1280x720 |

For that integer-fit example, 1/2P retain 56.25% of each pane's area at 720p and
87.89% at QHD, with no loss at 1080p; 4P fills its panes at all three sizes.
The QHD 2P inset leaves an odd 45-pixel vertical remainder, so centered bars
need an explicit whole-pixel split. HUD, cursor and warning placement must
respect the active pane; scaling the HUD to it would also reduce its text size.
Using the full pane at those integer scales instead would change the visible
world extent. Integer grid art still does not settle arbitrary tool rotations
or linear UI text. Collision geometry must not move to hide raster artifacts.

**Evidence behind the choice.** The [POL#32 native inspection](arenas/press-tower.md#native-inspection-pol32)
retains actual 1P/4P story/overview contexts at 720p/1080p/QHD, plus clean/heavy
720p surface panes and the Press Tower 4P landing/exit captures. Two-player
entries above are source-derived. The saved captures keep their original
source/binary scopes; no new policy comparison or human motion/readability
acceptance is claimed. The source pins, exact arithmetic and reused-receipt
reconciliation are under `out/validation/todo-loop-20261025/pol34-prep-v1/`.
The author kept fractional scaling on 2026-11-05 without a separate motion/aim
sweep or 1/2/4P readability session at all three sizes; the `POL#24` finish
review and the physical-device checks that would have covered them were waived
the same day and not performed. Reopen the policy if uneven columns or subpixel
shimmer show up in play.

**Workshop retirement validation (2026-10-15):** Debug and Release build and
pass all 11 remaining consumer cases. Movement Course routes, movement feedback,
story/redraw audio and replay determinism remain covered. The registry no longer
offers `visual`, F8 has no default action, and replay v3 explicitly rejects the
old v2 schema. Acceptance runners ignore object files whose retired source no
longer exists, so an incremental build cannot link the old visual into a probe.
(Since `HYG#29` they link the `colourwars_game` library instead, which the
build archives from the current sources only.)

The hidden D3D11 movement-feedback probe passes in one/four views at 720p,
1080p and QHD, including camera pan, aim sweeps and frozen redraw. Both staged
builds and the 49-file Release ZIP exclude the workshop atlas and player visual;
the ZIP retains the unchanged accepted sound bank. Isolated Debug and extracted
Release startup pass with the real bank and separately without it, using a
system-only PATH and graceful close. The driven console phase-4 check passes
the six-PNG feedback review, station tour, bots, binds/history across relaunch,
live-console input and perf overlay. Evidence is under
`out/validation/workshop-retirement/` and `out/acceptance/`. These checks retain
the current presentation; they do not accept new Paint.exe production art or
replace human movement/audio/pad review.

## 5. Replace the entire audio set

This is a full replacement of music and sound effects, with a coherent sound
direction suited to ColourWars. No existing track, sample, loop or sound cue is
accepted as final content. Address the user's copyright concerns and the poor fit
of the current audio together; new audio must also improve the experience.

Start the inventory and sound direction alongside the visual reference. Integrate
replacement movement, sprayer, roller, UI and match audio into the first polished
match, then complete the remaining weapons and arenas before final acceptance.

### Inventory and production

The inventory, the new cue list and a proposed sound direction are in
[audio-inventory.md](audio-inventory.md) (2026-10-14); the direction is accepted.
The [complete production set](audio-inventory.md#7-pol22-production-candidates)
now has retained sources, per-wave provenance, reproducible exports and an
isolated bank. The author accepted the set on 2026-10-14, closing POL#22.
The 2026-10-15 [runtime migration](audio-inventory.md#9-runtime-migration-and-remaining-integration)
replaces all existing audio bindings and includes the story cues and separate
countdown beats/GO. The author accepted the gameplay mix and the current hooks on
2026-11-05, closing POL#23; ROAD#3's in-game audio acceptance was waived the same
day and not performed.
The movement increment adds impact-scaled landing variants, distance-driven
footsteps and reversal skids with per-player repetition limits. Respawn redraws
now have separate pause-aware pen loops per player, and exposed painted support
selects wet step/landing variants within the same movement budgets. The
listening mix was accepted as it stands on 2026-11-05 (POL#23). The menu-feedback increment adds
distinct unready and pending SFX-volume previews, shared match/pause pad
lost/back cues, and a completed-series cue. The shared resume count-in now uses
the accepted `ui.count_in` beat. The accepted results coda and each arena's
ending sting are integrated. Arena music now fades in, fades under its ending
sting and ducks through pause/reconnect/settings and the resume count-in.
Menu music now has one owner across setup and nested settings; menu/results
entry and exit fades preserve their outgoing page until the handoff. Optional
detail cues were not added: the author accepted the current set on 2026-11-05,
and the listening pass was waived (`ROAD#3`), not performed.

- Inventory every source wave, bank entry, loop instance and runtime reference,
  including tuning, presentation, level music and any code-selected cues. Give
  each old item an explicit replacement or retirement entry; cover unused legacy
  entries too so they cannot accidentally return in the finished bank.
- Cover title/menu music, each arena's music, countdowns and results; menu and
  confirmation sounds; jump, land, footsteps, skid, hurt, elimination and respawn;
  every weapon's firing/loop/stop sounds; paint impacts and paint supply feedback.
  Assess quiet tool/room details individually; a visual idle accent need not make
  a sound, and frequent decorative cues must not compete with useful feedback.
- Develop a sound palette with tactile liquid paint, distinct tool mechanisms,
  readable movement cues and music that supports the match's energy. Audition
  candidate music and effects together. Pixel art does not by itself require
  every sound to be a chiptune or synthetic beep.
- Produce original recordings/compositions or obtain assets with documented
  permission for the intended use and distribution. Record creator/source,
  licence or permission, attribution requirements and modifications for each
  asset. Include permission to redistribute source files if those are committed.
- Retain editable production sources and reproducible export/bank steps. Set
  practical file-size and format targets, trim silence, create clean loop points
  and author consistent gains without flattening each weapon's character.

### Integration, mix and distribution

The replacement bank definition, verified bank build, staging, runtime references
and release asset list are integrated. Only the accepted set can supply the live
bank or package; private legacy files are excluded regardless of timestamps.
README, NOTICE and repository instructions describe this workflow. All 103
accepted masters were initially packed into the bank; the live set now ships
108 XWB waves in `paint_exe.xwb` plus 7 streamed Ogg Vorbis music tracks in
`game/content/music/*.ogg` (115 WAV masters total). Inclusion does not mean every new cue has a
gameplay trigger yet. The author accepted the current hooks on 2026-11-05; any
further hook in
[audio inventory §9](audio-inventory.md#9-runtime-migration-and-remaining-integration)
is new work and keeps looping/stoppable voices in the existing audio lifecycle.

Retain the optional-bank fallback for missing audio and keep gameplay understandable
when muted. The finished release should include the new distributable audio;
silence is a fallback rather than completion of this workstream.

Mix and audition at one, two and four players. Limit overlapping repetitive
impacts and footsteps, distinguish weapon voices, and keep music below useful
action cues. Verify smooth loops/stops, music/SFX controls, muting, focus loss,
pause/resume, reconnect and scene transitions without stuck loops or sudden peaks.

**Exit condition:** every legacy audio item is replaced or retired, every required
new cue has a documented distributable source, and the extracted release plays the
new music and effects without depending on private files. The absent-bank fallback
still works. Complete a listening pass on the reference match and full multiplayer
mix; copyright provenance alone does not establish sound quality.

## 8. Further improvements to prototype

The following candidates extend the plan after another source review on
2026-10-08. They are design hypotheses, not implemented features or additional
requirements for every milestone. Fold the small experiments into the relevant
passes above; promote them to production work when observation supports them.
Keep the first polished match as the next deliverable.

### Mouse-cursor visibility (`POL#39`)

**Prototyped 2026-10-27, reported by the author the same day; accepted as built
on 2026-11-05.** The small white Windows cursor was easy to lose during play.
While a keyboard/mouse human is in the match, the window has the mouse and the
pointer is inside it, `Level` now draws a hollow Paint.exe marquee centred on
the pointer's hotspot in its final full-screen pass, under the system cursor:
an ink frame, a white rim and an inner ink line, open in the middle so the aim
point stays visible. It reads the same client position aim does and changes
nothing about aim. It is steady, so Reduce effects keeps it unchanged, and it is
drawn once in window space whatever the 1/2/4-player layout.

`presentation.json.hud.cursor_marker` holds the enable flag, ink/paper colours
and the size and widths in window pixels at 1080 lines (44, 3 and 2), rounded to
whole pixels as the window scales. Startup requires opaque, distinct
colours and at least half the marquee left open. Debug Crossfeed launches with
a scripted pointer show it over pale sky and mid-grey walls at 2P and 4P.

The marquee follows the last polled position, so it can trail the hardware
cursor by about a frame while the mouse moves fast. **Decided 2026-11-05:** the
author accepted the marquee as built, including that trail, with the shipped
size (44) and colours; they are no longer provisional. No separate in-play
review over pale, dark and painted scenes at 1/2/4P was held. No minimum size
was set: the reader's open-half rule uses authored widths, so a marquee of size
13 or less could still close over the pointer once widths round up to a pixel
([`POL#44` finding](#cursor-marker-acceptance-case-pol44)); that matters only if
someone shrinks the shipped size.

### Cursor-marker acceptance case (`POL#44`)

**Done (2026-10-29).** The marquee now has a CPU acceptance case,
[`cursor_marker`](../scripts/acceptance/cursor_marker.cpp), in the default
`run-acceptance.ps1` list. It creates no device and passes under
`-Preset x64-debug` and `x64-release`.

The code change is access only. `Level::cursor_marker_visible` moved to the
public section unchanged. The frame arithmetic moved out of
`draw_cursor_marker` into the pure static
`Level::cursor_marker_frames(look, at, window_height)`
([level_draw.cpp](../game/objects/level/level_draw.cpp)). It returns the three
`CursorMarkerFrame`s (outer ink, paper rim, inner ink) as box, edge width and
colour, and `draw_cursor_marker` draws the same four edges per frame from it in
the same order. Drawing is unchanged.

The case checks:

- **Visibility.** 229 checks on real Movement Course Levels at 720, 1080 and
  1440 lines. A keyboard/mouse human is placed in each participant slot (P1 to
  P4) beside pads and bots, with pads in sparse slots. The pointer is inside at
  the centre and at all four corner pixels, and outside one pixel past each
  edge. The case also checks unfocused, presentation disabled and re-enabled,
  pads only, a pad with only bots, and a Level built with no mouse.
- **Geometry.** 45 marquees: the shipped look and the widest accepted looks
  (size 96 with ink 8, or paper 8), each at 720, 1080 and 1440 lines and five
  hotspots including the window corner. Every edge and width is a whole pixel
  at least one pixel wide. Each frame is square, centred on the hotspot and
  flush inside the one outside it. The hollow centre is at least 2 px and
  contains the hotspot. The 1080-line sizes equal the presented values.
- **Presentation refusals.** 25 malformed `cursor_marker` variants are refused,
  and each error names the section. They cover: each field missing; text, zero
  or negative sizes and widths; a numeric `enabled`; size above 96; each width
  above 8; less than half open, including exactly half; translucent ink or
  paper; ink equal to paper; and unreadable ink. Five boundary variants still
  load: shipped, size 96, ink 8, paper 8 and disabled.

**Finding, not acted on.** The reader's open-half rule uses the authored
widths, but drawing rounds each width up to at least one pixel. A very small
accepted marquee can therefore close or invert at some heights. Sweeping sizes
in 0.5 steps and widths in 0.25 steps, the largest such accepted size is 13
(for example size 3.5 with 0.25 widths). The shipped 44 and every size above 13
stay open. The `POL#39` decision (2026-11-05) kept the shipped size and set no
minimum, so this case checks the shipped and largest looks only.

The case does not decide the marquee's look, size, colours or one-frame trail;
the author accepted those as built in `POL#39` on 2026-11-05.

### Footer band over the overlay papers (`POL#45`)

**Decided 2026-11-05: both overlaps are intended.** The author accepted the
footer band over the Pause, End and Results papers and the practice Pause focus
cards reaching into their neighbours as they are; nothing changes. The record
of what was found follows.

Found 2026-10-30 while putting menu geometry in one place (`HYG#37`, see
[code-hygiene.md](records/code-hygiene-record.md#menu-page-geometry-in-one-place-hyg37)).
`MenuPage::draw_chrome` draws the footer band from `menu_style.chrome.footer_y`
(960) to the bottom of the 1920x1080 design on every page, including the pages
drawn over a match. The Pause and End papers are 900 tall and centred on the
whole design, so they reach y 990, and the Results paper (860 tall) reaches
970: the band covers their bottom 30 and 10 pixels. The menu pages' papers are
centred above `footer_y` instead, and nothing in the reader or validators
relates the overlay boxes to it. This is measured from `presentation.json` and
the code, not yet looked at in a capture.

The question was whether that overlap is intended; the author said yes on
2026-11-05. Had it not been, the choices were shorter overlay papers, centring
them above the footer as the menu pages are, or not drawing the band over a
match; each is a `presentation.json` or one-function change in
[menu_geometry](../game/config/presentation/menu_geometry.h), plus a validator rule that keeps the
chosen relation.

A second overlay question, found 2026-10-31 while making the validator check
the practice Pause layout: practice Pause put its five rows (Resume, Tool,
Restart, Options, Quit) 96 pixels apart (0.8 of the 120 row spacing), but a
shipped item's focus card is 113 tall (77 text plus 2 x 18 focus padding), so
neighbouring focus cards overlap by 17 pixels. Only one card is drawn at a time,
so the overlap shows only as a focused card reaching into its neighbours' text.
The validator checks the practice rows against the paper only, because the
normal row rule would refuse the shipped file. The author accepted that as
intended on 2026-11-05, so the validator keeps its paper-only practice check.
The addition of Sub brought the paper to six rows. [Practice Pause](arenas/movement-course.md#try-each-sub-from-practice-pause-road48).
Changing it later means widening the spacing, shrinking the padding for that
page or dropping a row, with the validator taking the row rule.

### Muted-play cue audit (`POL#47`)

**Done (2026-11-12), as a desk audit.** The question was whether a player with
the sound off loses game information. The finish review lists "crowded effects
and muted audio" under combat readability ([§7](records/polish-plan-record.md#7-acceptance-and-delivery)),
but that review (`POL#24`) was waived on 2026-11-05 and not performed, and the
audio inventory had no column for a visual counterpart.

The map is now [audio inventory §4.6](audio-inventory.md#46-muted-play-the-visual-counterpart-of-each-cue):
every cue the game plays, with the line that plays it and what is drawn
instead. The state cues all have one: dry fire has the white cross and the aim
marker's cross, recovery the team bead, sniper readiness the aim marker's
chevron, low paint the blinking tag and tank (`POL#38`), the closing seconds the
closing-clock card, a lost pad the **Controller lost** pause, and the countdown
and count-in their cards. Time up rests on the camera's pull back and the clock
running out, and the author declined a time-up banner (`REV#41`, 2026-11-13);
the shooter's side of a hit is `REV#37`. Both are cited there, not filed again,
and the declined `player.hit_confirm` (`POL#23`) is not reopened.

Two cases have no counterpart, and the audit files neither: sniper readiness
for a seat that has turned **Aim marker** Off, which removes the one readiness
cue by that seat's choice, and a pad lost or back on the setup pages after
Players, Results or the end page, where any pad drives the page and the next
match opens on **Controller lost**. The inventory says what each would take if
the author wants it treated as a gap.

This closes no human gate and claims no acceptance: nobody has played muted.

### Photosensitive flash check (`POL#48`)

**Done (2026-11-12): the default presentation passes WCAG 2.3.1 on timing and
area, from the code and data at `220d4809`.** No source exceeds the threshold,
so no row was filed. HOW-TO-PLAY still carries no photosensitivity warning;
whether it gains the standard one remains the author's call, and this result
neither requires nor rules it out. The only earlier WCAG work was contrast.

WCAG 2.3.1 passes content with no more than three flashes in any one second,
or whose flashing stays below the general and red flash thresholds. A flash is
a pair of opposing changes in brightness. The area threshold is 0.006
steradians, a quarter of any 10-degree field of view: about 1.4% of a 24-inch
1080p monitor at 60 cm (about 28,000 pixels) and about 4.5% of a 55-inch
television at 2.5 m. Reduce effects defaults Off
([Reduced effects](polish/polish-reduced-effects.md)), so this is the presentation
checked. Areas are given at 1P on a 1080p screen, where the world draws at one
pixel per unit (camera `reference_height` 1080, `player_camera.cpp:55`); a 4P
pane is half that scale, so every area below is smaller there. Timing settled
every source, so no frame capture was needed.

| Source | Rate | Share of the screen | Result |
|---|---|---|---|
| Opening preview: a team colour at `preview_strength` 0.6 over its half of the picture | Colour A from 1.24 s to 1.90 s, colour B from 2.34 s to 3.00 s (`settle` 0.8, `preview` 1.1, shown from 0.4 of the hover, `match_opening.cpp:161-162`). At most two changes in any second, so one flash | Up to about 30% (half the picture inside the 0.8 x 0.76 glass) | Pass on rate |
| Reveal hovers: the same tint over the whole picture | A from 1.6 s to 2.2 s, B from 2.6 s to 3.2 s (`walk_in` 1.2, `hover` 1.0, `match_opening.cpp:458-459`). Three changes at most in any second, under two flashes; the waver after it moves only the cursor (`match_opening.cpp:601`) | Up to about 60% | Pass on rate |
| Reveal click, coverage cards, a draw's close | One change each; the cursor's click marks last 0.18 s and drop under Reduce effects | The cards, then the program area | Pass on rate |
| Push through and pull back through the glass | One continuous 0.8 s camera move each way, not an alternation | Whole screen | Not a flash |
| Countdown and resume count-in cards | One beat a second: a 0.08 scale pulse and ticks over 0.18 s (`countdown_art`) | A 360 x 310 card, about 5% | Pass on rate |
| Closing clock | One tick pair a second for the last ten, 0.18 s each, in phase in every pane (one match timer) | A clock-sized card | Pass on rate |
| Low-paint tag and tank (`POL#38`) | `blink_period` 0.5: two flashes a second per player. In 4P the players' blinks are not in phase, so up to eight on screen | The PAINT tag is about 92 x 34 pixels (24-pixel label, 6 x 2 padding); the tank 12 x 22 dims to 0.35 alpha | Pass on rate per player; the combined area is far below the threshold |
| Muzzle phrases | Each 0.10 s, restarted as soon as one ends: up to ten a second on the sprayer (`shoot_interval` 0) and mister (0.1); off under Reduce effects | Marks within 26 x 10 units, about 150 pixels each | Over three a second; pass on area |
| Hurt ticks | 0.12 s, at most every 0.3 s (`hurt_repeat_delay`): up to 3.3 a second under sustained fire | Four 6 x 16 ticks | Over three a second; pass on area |
| Elimination burst | One 0.32 s burst per elimination | Fragments within about 100 x 100 | Pass on rate |
| Dry-fire cross, recovery bead | 0.18 s and 0.24 s, at most one cross per 0.65 s held | 12-unit marks | Pass on rate |
| Wet paint highlight | 0.32 s on each newly painted tile; it travels with the paint front rather than repeating in place | Paint strips | Not a repeating flash |
| Eye blinks, menu focus motion | 0.14 s every 2.8-6 s; 0.12-0.14 s per player input | Small | Pass on rate |

View shake moves the picture rather than changing its brightness, so it is
outside 2.3.1; it has its own option and Reduce effects
([view shake](polish/polish-view-shake.md)). The check is by arithmetic from the
timing values and sizes above, not by measuring luminance in a capture, and no
one has looked at the game with this question in mind.

### Reduce effects default from Windows (`POL#49`)

**Done 2026-11-13.** The author said yes: a fresh save starts with Reduce
effects On when Windows' **Animation effects** setting is off. The authored
default is still `bool reduce_effects = false;`
([play_settings.h](../game/config/play_settings.h)).

[main.cpp](../game/main.cpp) calls Labrador's `prefers_reduced_motion()`
beside the monitor-fit read, before the save loads, and passes the answer to
`Save`'s first-run constructor with the display defaults.
Only a missing save without a legacy file uses it, so the first-run write
records it and `SettingsSession` sees it at once. Existing, legacy-imported and
unreadable saves keep their own value or the authored default, and a failed
query keeps Off. Nothing seeds a save, and the per-seat comfort switches keep
following Shared. This was done before the save loads, not in
`fit_initial_window`, because the read needs no window and a second write would
add nothing.

The `initial_display` acceptance case checks both Windows values, a fresh save
written and reread with each, the seats following Shared, an existing save and
an unreadable one keeping their value, and the live read against the probe's
own query. It never sets the system value. `check-startup.ps1` checks that the
real executable's fresh save holds the negation of the runner's setting, in
both presets, whichever way the setting is. No probe that pins the default Off
calls the read, so a runner with animations off moves no pin. The startup-check
scripts that launch the real executable with a fresh save would start it with
Reduce effects On on such a runner. That changes presentation only, never the
simulation or a seeded replay.

The client adopted Labrador's reduced-motion query from `v0.4.0` under
[PIN#4](records/engine-reports-closed.md#first-run-reduced-motion-preference-pin4).

### Help players read the tool and the fight

The current [weapon update](../game/objects/weapons/weapon.cpp) distinguishes ammunition
cost from shot interval, while the HUD shows remaining paint. Make those states
legible together: a precision tool can have paint remaining but still be recovering
between shots. Prototype a small ready/not-ready accent near the tool or aim marker,
and distinguish recovery from insufficient paint by shape or motion as well as
colour. Drive readiness from the equipped tool's cooldown and ammunition eligibility
while the player can act, independently of whether fire is held. A decorative gauge
must not promise a shot the weapon cannot yet produce. Avoid repeating a warning
every update.

Try a modest, optional aim-direction marker for the aimed tools, especially at
four-player size. Start with direction and readiness rather than a predicted hit
point: the bucket arcs and inherits movement, mist expands, and a roller has fixed
aim. The marker must describe the equipped tool honestly. Separately, make a shot
stopped by nearby cover produce a readable contact at the actual obstruction;
[launch obstruction handling](../game/objects/projectiles/projectile.cpp) already prevents
shooting through that cover. Compare against the unmarked version and retain only
cues that help players understand an action without hiding its target.

Extend the planned player markers into a consistent identity system: the same
player number or small badge on the selection card, character, pane and results.
Briefly emphasise the local character on match start, respawn and resume, then
settle to a quiet marker. Test two teammates crossing and overlapping while using
the same weapon. Optional team symbols or sparse surface markings could supplement
the palettes; inspect them on heavily painted terrain before committing to a
pattern that might clutter the pixel art. Neither identity nor shot readiness
should depend on colour alone. The surface half was measured on heavily painted
reveals on 2026-11-12 and no pattern was warranted
([REV#34](polish/polish-match-accents.md#paint-under-colour-vision-simulation-rev34)).

**Try first:** one precision-tool readiness cue and one local-player marker in
the reference match. Ask players to explain a failed shot and find their character
after a crowded encounter, with sound muted and at actual four-player size.

**Aim and readiness prototype implemented (2026-10-15, part of `POL#14`).** The
[implementation and evidence](polish/polish-aim-marker.md) add an optional local marker
to the four aimed tools. A chevron, recovery bars and a dry cross distinguish
ready, cooldown and insufficient paint using the same gates as firing, even
when fire is released. The marker follows nozzle direction; it predicts no hit
point and the fixed-aim roller has none. Controls / audio saves its On/Off
preference. The shared player badges are implemented below; human review in
the reference composition remains open.

**Bare-cover contact implemented (2026-10-15, part of `POL#14`).** The
[implementation and evidence](polish/polish-blocked-shots.md) add a bounded, detached
stop tick and rebounding beads at the actual struck face when flying paint
hits cover without splashing a paintable tile. Launch contacts survive immediate
projectile deletion; flight contacts use the same cue. Existing wet splashes
remain the response on painted hits. The queue ages once per active tick,
freezes under pause and clears at time-up, without changing paint or firing.

**Shared player identity implemented (2026-10-15, part of `POL#14`).** A
monochrome pencil-cell `P1`–`P4` box uses the same
[badge drawing](../game/objects/player/player_badge.cpp) beside team/weapon selection
labels, in each pane's HUD and on the results contribution rows. The existing
device labels remain; teammates share the team colour and have no head
accent (author, 2026-10-18). Identity follows
roster/view order throughout; keyboard and sparse or reordered pad slots do
not choose the number, and results retain their input-slot paint attribution.

Each pane draws only its own figure's badge above the head. It stays
quiet during ordinary play, enlarges briefly at the countdown/live start,
actual respawn and return from a covering menu or focus loss, then settles.
The cue follows the same world camera as the character, including optional
view shake. Dead/redrawing figures, the story opening and the ending overview
have no local badge. Positive live ticks age the emphasis; pause and repeated
const draws cannot advance it. Reduced effects retain a steady, readable badge
without enlargement. Match timers, controls, shots and scoring are unchanged.

`presentation.json.player_identity` owns world/UI dimensions and spacing,
opaque contrasting ink, border, duration and emphasis scale. The shared box
needs no new atlas. The existing menu layouts carry the identity drawing;
the full UI artwork pass remains `POL#16`. The author approved the current
identification/readiness treatment for this stage on 2026-10-20; re-check it
once `POL#17` supplies the reference composition, with the finish review in `POL#24`.

Validation on 2026-10-15: Debug and Release build under `/W4 /WX` and each pass
all 21 consumer acceptance cases. The new case checks 1/2/4-player roster
mapping, countdown/live/death/redraw/natural and developer respawns, resume,
nonpositive updates, reduced effects and malformed presentation. Repeated
emphasis and disabled/enabled comparisons preserve actual movement, aim,
shots, ammunition, health, paint ownership and scores.

Both builds pass the focused hardware D3D11 identity probe on the NVIDIA
GeForce RTX 5080. All three four-player palettes cover identical-tool teammates
overlapping and crossing, quiet/enlarged/reduced badges, sparse/reordered
device slots, pause and death/respawn/story gates. Representative 1080p/QHD
captures check projected bounds. Same-state world-badge on/off differences
stay inside each owning badge rectangle; native `P1`–`P4` rasters differ, and
frozen draws preserve pixels, cosmetic state and Debug replay fingerprints.
The [retained four-player overlap capture](images/polish-player-identity/overlap-720p.png)
shows the quiet badges at 720p. Evidence is under
`out/validation/player-identity/` and `out/acceptance/`; focused run IDs are
Debug `ed17d825a8d24b179681195bf66b6660` and Release
`4977bb0d0fe74ac19d5fa04cc72c0f44`. Rerun with
`scripts/check-painter.ps1 -Preset x64-debug -IdentityOnly` (or `x64-release`).
These checks and image inspection do not establish human readability acceptance.

Isolated Debug, Release and extracted Release startup pass with the accepted
bank and a system-only PATH; the separate extracted missing-bank copy also
starts and closes gracefully with its single expected silent-bank diagnostic.
The 53-file Release ZIP contains all 26 reviewed runtime assets byte for byte
and no authoring files. The full Debug painter regression matrix also passes.

### Give the arena decisions that use the existing rules

Make the reference blockout test three specific situations:

- **A short recovery pocket:** place cover near the main contest with a second
  exit, so a player can stop firing, recover paint and re-enter from another angle.
  Current [tuning](../game/content/tuning.json) starts paint regeneration after
  0.15 seconds (was 0.5 seconds at the 2026-10-20 baseline) and health regeneration after five seconds. Use that existing
  difference to compare a brief pause with a full retreat. Reject a pocket that
  becomes a safe position from which to paint every useful approach.
- **A visible painting choice:** put a broad exposed scoring face in competition
  with a smaller face reachable while repositioning. Some cover can be unpaintable,
  giving safety a surface-area tradeoff. Observe whether players choose between
  fresh territory, enemy repaint and an encounter; do not add live score values to
  direct them. A route should have a reason to be used even when nobody is there
  to shoot.
- **A place teammates can name:** give each useful region one clear landmark,
  such as the mixing tank, drying racks or loading door. Carry those silhouettes
  into the stage preview and final overview. Test whether two people can call a
  location to one another without needing an added navigation overlay. Keep the
  landmark recognisable when nearby scoring surfaces are covered in paint.

Compare a compact Close Quarters copy in 1v1 if the main blockout produces long
searches or returns from spawn. Move approaches and scoring regions deliberately;
uniformly shrinking a map also changes jump and weapon relationships. Record time
to encounters and useful painting choices. Keep a separate duel variant only if
one layout cannot satisfactorily serve both 1v1 and 2v2.

Implemented 2026-10-15 (`ED#1`): the editor's spawn rectangles follow player
tuning, its tap/held guide uses the recorded movement envelope (hidden when its
tuning snapshot changes), and its cyan edges and area-by-selection diagnostics
use exposed scoring faces. The editor shares the runtime buried-face interval
calculation, including its flat-structure/jump-through blockers and exclusion of
ramps and decorations. See [Blockout aids](level-editor.md#blockout-aids) for the
controls, measurement source, acceptance and limits. These aids explain a
blockout; they do not replace playing it.

### Decide which Splatoon mechanics to borrow (`POL#30`)

**Decided: all three answered; paint underfoot ships on (2026-11-05).**
ColourWars follows Splatoon on purpose in places (no live score, random pairs).
The [level research](level-design-research.md) lists the mechanics it does not
borrow as constraints on maps, but nothing recorded whether that absence was a
decision. A 2026-10-24 review named three. Each changes balance, so each was
weighed against `POL#27`. The splat tally and the special were answered "no";
paint underfoot was answered "yes".

- **Paint underfoot. Answered 2026-11-05: on, movement and recovery only.**
  Shipped tuning enabled the stored 2026-11-05 baseline amounts (`1.10` own speed,
  `1.25` own recovery, `0.85` enemy speed, `0` enemy recovery; current
  [tuning.json](../game/content/tuning.json) ships `1.25` own speed, `2.0` own
  recovery, `0.65` enemy speed, `0` enemy recovery), with
  `enemy_blocks_health_regen` off and `bots.refill_off_enemy_paint` on, so
  own-colour paint speeds a player and their refill and enemy paint slows them
  and stops it. It adds no paint damage. The author had decided on 2026-11-03 to
  settle it first in attended `POL#27` sessions on Crossfeed; on 2026-11-05 the
  author took the lean ("yes, movement and recovery only") as the answer
  without those sessions and accepted the five tools at their current values
  inside it. The `POL#21` and `POL#31` arena choices of the same day were made
  against the earlier underfoot-off baseline; crossing speed now moves by
  roughly 10-15% on painted floor. Reopen the call:
  - towards "no" or milder amounts if 4P split-screen players cannot tell why
    they slowed, if the losing team snowballs (slower, no ammunition on enemy
    turf, unable to reclaim ground), or if the five tools already feel balanced
    with territory contested through geometry alone;
  - towards the health lockout if coverage barely moves mid-round and players
    ignore enemy paint;
  - towards a recheck of Press Tower or the Turbulence slab trial if their
    crossings, chosen with underfoot off, stop working with it on.

  **No live enemy-paint cue (`REV#10`, deferred 2026-11-13).** The
  [2026-11-10 review](review/2026-11-10-project-review.md#paint-underfoot-has-no-player-cue-rev10)
  asked for a cue when enemy paint slows a player or stops their refill. The
  author deferred it; the HOW-TO-PLAY line and the Movement Course refill lesson
  stand as the explanation. Trigger: attended play or a player report shows
  people cannot tell why they slowed or stopped refilling. That is the first
  reopen condition above, and it reopens one choice under it: a cue, or milder
  amounts (or "no"). If a cue is chosen, the visual tank state comes first,
  because a step sound would be a new cue hook and so new work under the audio
  rule. **Post-PR #105 update:** PR #105 wired the `player.step_enemy` audio cue
  on enemy paint ([tuning.json](../game/content/tuning.json)); the visual
  tank-state cue remains deferred pending attended play (matching `TODO.md`).
- **A special charged by painting. Answered 2026-11-03: no special.** At that
  call there were five primaries (Umbrella later joined as a sixth primary) and
  no special, and that absence is deliberate. Splatoon uses
  a special to answer "why keep painting when nobody is here"; here the arenas
  answer it with geometry, and paint underfoot (on since 2026-11-05) answers it
  more cheaply. Nothing was built, so there was nothing to play, and a "no" changes
  nothing `POL#27` tunes. Extra per-player actions are revisited under the sub
  weapons (`ROAD#11`, [comparable-game gaps](feature-roadmap.md#comparable-game-gaps-2026-10-27)) after
  `POL#27`, so a special and a sub weapon never compete for the same input and
  reserve. Reopen it, as a design row after `POL#27` planned with `ROAD#11`, if
  attended sessions show players stop painting once nobody is near and paint
  underfoot is rejected or does not fix it, or if the author wants a comeback
  or highlight moment the results awards (`ROAD#12`) do not give.
- **A splat tally on results. Answered 2026-10-27: no tally.** A per-owner
  count on the contribution rows would nudge the game toward the kill emphasis
  it has avoided ("eliminations make space to paint", below). The results
  awards (`ROAD#12`) name splats instead, as the last of four call-outs and
  without a number, so only a player who led no paint award can get it. See
  [Results awards](feature-roadmap.md#results-awards-road12).

The decision may be "no" for any of them. Record it here either way, so a later
gap list reads the absence as intended.

**Further Splatoon borrowings declined, 2026-11-13.** The 2026-11-10 review
named three more. The author declined each; they are recorded beside the
answers above for the same reason.

- **Attacker-paint burst on elimination (`REV#50`, shipped in PR `#105`, pending author sign-off).**
  Earlier declined on 2026-11-13; PR `#105` later shipped a 12-drop painting
  burst plus backdrop splat on fatal projectile eliminations (`tuning.json`
  and `level_combat.cpp`). It awaits author play sign-off (`TODO.md` `REV#50`
  `DECISION`) alongside the original
  [record](review/2026-11-10-project-review.md#elimination-leaves-a-burst-of-attacker-paint-rev50).
- **No own-colour wall slide or wall jump (`REV#51`).** Walls stay paintable
  surface, not a traversal mechanic
  ([record](review/2026-11-10-project-review.md#own-colour-wall-climb-or-wall-jump-rev51)).
  Reopen if a new arena is themed on vertical traversal, and then only as a
  default-off trial on that arena.
- **No Sniper charge (`REV#57`).** The Sniper stays as accepted on 2026-11-05:
  a 1.0 s interval, a 2000 jet and the shooter-only `sniper.ready` cue. No
  problem with it has been observed, and the attended play that could show one
  was waived
  ([record](review/2026-11-10-project-review.md#sniper-charge-or-readable-warning-rev57)).
  This also removes the splatling option from `ROAD#13`'s Q1. Reopen if attended
  play shows Sniper eliminations reading as unfair.

**Paint-underfoot prototype (`POL#36`, implemented 2026-10-26; shipped on
2026-11-05).** It was built as a default-off trial for an isolated Debug match
through `tune`, so the author could answer `POL#30`. The 2026-11-05 answer
turned it on in shipped tuning at the stored amounts.

#### Experimental underfoot prototype

`player.paint_underfoot.enabled` ships `true` since 2026-11-05 (it shipped
`false` until then). The 2026-11-05 accepted baseline factors were friendly
horizontal speed `1.10`, friendly ammunition recovery `1.25`, enemy horizontal
speed `0.85`, and enemy recovery `0` (current
[tuning.json](../game/content/tuning.json) ships `1.25`, `2.0`, `0.65`, and `0`);
the author accepted them as shipped balance on 2026-11-05 without a
separate attended session. A missing old `paint_underfoot` block still reads as
disabled with neutral factors; a present block requires all five typed fields
and finite usable derived rates.

Gameplay reads the actual team's paint, independently of capture-credit owner,
input slot and palette. At the completed contact phase, a living supported
player samples its final foot center on an exposed flat top face. The surface
and tile intervals are half open; duplicate candidates have no effect, neutral
answers are ignored, and conflicting owned overlaps resolve to neutral in either
contact order. Only team values survive the phase. Cosmetic dust keeps its
existing adjacent-edge colour rule.

That completed snapshot controls the next physics step's horizontal initial
speed, acceleration, release braking and cap through one factor. The same frozen
class reaches the later weapon update as a recovery-only factor. Entering or
repainting support therefore takes effect on the following step. A takeoff may
use its starting support for that step; later airborne steps are neutral.
Vertical motion, health, paid-shot costs, cooldowns and simulation `dt` retain
the existing rules. Enemy recovery suppression leaves the normal delay clocks
running. Place, death, respawn and disabled updates clear the terrain context.
Top sampling also supports horizontal movers: it uses published world tile
edges so rounded translation cannot lose a half-open edge. The selected fixed
scored slabs sample the actual support corner in the slab's local top frame.
That bounded rotated support and public moving-stage construction are now
qualified in the [completed capability record](feature-roadmap.md#horizontal-movement-capability-2026-10-26).
Arbitrary moving rotation remains outside the contract.

Two further switches, added 2026-10-27, act only while `enabled` is on, which it
now is in the shipped game:

- `player.paint_underfoot.enemy_blocks_health_regen` (ships `false`; optional,
  missing reads as `false`). While the frozen step class is enemy paint, health
  neither regenerates nor advances its regeneration delay, so leaving enemy
  paint resumes where the delay stood. This is the cheap Splatoon-like
  alternative to paint damage: it deals no damage, plays no hurt feedback and
  cannot kill, and a handicap's `damage_taken` is unaffected.
- `bots.refill_off_enemy_paint` (ships `true`). With enemy recovery at `0`, a
  refilling bot that kept walking to its next paint goal could stay empty. When
  on, a refilling bot on enemy paint makes for the nearest ground along its
  floor that isn't, or else the last grounded centre it held off it; off enemy
  paint it keeps walking to its goal, or backing away from a threat, and stops
  only where the ground ahead is enemy paint, until its reserve resumes. Off
  restores the unaware bots for comparison.

To compare against the old underfoot-off game in Debug, without saving content:

```
tune tuning.player.paint_underfoot.enabled off
```

To restore shipped behavior:

```
tune tuning.player.paint_underfoot.enabled on
```

All multiplier leaves are live numeric tunes. Invalid schema, derived overflow
and unsafe enabled stage displacement must be refused. Stage validation uses
the maximum friendly boost, including momentum retained after leaving paint.
A replay records the future-affecting support/step context only while enabled;
disabled hashes and replay seat serialization retain the legacy form. Replay
content-hash and step-size guards remain in force.

Qualification recorded on 2026-10-26, under
`out/validation/todo-loop-20261025`:

- **Debug:** 15 qualified cases, including actual-object support, movement,
  recovery, schema, tuning and replay checks. The enabled 600-update record/play
  proof is compiled throwing assertions plus the fresh console's exit 0. Its
  temporary tape and in-memory `MATCH` line were cleaned, not independently
  inspected after exit.
- **Release:** 13 original positive cases, including developer-tool exclusion,
  plus fresh same-executable ammo exit 0 with all six PASS lines. The original
  blank ammo log remains preserved and unexplained. A separate plain-environment
  observation exited 3221225781 before output; the versioned observation with
  the runtime DLL path supplied the explicit ammo proof, without rebuilding.
- **Disabled identity:** the exact frozen old-API source, freshly linked to new
  Debug producers, matches all three complete CSVs for each of two content
  variants (old block absent and shipped switch off): 20 directed cases and
  24,000 updates per variant. Four selected old report controls also match all
  eight whole main/companion files: 34 matches and 1,610 companion rows. This is
  bounded public-state/fingerprint, input and terminal-RNG evidence, not a new
  250-match report or proof over every possible match.
- **Real Application:** the hidden v3 run exited 0 after safe on/off and path/full
  reset controls. Unsafe live enable and an unsafe enabled multiplier edit were
  refused with the actual stage-displacement diagnostic; getter token maps and
  complete edit ledgers stayed unchanged on each refusal. Source, staged and
  private runtime disk hashes stayed unchanged. These observations complement
  the CPU case's exact document-text and ledger-count checks, together with the reviewed validate-before-commit ordering; they do not
  expose the real process's complete internal tuning-document bytes.

The earlier private v2 real-Application route omitted six DDS textures and
failed during asset loading before commands, then reached its wrapper deadline.
Its failed result and missing-`sprite_sheet_1.dds` stderr remain preserved; v3
corrected the private runtime inventory without a game rebuild or guard change.
The Debug, Release recovery, off-state and real-Application receipts retain
these scopes and failures. The author accepted the mechanic and its factors on
2026-11-05 (above) without an attended session; `POL#31` was judged with
underfoot off. These receipts predate shipping it on; the acceptance probes that
assumed it shipped off were updated to require it on, and the exact motion and
route pins that compare clean with painted floor run on an underfoot-off copy.

### Let players learn by making a mess

**Workshop built (2026-10-27, `POL#19`); kept with its current wording
(author, 2026-11-05).** The fresh-player observation that was to decide it was
waived and not performed.
Choosing **1 Player (practice)** and the Movement Course from the menus now
opens an untimed workshop: no clock, a lesson card for each station, a pause
**Tool** row and Restart for a clean course. The
[Movement Course record](arenas/movement-course.md#practice-workshop) has the
details. The proposal below is kept as written.

The game already has weapon descriptions, controls cards and timed solo practice
in [the main menu](../game/states/main_menu/main_menu.cpp). Build on that with an optional
small workshop using the movement course and reference arena's material kit.
Provide immediate tool changes and a paint reset, with no competitive timer.
Include a low obstacle, a jump-through platform, a paintable wall and ceiling, and
cover around which the different shot shapes can be tried.

Teach through short, optional tasks: vary jump height, drop through the platform,
paint a high face, empty a tool and recover, then try reaching the same face with
a different tool. Use the real movement, ammunition and painting rules. Explain
that painted surface determines the winner; eliminations make space to paint.
Players should be able to leave immediately or stay and experiment, and repeat
only the help they need. Begin with solo use; a shared waiting-room version is a
later possibility if group playtests show a reason for it.

**Keep it if:** a fresh player can join an ordinary match knowing how to move,
recover paint and choose a useful tool without another person explaining the game.

### Make couch play comfortable between actions and rounds

**Shared resume count-in implemented (2026-10-15, part of `POL#18`).**
[Closing pause](../game/states/match/game_states.cpp) with Resume, including after a
reconnect, shows a shared **RESUMING 2–1** paper signal over the frozen player
panes. Returning focus to live play starts the same count. The existing opening
countdown and ending retain their own timing; Restart builds a fresh round and
Quit leaves immediately. Returning a pad still requires explicit Resume.

`presentation.json.pause_menu.resume_countdown` owns the duration (two seconds
by default, greater than zero and at most three). `ResumeCountdown` gates the
whole `Level::update` call and the developer clock/seat filter, so physics,
match time, ammunition and health regeneration, shot cooldowns, respawn and
cosmetic timers receive no count-in time. A long final tick never spills its
excess into play. Resize and repeated draws refresh presentation without
advancing the world. The signal reuses the accepted countdown drawing;
Reduce effects keeps its settled, readable form. Player badges emphasise the
characters at entry and again when play resumes.

A fresh pause can interrupt the count. A missing participant reopens reconnect
pause; focus loss freezes the world and starts a full count after return,
including focus changes under a covering menu. Movement and aim remain held
intentions. Jump presses, fire and drop-through held across the last beat need
release before rearming. A jump already in flight retains its held extension;
a neutral jump observed during the count permits a fresh press on the first
live tick. The Start/Escape press used to leave a menu cannot reopen it on
release. Old weapon loops stop before audio resumes, while a suspended redraw
keeps its position.

The accepted `ui.count_in` sounds once per displayed positive second, using
current SFX gain/mute. Its owned voice stops on completion, re-pause, focus loss,
rebuild and teardown; missed beats never queue. Match music and player voices
stay suspended until the count completes. The bank's wave bytes are unchanged.
The two-second wait is accepted as shipped. The physical-pad session that was to
show whether it prevents surprise starts without making frequent pauses tiresome
(`POL#18`, `ROAD#2`) was waived by the author on 2026-11-05 and not performed.

Validation: Debug and Release build under `/W4 /WX` and pass all 22 consumer
cases. Focused final movement and recording-audio reruns cover count-in
release/rearming, unchanged airborne arcs, content rejection, beat ownership,
gain/mute, cancellation, silent-bank playback and stale firing-loop cleanup.
The actual `GameLevel` hardware probe passes in both builds on the NVIDIA
GeForce RTX 5080. Keyboard/mouse drives real pause pages in 1/2/4-player layouts;
other seats are idle fixtures. It checks re-pause, live and covered focus return,
Restart/Quit, held versus fresh actions, nonpositive time and oversized final
ticks. Pending health/ammo recovery, shot readiness, flying paint, dead-player
respawn/redraw, cosmetics and underlying world/HUD pixels remain frozen through
the gate. Shared paper bounds and frozen redraw pass at 720p, 1080p and QHD,
including a 4P720 second beat with Reduce effects. Retained captures show the
[shared 2](images/polish-resume/resume-4p-720p.png) and
[settled reduced-effects 1](images/polish-resume/resume-4p-reduced-720p.png).

The 53-file Release ZIP byte-matches all 26 runtime assets. Isolated Debug and
extracted Release startup pass with the bank and a system-only PATH; a separate
extracted copy passes the missing-bank fallback with one expected diagnostic.
No player's real save is opened. Evidence is under `out/acceptance/`,
`out/validation/resume-*.log` and `out/validation/resume-visual-final/`; final
visual run IDs are Debug `343c9b1190d24d15a0197e182d423756` and Release
`2d0a9c2039234fe08a63b1b1b9be912f`. Rerun the hardware check with
`scripts/check-painter.ps1 -Preset x64-debug -ResumeOnly` (or `x64-release`).
These checks do not establish physical-pad, listening or human comfort
acceptance; those were waived on 2026-11-05 and not performed.

**Primary Rematch and end-menu paper implemented (2026-10-15, part of
`POL#18`/`POL#16`).** The [end menu](../game/states/match/end_menu.cpp) initially focuses
its first, persistent paper card: **Rematch** for a single match, **Next Round**
or **Replay Draw** for an unfinished series, and **Play Series Again** after a
series completes. The existing restart result still rebuilds with the same
settings and advances or resets the series through `GameLevel`; no extra ready
step is introduced. Change Teams, Change Weapons, Change Level and Exit to Main
Menu remain directly accessible below it. An unfinished series keeps its
roster and teams, but offers Change Weapons and Change Level between rounds
(`ROAD#20`, 2026-10-27).

The page carries the countdown/HUD drawing language into a static, pale stepped
panel with dark text, a black keyline, offset shade and restrained lower/right
edge shading. A detached ink arrow follows the engine focus group; the primary
card remains visible while another row is focused. Reduce effects retains all
information. The shared footer and Select prompt keep their existing keyboard
and pad labels. Other menu pages retain their artwork.

`presentation.json.end_menu` owns this page's panel size, heading position,
first-action layout and `art` colours, keyline, shadow and focus padding.
The row spacing leaves a gap between complete cards using the actual font
metrics, including when a secondary action is focused beside the persistent
primary card. Startup rejects malformed colours, invisible or identical
text/fill choices, out-of-range dimensions and invalid paper/padding geometry.
The drawing uses the existing solid texel and fonts; there is no new
atlas, animation timer or random state.

Validation: Debug and Release build under `/W4 /WX` and pass all 22 consumer
cases. Final focused `story_audio` reruns cover the added heading placement and
paper/focus content checks. Both D3D11 hardware end-menu matrices pass on the
NVIDIA GeForce RTX 5080: actual keyboard-driven pages return every continuation,
setup and exit result across single matches and continuing, drawn and completed
series. Ongoing-series setup labels are absent from both pixels and navigation.

The four session states fit at 720p, 1080p, QHD, 4:3, 16:10 and ultrawide.
Actual font metrics establish separated action cards, a clear heading and a
contained last row. Repeated drawing preserves pixels and random state; neutral
time and Reduce effects retain the same static page. The same live page and
cursor survive an exact 720p/1080p resize round-trip. Native captures retain
[initial Rematch focus](images/polish-end-menu/rematch-720p.png),
[secondary focus beside Rematch](images/polish-end-menu/secondary-focus-720p.png)
and [completed-series continuation](images/polish-end-menu/series-720p.png).

Isolated Debug and extracted Release startup pass with the accepted bank, a
system-only PATH and graceful shutdown. The 53-file Release ZIP byte-matches
all 26 reviewed runtime assets and excludes authoring assets. Evidence is under
`out/acceptance/` and `out/validation/end-menu*`; final renderer run IDs are
Debug `64e06ffaae7c42e4bcca94a413d9c562` and Release
`ed454a07b52d4fea9795c0148531f4ad`. Rerun with
`scripts/check-painter.ps1 -Preset x64-debug -EndMenuOnly` (or `x64-release`).
The author waived physical-pad comfort, listening and human readability
acceptance on 2026-11-05. Those checks were not performed. The remaining UI art
stays in the later `POL#16` pass.

A visible per-player ready check before the next round is
worth testing if one person's confirmation repeatedly starts play before the
others are ready; it also adds friction, so it should not become mandatory by
assumption. Give disconnected groups a clear way back to the menu.

**Per-pad deadzones and live preview implemented (2026-10-15, part of `POL#18`).**
Options and Pause > Controls / audio > **Pad sticks** selects Pad 1-4 and sets
separate **Move deadzone** and **Aim deadzone** percentages (0-90%, in five-point
steps). The preview shows raw horizontal movement, rescaled movement response,
the right stick's radial cutoff, raw position and active direction. A hollow
square marks raw aiming and a solid square marks a new aim direction; inside
the cutoff the page says **No new aim**, matching the character's retained aim.
Use the D-pad or keyboard to navigate this page; both sticks stay available for
testing without moving focus or changing a pending setting.
The pending settings affect the preview immediately; Apply activates and saves
all four profiles. Back discards only unapplied edits, and returns to the
covering page without resuming the match. The parent keeps pending shared
preferences and preserves profiles applied in the child when it later saves.

Profiles in [`PlaySettings`](../game/config/play_settings.h) and the save's `pad_sticks`
array belong to **XInput device slots**, labelled **Pad 1-4** on the page; they
are independent of the roster/view's player number. Opening from a pad's pause
selects that slot; otherwise the first connected pad, or Pad 1 when none is
connected. Disconnected slots stay editable and show **disconnected**, with
neutral input. This is slot persistence, with no claim of physical device
identity. A pad that reconnects to a different slot mid-match and reclaims its
seat with Start (`ROAD#4`) keeps using the seat's original slot's profile, and
a pause it opens selects that slot; between matches, a pad in a new slot uses
that slot's profile, so the page still asks players to check their slot.

Absent or individually malformed profile fields inherit the authored movement
threshold and the old save's shared aim sensitivity. Editing a threshold makes
that field an explicit percentage. Shared gameplay/preview math preserves
continuous movement from zero to full speed after the horizontal cutoff and
uses a radial aim cutoff before normalizing direction. Live matches read
applied profiles on every input sample. Drop-through, menu navigation, mouse
aim, fixed roller aim and A-or-left-trigger jump keep their existing rules.
`presentation.json.controls_settings.stick_preview` owns chart geometry;
the page reuses the existing paper, fonts and solid texel.

Validation: Debug and Release build under `/W4 /WX` and pass all 23 consumer
cases. Save fixtures cover four distinct profiles, independent malformed-field
recovery, legacy inheritance, safe bounds and round trips. Shared input checks
cover cutoff continuity, full travel, radial direction and live changes in
individual slots. Navigation checks keep fully deflected sticks out of menu
actions while retaining D-pad repeats and neutral rearming.

Both D3D11 hardware preview matrices pass on the NVIDIA GeForce RTX 5080 at
720p, 1080p and QHD: native copy/contrast, five focus cards, initial/pausing slot
selection, pending cutoff previews, clamps, Apply/reload/write refusal,
Back/Escape discard and parent Apply preserving child profiles. Repeated drawing,
Reduce effects and resize preserve the page. Both parent Controls/audio matrices
also pass six display sizes/aspects, including
Pause > Controls/audio > Pad sticks and back with the match and save frozen.
The retained
[720p capture](images/polish-stick-settings/pad-sticks-720p.png) shows the
disconnected-pad preview. Rerun with
`scripts/check-painter.ps1 -Preset x64-debug -StickSettingsOnly` (or `x64-release`).
Debug and extracted Release startup pass
with isolated saves and a system-only PATH; the 53-file ZIP retains the accepted
bank and byte-identical presentation data. Evidence is under `out/acceptance/`
and `out/validation/stick-*`.

**Status, 2026-11-05 (`POL#18`).** The resume timing and per-slot deadzones are
accepted as shipped. The physical review with two controllers, including drift,
partial movement, aiming and reconnect-slot identification (`POL#18`, `ROAD#2`),
was waived by the author on 2026-11-05 and **not performed**; nothing above
records a physical pad as tested. Full remapping remains separate (`GAP#4.2`).

### Make the finished paint job worth looking at

Decided with the author on 2026-10-15 (`POL#15`): keep the existing
[backstory reveal](backstory.md#the-reveal-full-screen) as the view of the finished
picture. It already shows the whole paint job. Do not add a separate **View arena**
action or unpainted-face highlight; repeated rounds should reach the next-match
choices without another inspection step. Solo practice keeps its plain overview
and full results, as recorded in the backstory's [building rules](backstory.md#building-it).

Carry the accepted Paint.exe presentation through the existing reveal and results
under §6. Label personal contribution as surface still held at the finish, which
is what the game measures. It is not total effort, shots fired or a judgement of
the teammate who made space for others to paint.

### Order the experiments by what they can teach

Review the implemented readiness/identity cues, movement and recovery choices in
the Crossfeed reference match, then measure the other arena blockouts. Include
resume/rematch handling in the complete-match pass. Build the optional workshop
once fresh-player observations identify the most useful lessons; follow the
separately scoped input-setting work in the roadmap. Use before/after sessions to decide
what earns its place; these candidates do not displace the agreed art, audio,
movement or level-design work.

## Design references

These developer accounts inform the approach; the specific ColourWars details
above are proposals for this game. Borrow principles and evaluate them against its
local multiplayer rules rather than copying another game's assets or mechanics.

- Maddy Thorson's [Celeste & Forgiveness](https://maddymakesgames.com/articles/celeste_and_forgiveness/index.html)
  describes small allowances such as jump buffering and ledge grace that help
  intended input succeed. The lesson here is to combine invisible control polish
  with visible feedback; an effect cannot substitute for a responsive action.
- Motion Twin's developers, in [Designing each of the 50 weapons in Dead Cells to feel distinctive](https://www.gamedeveloper.com/design/designing-each-of-the-50-weapons-in-i-dead-cells-i-to-feel-distinctive),
  describe iterating animation timing and combining motion, effects and sound to
  establish weapon weight and identity. Apply that coordinated iteration to the
  paint tools. Their single-player time-stop techniques are not a requirement for
  ColourWars' shared multiplayer simulation.
- [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/full-list/)
  recommends interactive learning, practice without failure and additional cues
  beyond colour. The workshop and identity experiments above apply those principles
  to this game's existing rules; their specific form still needs playtesting.
- Microsoft's [Xbox Accessibility Guideline 107: Input](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/107)
  discusses configurable input and alternatives to demanding control combinations.
  Use it to inform controller-comfort and remapping work while keeping prompts
  accurate and ordinary movement/aiming comfortable.

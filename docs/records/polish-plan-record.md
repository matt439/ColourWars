# Polish plan closed records

Closed polish delivery logs split from [polish-plan.md](../polish-plan.md) (`REV#18`).

## 2. Establish movement and camera feel

Set camera framing before judging movement speed, weapon range or arena size.
At the same layout and aspect ratio, resolution should preserve the designed
world extent. Keep camera bounds and mouse aiming correct after scaling or resize.

Use a small movement course to compare the baseline with candidate changes:

- Short and long jumps, running jumps, landings, ceilings and platform drops.
- Acceleration, braking, reversing and controller movement deadzones.
- A configurable jump buffer and a short ledge grace period.
- Aim response, retained direction, muzzle placement and moving while firing.
- Camera follow, restrained look-ahead and visibility of upcoming landings.
- Prototype takeoff and landing effects on the actual movement events, so their
  timing can be judged alongside input response before final artwork and audio.

**Current sequence:** Crossfeed is the accepted reference arena (2026-10-25).
Keep its P3/five-tool baseline while building the other arena blockouts; tune movement
and weapons together from specific route and play observations. The course
supplies measurements and comparisons. The author accepted the P3 movement on
2026-11-05 (`POL#3`); its physical-pad half was waived that day and not performed. Follow the [development order](../polish-plan.md#development-order-2026-10-17).

Measure the resulting jump envelope and travel speed. Use those measurements
when placing platforms; the old movement note is not a level-design specification.
Tune values through keyboard/mouse and controller playtests. They stay
provisional, retuned as level design, art and audio develop, and nothing waits on
fixing them (author, 2026-10-17).

**Exit condition:** required jumps are reproducible, input feels responsive, and
buffered input cannot cause extra jumps after pause, death, respawn or dropping
through a platform. Capture comparable before/after clips and record chosen values.

## 3. Redesign the levels in playable blockouts

Level design is a full workstream. Revise geometry, routes, scale, spawn areas and
the distribution of paintable surface before producing finished arena artwork.
Use simple geometry in the [existing editor](../level-editor.md), save experimental
copies, rebuild, and judge them in the game. The editor does not simulate play.

The [Close Quarters first playable increment](../arenas/close-quarters.md) is a
preserved earlier experiment with driven-route and exposed-paint evidence.
The author's clarified deliverable is an original **new map** informed by
[research](../level-design-research.md), followed by coupled movement / weapon
tuning. Passing CQ routes do not establish suitable spacing, density, inputs
or weapon scale. Crossfeed, not CQ, is the accepted reference arena (2026-10-25).

### Design requirements

| Area | Requirement and how to judge it |
|---|---|
| Routes | Provide a clear route into the contest and a meaningful alternative. Flanks should reconnect to useful space; avoid long empty corridors, accidental dead ends and a single mandatory choke. |
| Movement | Base gaps, steps and clearances on the measured movement course. Ordinary routes should tolerate normal input variation; optional shortcuts may demand more skill. Test both directions. |
| Verticality | Use height for route choice and tradeoffs. Important high ground needs a practical counter-route and escape options; it should not safely cover every route and spawn. |
| Spawns | Keep four valid spawn positions per team with full character clearance. Give players room to orient and routes into play that an opponent cannot lock down from one firing position. Test repeated respawns under pressure. |
| Painting | Ordinary floors and platform tops accept paint by default, including home areas; exceptions need a clear material or gameplay reason (author, 2026-10-24). Budget reachable paint by region, including walls and ceilings; assess travel cost and repaint opportunity rather than excluding home floor. |
| Weapon roles | Give short-range and roller play useful connected surfaces, and ranged weapons useful but contestable sightlines. Test all five tools at current values during the first layout pass and record role issues; tune their numbers (`POL#27`) as layout and movement settle in iteration. |
| Pacing | Measure time to first contest, time back from spawn, unopposed painting stretches and recurring choke points. Adjust routes and dimensions using observed matches. |
| Fairness | Swap teams and spawn sides with comparable loadouts. Investigate repeatable side or weapon advantages; a small set of wins alone does not establish balance. |
| Readability | Players should recognise solid cover, jump-through platforms, ramps, paintable surfaces and decoration at speed. Camera framing must expose enough information to choose the next move. |
| Player count | Qualify 1v1 and 2v2 separately, and exercise three-player layouts. Identify whether a layout needs revision or an explicitly narrower recommended player count. |

Record surface area and route observations before and after geometry revisions.
Scoring is based on exposed paintable surface, not visual floor area or distance
travelled. Preserve deliberate ramp paint behaviour and buried-face exclusion.

### Initial arena briefs

These are proposed starting designs to test, not declarations that the existing
maps already provide them. All three retain the painted-surface match rules.

| Arena | Play identity to develop | Environment direction |
|---|---|---|
| Close Quarters | A compact loop of connected rooms, a central contest and a useful upper or lower bypass. Frequent encounters with space to disengage; sheltered spawn approaches. Preserved comparison draft. | Paint workshop and supply warehouse: shelving, tanks, workbenches, timber, pipes, loading doors and distant work areas. |
| King of the Hill | A central elevated structure approached from both sides and more than one height. High-ground control trades off against lower paint routes and flank exposure. The name does not introduce a hill-scoring mode. | A printworks or workshop tower: supports, gantries, stairs represented by supported geometry, hanging signs, skylights and distant roof structures. |
| Turbulence | Offset platforms and crossing routes that reward movement and repositioning. Mix short engagements with exposed crossings and recoverable lower routes. | An industrial loading yard: ducts, vents, stacked supplies, overhead structures, distant machinery and layered sky. Decorative machinery does not imply new wind or hazard mechanics. |

These briefs predate the author's research-first / new-map clarification.
Preserve the existing maps and CQ draft. With Crossfeed accepted as the reference
arena (2026-10-25), `POL#21` takes King of the Hill and Turbulence through the
same process: write a short brief per layout against the research criteria,
build the blockout in the editor, then measure routes, paint by region, spawn
approaches and side swaps as Crossfeed did. Use supported structures, platforms, ramps and
visuals; evaluate any new gameplay object as a separate, evidenced requirement.

**King of the Hill (2026-10-25):** the blockout is [Press Tower](../arenas/press-tower.md)
(`press_tower`), built beside the untouched `king_of_the_hill.json`. Its baseline
acceptance case and native four-pane captures/matrix coverage (`POL#32`) are
qualified. On 2026-11-05 the author accepted it (`POL#31`): Press Tower joined
Random as the King of the Hill arena, and the original stays selectable but left
Random. The brief's support art waits on the later art pass. Turbulence has
[static, mover and scored-slab Turbulence Yard comparisons](../arenas/turbulence.md).
On 2026-11-05 the author chose the scored-slab trial (`turbulence_slab_trial`,
`POL#21`), which joined Random; the original `turbulence.json` stays selectable
but left Random, and `turbulence_blockout` and `turbulence_mover_trial` stay
explicit-only. CPU routes, local scoring,
public builder/editor round trips, Debug replay, all split-screen native layouts
and the bounded local five-tool paint-angle comparison are qualified. The
[roadmap](../feature-roadmap.md#horizontal-movement-capability-2026-10-26) records
the qualified fixed-slab capability; the author accepted its current values on
2026-11-05. The earlier arenas and P3/five-tool tuning are preserved.

### Turbulence blockout work (`POL#21`)

**Decided 2026-11-05: the scored-slab trial wins.** The software checkpoint of
2026-10-26 qualified the [route and score brief](../arenas/turbulence.md): the fixed
skeleton, optional moving approaches, spawn/pressure checks and regional/face
allocations, with static, mover and fixed-slab comparisons selectable beside the
original. Public loader/editor, CPU route/paint, bounded five-tool pressure,
replay and native split-screen checks are qualified, including registered slab
overview, result-derived ending composition and lower-approach underside
cover/paint controls, all at the current values. The author then chose
`turbulence_slab_trial` (Yard, movers and fixed scored slabs), which joined
Random; `turbulence.json` stays selectable but left Random, and the static and
mover comparisons stay explicit-only. The author accepted the geometry and
values without a further attended pressure, crossing-comfort or balance
session. The local Release package and separate missing-bank fallback pass; the
clean-machine check (`ROAD#1`) was waived on 2026-11-05 and not performed. Press
Tower support art retains its owner's later art-pass gate. The
[H1-H8 criteria](../level-design-research.md#criteria-for-the-original-new-map)
remain the measure for any later revision.

| Slice | Concrete result and stopping point | Dependency |
|---|---|---|
| Capability placements | Add the justified mover and scored sloping geometry to the qualified explicit-only static candidate. Reopen and load each saved addition, preserving its fixed route/recovery skeleton. | Production builder/replay/editor support for each new object. |
| Route, paint and tool qualification | Drive representative edges both ways with the real Player, including starting speeds, input margins, misses and mover phases/reversals. Reconcile regional/face paint, mirrored spawn threats and all five tools' firing/recovery windows; record side/loadout swaps and residual hypotheses. | Playable layout; production loader/replay qualification for movers. |
| Native composition screen | Retain 1/2/3/4-view clean/heavy captures, moving approaches, landing/escape visibility, reversals and stage preview/ending views. Fix observed framing/content failures before handing over play questions. | Qualified layout and representative paint states. |

Keep each slice independently reviewable, with its brief, changed content and
evidence in a Turbulence owner record when authoring begins. Preserve the current
arenas, CQ draft and Crossfeed baseline. The qualified mover is horizontal only;
do not introduce lifts, crushing corridors, wind or moving rotation as incidental
blockout work. If a useful placement needs a different capability, record that
requirement before widening the implementation.

Automated route and capture results establish feasibility and composition only;
the 2026-11-05 acceptance rests on them and the author's judgement, not on an
attended both-side 1-4P session. `POL#3` and `POL#27` were accepted at current
values the same day; `POL#24` and the physical-pad checks were waived and not
performed.

The first new-map pass uses current movement and weapon values. Define required,
optional and recovery routes independently from their input families. Reconcile
paint by region and face direction, and measure real firing / escape windows.
Then tune movement and all five weapons together as play exposes specific issues.

**Exit condition:** the reference blockout has reachable intended routes, usable
spawns, contestable paint distribution and useful roles for all five weapons.
Both sides have been played, failed routes and spawn traps have been addressed,
and remaining balance questions are recorded before art production proceeds.
Retain a short route, spawn and paint-distribution brief for each accepted layout.

## 4. Finish one arena, character and action chain

Take the accepted Crossfeed reference through the finish review with the
approved character and all five tool treatments. The implemented production
passes below are the working baseline. `POL#21` was settled on 2026-11-05 and the
attended finish gate (`POL#24`) was waived that day, not performed; wider arena
art is the deferred later pass (`POL#16`).

### Environment and background

Build a reusable material and prop kit around the arena's purpose:

- Platforms with readable edges, undersides, supports, joints and surface wear.
- Distinct metal, wood, concrete and other materials using controlled pixel clusters.
- Background layers: distant architecture, middle-distance machinery and shelving,
  and restrained near details. Prototype modest parallax after camera framing works.
- Landmarks, signage, lights, brackets, pipes and evidence of use to identify spaces.
- Small ambient animations where they add life without competing with combat.
- Background contrast and detail density that keep characters and fresh paint clear.

Keep collision silhouettes truthful. Decorative depth, foreground objects and
surface effects must not conceal landing edges or suggest a route that cannot be
used. Check the arena both clean and heavily painted with every team palette.

The kit is part of the current approved art baseline
([development order](../polish-plan.md#development-order-2026-10-17)): materials, props and
background layers follow the art rules, and are fitted to accepted layouts as
their blockout and finish gates are met.

**First increment implemented 2026-10-18 (part of `POL#9`).** The
[Tool Props terrain kit](../polish/polish-terrain.md) draws every collision object in the
four arenas as drawn stationery in the Muted Day palette: tiled ground, pencils,
erasers, a paint tin, rulers for jump-throughs and set squares for ramps, each
inside its collision shape and outlined only where exposed. Airbrush speckle
hangs under floating platforms, and a crude drawn backdrop (paper sky, hills,
trees, a house, clouds, a sun, birds) replaces the dark void. The warehouse and
industrial directions in the briefs above predate the Paint.exe rules: Tool Props
governs the terrain everywhere, and each arena's subject (Close Quarters' paint
workshop and supply warehouse) becomes its own backdrop and landmarks when its
blockout is fitted. Reusable static landmarks and the parallax comparison are
also implemented; the author approved the current kit for this stage on
2026-10-20. Further room detail remains optional, and CQ composition is
rechecked with `POL#17`/`POL#24`. The monitor palette now borrows the same kit swatches
([palette coherence](../polish/polish-terrain.md#monitor-palette-coherence-2026-10-18)),
replacing its old grey ramp while keeping the final empty story slot.

**Shared paintability finish (2026-10-24).** [Smooth white primer and dark sealed
edges](../polish/polish-terrain.md#paintable-and-sealed-faces-2026-10-24) distinguish scoring
faces across all five levels, including paintable one-way rulers and individually
enabled sides or undersides. This drawing pass preserves each level's authored
paintability; recognition at speed remains part of the human arena review.

**Quiet cloud drift implemented 2026-10-18 (part of `POL#9`).** The
[existing backdrop clouds](../polish/polish-terrain.md#quiet-cloud-drift-2026-10-18) now
move slowly in bounded, independently phased cycles on the four-unit grid.
They freeze with the world, stay stationary under Reduce effects and keep
their full excursion inside their cull bounds. The current kit is approved for
this stage; signage wording, further room life and any runtime parallax remain
separate choices. The retained comparison recommends keeping backdrops static.

### Characters and distinctive weapons

The [production painter increments](../polish/polish-painter.md) implement `POL#7`'s artwork:
the painter (redrawn to the author's 2026-10-18 build), animated team masks,
team sleeves and continuous tool grips, with
idle/run/jump/fall and dedicated takeoff/landing/firing/hurt/elimination clips,
plus a matching respawn redraw. The author approved the current treatment for
this development stage on 2026-10-20.
The [five-tool production pass](../polish/polish-tools.md) implements `POL#8`: distinct
Paint.exe designs, aligned paint masks and grips, paid-shot pressure recovery,
hose motion, supported roller rotation/lift/settle, bucket slosh/handle motion
and a detached cosmetic mist tail. The current-arena style review is complete;
re-check Crossfeed's composition during `POL#24`, then each newly accepted arena.
The projectile, contact and quiet-detail increments below extend
that treatment without changing the match simulation.

Author the character, hands, weapon grips and aim poses together. Cover idle,
running, takeoff, airborne motion, landing, firing, hurt, elimination and respawn.
Keep silhouette and team identity readable in small views; give same-team players
a clear identity cue. Preserve hitboxes and muzzle behaviour during visual changes.

Explore these weapon briefs, refining their silhouettes through actual-size reviews:

| Weapon | Design and motion direction |
|---|---|
| Sprayer | A compact pressure-fed paint tool with recognisable reservoir, hose/nozzle construction and a sputtering stream. |
| Sniper | An exaggerated precision paint nozzle with a pressure gauge, long silhouette and a sharp pressure-release firing beat. |
| Roller | A battered decorator's roller with a taped grip, visible drum rotation and a substantial painted contact trail. |
| Mister | A garden-style atomiser with a distinctive tank and outlet; communicate its mist through shape and motion. |
| Bucket | A dented paint tin with a recognisable handle, sloshing fill and a committed pouring or throwing gesture. |

Use material details, purposeful wear and motion to give each tool personality.
Retain the useful separation between neutral hardware and team-coloured paint.
Check left/right facing, all supported aim angles and motion while firing.

### Tool personality and quiet detail

Build secondary motion into the character and tool rather than relying entirely
on emitted particles. Use a few readable pixel poses and modest changes in shape;
inspect them at the actual split-screen scale.

The idle muzzle drip is a required signature detail for the reference sprayer:

1. Once an alive player has settled into a stationary, non-firing pose, occasionally
   form a small bead of the player's team paint at the underside of the nozzle.
   Vary the quiet interval so several players do not drip in synchrony.
2. Let the bead grow and stretch briefly, then detach and fall with gravity.
   Attach it to the actual rendered muzzle through aiming and left/right facing;
   after detachment, its fall is independent of the weapon's aim direction.
3. End the droplet on a valid surface contact or its lifetime limit. Use at most
   a tiny, brief contact effect. Keep idle dripping quiet by default.
4. Cancel an attached idle bead when movement, firing or elimination interrupts it;
   already falling droplets may finish their short life. Pause freezes them and
   scene teardown clears them. Author the timing and size after observing the
   effect in play; the intended impression is occasional residual liquid.
5. Keep it cosmetic: no ammunition use, damage, scored paint or ownership change.
   Its brief contact cue must not resemble a newly captured surface. Use cosmetic
   randomness separate from gameplay choices and update once per world event,
   regardless of how many player views can see the tool.

Give each tool appropriate related details as its production pass arrives:

| Tool | Small details to develop |
|---|---|
| Sprayer | A slight pressure kick during firing, a hose that follows motion, occasional idle muzzle drip and a short reservoir/valve settle when firing stops. |
| Sniper | A crisp pressure-release motion, deliberate recovery, a gauge that settles and a restrained residual bead. The recovery animation must agree with the existing shot cadence. |
| Roller | Drum rotation tied to supported travel, a small contact compression, flecks while painting and a visible lift/settle when leaving or meeting the ground. |
| Mister | Valve movement, a visibly fine spray and a brief dissipating mist tail on release. The tail is decoration after firing stops. |
| Bucket | A handle that swings and settles, paint that sloshes as movement changes, a wet rim and occasional rim drip, plus follow-through around the existing throw timing. |

Character detail should support these objects: subtle breathing and occasional
blinking/weight shifts at rest, a grip adjustment after settling, modest body lean
on acceleration and turns, and carried parts that catch up after a stop. Keep hands
connected to grips and feet grounded. Preserve aim accuracy and muzzle behaviour.
Avoid making every character perform the same idle loop at the same phase.

**Quiet detail implemented (2026-10-15, `POL#12`).** A settled, alive sprayer
waits a locally varied 2.8–6.2 seconds, grows a team-paint bead for 0.42 seconds
and stretches it for another 0.18 seconds at the rendered nozzle's underside.
The detached drop falls vertically under cosmetic gravity for at most 0.75
seconds. Sweeping its footprint against actual terrain shapes ends it on
contact, including thin platforms and ramps. There is no contact splash or
sound, ammunition use, damage, paint capture or player credit.

Movement, jumping, held fire (including an empty tool) and elimination cancel
the attached bead and restart the quiet wait. Detached drops finish independently
of the player and aim. Each sprayer has a scene-owned, bounded cosmetic object;
Level advances it once after resolved contacts and the final muzzle repair.
Scene culling uses the drops' own bounds, so elimination or leaving the player's
view does not prematurely erase them. Pause freezes the state; time-up clears
the drips before the reveal hides the tools, and teardown owns their cleanup.
The private cosmetic sequence never draws from gameplay randomness.

Every painter also has individually phased breathing and weight shifts after
settling, occasional short blinks, and a restrained acceleration/turn lean that
settles after stopping. These reuse the coarse drawing and neutral fill rather
than replacing its action clips. Compression keeps the feet baseline, and the
same posed canvas supplies the shoulders while hands retain
the actual tool grips. Actions, airborne motion, elimination and story/redraw
poses suppress inappropriate idle details. All sizes and timings are in
`presentation.json` (`idle_drip` and `figure.quiet`). Their current treatment is
approved for this stage; re-check the reference composition in `POL#17`/`POL#24`.

Validation on 2026-10-15:

- Debug and Release build under `/W4 /WX` and pass all 17 consumer cases.
  The new drip case covers private timing, attachment, gravity, true ramp/thin
  platform contacts, interruption, death/respawn, pause and time-up cleanup.
  Enabled/disabled comparisons preserve actual Level paint scores and gameplay;
  character comparisons preserve all five tools' shots, movement, health,
  ammunition, aim and muzzle. Invalid character geometry/timings are rejected.
- Both builds pass the D3D11 painter probe on the NVIDIA GeForce RTX 5080.
  Each adds 46 quiet-detail world captures: one/four players in all three palettes
  at 720p, plus representative stretch poses at 1080p and QHD. The mature bead's
  raster touches the real tool lip; detached drops separate. Growth, stretching,
  falling, breathing, blinking and both movement directions are captured.
  Repeated frozen draws preserve pixels, cosmetic and simulation state, and Debug
  replay fingerprints; isolated drip pixels stay within their culling bounds.
- Isolated Debug and Release startup pass with the accepted bank, a system-only
  PATH and graceful shutdown. No audio or atlas changes are part of this increment.

CPU evidence is under `out/acceptance/`; final visual/startup evidence is under
`out/validation/quiet-detail-final/`. Visual run IDs are
`x64-debug/e7ea6854f2d24c5a959ed277486c98ef` and
`x64-release/098a1cd87d2e480daa989b7579d0f2c0`; their metadata records the baseline
revision, worktree changes and pinned engine. The retained
[quiet-detail contact sheet](../images/polish-quiet/quiet-contact.png) contains
native-size renderer crops. These checks and image inspection leave human
composition, movement-feel, controller and listening acceptance in their existing rows.

### Movement and interaction feedback

Small effects are part of the movement design, including ordinary actions that
do not involve combat. Coordinate the character pose, a brief pixel-art effect
and a new sound cue around the same event.

| Event | Visual and audio treatment |
|---|---|
| Jump takeoff | A small puff or burst at the feet, an immediate push-off pose and a short takeoff sound. Keep the input-to-jump response immediate. |
| Ground landing | A brief contact puff or ring, a small compression/recovery pose and a landing sound. Scale intensity with impact speed, keeping small hops subtle. |
| Running steps | Restrained footstep cues and occasional small contact particles, timed to gait and supported movement. Use surface character where it is readable and affordable. |
| Abrupt stop or reversal | A short skid puff and lean/skid pose when the movement warrants it; avoid constant particles during small corrections. |
| Painted-surface contact | A small paint-coloured fleck or wet contact variation when the contacted surface is actually painted. This decoration must not place paint or change ownership. |
| Firing and paint impact | Weapon-specific motion, muzzle response, projectile shape and splash, with matching new sounds. |
| Damage, elimination and respawn | A readable hurt flash/reaction, elimination burst and brief respawn arrival effect, each with its own restrained cue. |
| Empty paint and recovery | A clear visual response and short sound when firing cannot proceed, plus a recovery cue. Rate-limit repeated empty-fire cues while the button is held. |
| Menu focus and confirmation | Small focus/selection motion paired with distinct navigation, confirm and cancel sounds. |

Trigger takeoff once on a successful jump, and landing once on a genuine transition
from airborne motion to supported ground. Walking across platform seams, remaining
grounded, respawning or drawing the same player in several views must not repeatedly
emit landing effects or sounds. Use contact position and surface information for
placement; suppress unsupported footstep effects while airborne.

Keep squash/stretch, particles and weapon recoil visual unless a gameplay change
is separately intended. Effects must not delay controls, change collision bounds,
obscure footholds or suggest new scoring. Bound their lifetime, count and cue rate,
and check the result with four players moving and firing at once.

### Paint and feedback

Give each weapon a distinct projectile or stream profile and matching impact.
Complete the action chain from firing animation through surface/player contact,
damage, elimination and respawn. Add clear empty-paint and recovery feedback.
Build on the existing surface splash rather than treating it as absent.

Paint should look liquid through authored splat shapes, droplets, edge variation
and brief impact motion. Keep decorative marks consistent with ownership and the
exact scoring geometry. Bound effect lifetimes and counts for four-player play.
Any shake should be restrained and local to the relevant view; preserve the
responsiveness of the shared multiplayer simulation.

**Projectile and surface-paint production pass implemented (2026-10-15,
`POL#11`).** The [implementation and evidence](../polish/polish-paint-effects.md) record
distinct liquid shots and impacts for all five tools, outward splash droplets,
continuous black paint edges, wet settling and immediate repaint tint with
unchanged coverage and credit. The roller remains a contact effect. Source
artwork is reproducible; Debug/Release consumer and hardware renderer checks
cover all palettes and 720p/1080p/QHD four-player views. The current treatment is
approved for this stage; reference-arena composition and human readability are
re-checked in `POL#17` and `POL#24`.

**Player contact feedback implemented (2026-10-15, part of `POL#10`).** The
[implementation and evidence](../polish/polish-combat-feedback.md) add a short, local
white/keylined hurt accent and a detached, team-coloured elimination burst to
the existing action poses and accepted sounds. Repeated hits rate-limit the
accent, and the existing spawn redraw remains the arrival treatment.

**Movement contact particles implemented (2026-10-15, part of `POL#10`).** The
[implementation and evidence](../polish/polish-movement-contact.md) add restrained,
black-keylined step and reversal flecks on the existing audio stride. Painted
support supplies its actual colour and contact point, including adjacent-floor
seams and enemy paint. The effects remain cosmetic and bounded.

**Firing and paint-supply accents implemented (2026-10-15, part of `POL#10`).**
The [implementation and evidence](../polish/polish-weapon-feedback.md) add distinct paid-shot
muzzle phrases to the four ranged tools, a rate-limited empty-paint response and
a brief acknowledgement when a complete shot's paint regenerates. The roller
keeps its contact swash. Aim, firing cadence and paint ownership are unchanged.

**Optional local view shake implemented (2026-10-15, part of `POL#10`).** The
[implementation and evidence](../polish/polish-view-shake.md) add a restrained, bounded
world-camera accent on accepted damage, elimination and heavier landings.
Each player's pane reacts only to that player; the base aiming camera, HUD,
collision and scoring remain stable. Controls / audio exposes a saved View
shake switch from the main menu and pause. The combined
[reduced-effects preference](../polish/polish-reduced-effects.md) is implemented under `POL#13`.

**Shared paper focus and press motion implemented (2026-10-16, part of
`POL#10`).** Title/Home, Options/Credits, Controls / audio, Pad sticks,
Pause/confirmation and End use bounded ornament motion in `MenuFocusMotion`
and `MenuPaperArtwork`. Moving to another visible, enabled focused widget
briefly offsets the detached arrow inward before it settles; initial focus
starts settled. On retained pages, a successful activation such as Apply or a
permitted value adjustment depresses the focused paper face into its existing
shadow, then releases. Repeated accepted presses restart one response rather
than stacking effects.

Labels, the complete card envelope and widget/navigation bounds retain their
coordinates. Actions, transitions and the existing navigation, confirm and cancel
sounds remain immediate. Title proceed, transitions and pops take effect before
an outgoing-card press can be shown. [Shared presentation controls](../menu-presentation.md#shared-paper-focus-and-press-motion)
set the durations, arrow travel and press fraction when a page is constructed.
Applied Reduce effects retains the settled drawing immediately. Suspension,
deactivation, resuming and developer input reset clear interrupted motion;
drawing does not advance it. Results has no shared cursor and stays static.

Verification uses the `menu_focus_motion` consumer case and
`scripts/check-painter.ps1 -Preset x64-debug -MenuMotionOnly` (or `x64-release`),
with evidence under `out/validation/2026-10-16-menu-motion/verification.json`.
Both builds, all 31 consumer cases per preset, ten relevant native menu/resume
scopes per preset and both published-bank startup checks pass. The 60 native
motion PPM captures match between Debug and Release.
Human review of the shared paper motion was accepted with `POL#10` (2026-10-17).

**Setup choice motion implemented (2026-10-16, part of `POL#10`).** Mode and
Player count settle their focus accent inward within the existing padding and
acknowledge accepted value changes with the same bounded press clock. Team
selection contracts the chosen team icon inside its existing canvas; weapon
selection contracts only the tile and border within existing icon padding.
Each player row owns one response for actual choice changes and successful
ready/unready changes. A successful team shuffle acknowledges every row,
including an unchanged team. Initial choices are settled, repeated input
restarts one response, and rejected actions and endpoints do not fake success.

The [shared presentation controls](../menu-presentation.md#setup-selection-motion)
capture durations and the new `selection_inset_fraction` (`0.04`, accepted
range `0` to `0.08`) when the page opens. Tool art, paint masks, supply art,
lettering, badges and input geometry retain their positions. Applied Reduce
effects immediately preserves the settled drawing. Active-time updates advance
the clocks; missing-player and inactive gates, suspension/resume, deactivation,
developer interception and input reset clear interrupted responses. Input
callbacks, readiness, shuffle/random resolution and transitions retain their
existing timing, including the final confirmation's immediate advance.

Verification extends the existing `menu_focus_motion` consumer case and adds
`scripts/check-painter.ps1 -Preset x64-debug -SetupMotionOnly` (or
`x64-release`); the batch evidence is
`out/validation/2026-10-16-setup-motion/verification.json`.
Both builds, all 31 consumer cases per preset, seven relevant native menu/resume
scopes per preset and both published-bank startup checks pass. The 96 native
setup-motion PPM captures match between Debug and Release.
Human review of the shared paper and setup/per-player motion was accepted with
`POL#10` (2026-10-17).
Reference-arena, movement-feel, controller and listening acceptance retain their
existing gates.

**Join and arena-stage motion implemented (2026-10-16, part of `POL#10`).**
Join retains one clock and gutter accent per stable player row. An accepted
claim or release briefly slides and shrinks a thin stripe within the row's
existing left focus padding. Responses start after the final roster refresh;
a release and replacement in the same row produces one bounded response.
Empty rows retain their positions. Connection and input-slot changes clear
interrupted responses quietly, without acknowledging a join that did not occur.
The stripe is absent at rest and with applied Reduce effects.

Arena browsing settles only the existing briefing stripe inward; successful
lock and unlock briefly press that stripe. Captured focus/press clocks and the
existing accent width set the response, clamped within the padding above the
briefing text. Repeated events replace one bounded response. The final Random
confirmation retains its outgoing Random view and music exit; resolving the
stage adds no motion response or visual refresh and preserves the existing
single Random selection draw. Accepted final Start settles any unfinished lock
or browse response before the outgoing fade, without refreshing the displayed
Random text/preview or adding a new pulse.

The [Join and arena-stage presentation boundary](../menu-presentation.md#join-and-arena-stage-motion)
uses no new JSON fields or artwork assets. Lettering, status, heading, roster,
preview and widget/input rectangles retain their positions. The existing
readiness snapshot, final-claim barrier, Player 1 Back behavior, confirmation
and transition timing remain unchanged. Both pages use the shared registered
interruption policy for inactive/missing-player gates, suspension/resume,
deactivation, developer interception and input reset. Drawing never advances
the clocks; applied Reduce effects immediately retains the settled result.

Verification adds
`scripts/check-painter.ps1 -Preset x64-debug -JoinStageMotionOnly` (or
`x64-release`), with batch evidence at
`out/validation/2026-10-16-join-stage-motion/verification.json`.
Both builds, all 31 consumer cases per preset, seven relevant native menu/resume
scopes per preset and both published-bank startup checks pass. The 78 native
Join/Stage PPM captures match between Debug and Release; 45 moving-envelope
comparisons per preset keep every changed pixel inside the authored padding.
The unchanged resume check also verifies rapid final confirmation followed by
focus loss during the outgoing music fade.
All planned menu-focus and selection-motion surfaces are implemented. **The
author accepted them on 2026-10-17** ("menus feel good"), across the shared
paper, setup/per-player choices, Join and arena-stage selection, closing `POL#10`.
Reference-arena, movement-feel, physical-controller and listening acceptance
retain their existing gates.

**Exit condition:** a complete match in the reference arena feels visually coherent
and responsive. Jumping, landing and movement have visible, correctly timed feedback.
Players can recognise shots, hits, empty paint, elimination and respawn with sound
muted. Art does not alter collisions, coverage or attribution, and repeated rendering
or sustained ground contact does not duplicate effects. The idle sprayer drip and
roller contact/settling motion are present, and quiet play has deliberate character.

### Detail across the world, interface and match

Develop a coordinated set of small details beyond the character. These are concrete
directions for the relevant passes; choose variants by testing them in the reference
arena, then carry successful treatments through the rest of the game.

| Moment or object | Treatment and purpose |
|---|---|
| Fresh paint | Give a new splash a brief wet highlight and settling edge before it becomes quieter. Tiny decorative drips can follow gravity along the already-owned face; keep team coverage boundaries exact. |
| Repainting | Let the impact clearly replace the previous team tint within the actual changed area. Friendly impacts can still splash without falsely suggesting a new capture or additional score. |
| Empty and recovering tool | Coordinate a brief tool response with the paint meter. Any visible tank level or gauge must agree with actual ammunition; avoid showing an apparently full tool that cannot fire. |
| Rooms at rest | Select a few details appropriate to the workshop: a slowly turning background fan, a gently swaying sign or cable, an occasional pipe droplet, or distant machinery. Give each room a purpose and some still space. |
| Nearby contact | Consider small local secondary motion, such as a hanging prop rocking near a landing. It must read as decoration and preserve the clear collision silhouette. |
| Repeated sounds | Use a small authored set of footstep/splash variants and restrained variation so repetition stays natural. Retain recognisable event identity and control overlapping cues. |
| Menu focus | Give focus a small, prompt movement or emphasis with a clear pressed state. Transitions should preserve selection context and remain responsive to deliberate navigation. |
| Player ready | A brief character acknowledgement and a clear ready marker make joining and confirmation satisfying. The animation must not hide who is still choosing. |
| Match opening | Let players settle into a ready pose and make the countdown's final beat visually and audibly decisive. Release controls at the established gameplay start. |
| Results | Coordinate the existing fill reveal with restrained motion, replacement sound and a brief winner pose/celebration. Keep contributions and the route to rematch clear, with ties treated deliberately. |

First complete movement/contact and firing/start-stop details, then the signature
idle behaviour, room life and interface/match accents. Each detail needs a named
trigger, purpose, duration, interruption behaviour and visual/audio intensity.
Prototype inexpensive versions in the game before committing to all final frames.

Separate critical feedback, physical secondary motion and ambient life when setting
their intensity. Combat and movement should remain easy to read while decorative
activity can stay quiet. Provide a way to reduce optional shake, flashes and ambient
effects while retaining useful cues. Test the combined experience for repeated
matches, as a charming detail can become tiring when repeated constantly.

**Reduced effects implemented (2026-10-15, `POL#13`).** The saved
[Reduce effects preference](../polish/polish-reduced-effects.md) overrides optional view
shake, omits muzzle bursts/refill rays and quiet figure/drip/released-mist detail,
and retains gameplay contacts, damage, paint, identity and readiness cues. Options
and Pause share its Apply/Back behavior. The replacement audio already supplies
independently cycled, bounded footstep, landing, wet-contact and splash variants.

## 6. Finish the match presentation and extend the treatment

Carry the accepted Paint.exe language through menu artwork, player/weapon cards, stage
preview, HUD, countdown, pause and results. Review typography at actual display
sizes. Preserve the existing clear focus indicators, labels and controls reference.

Improve stage entry, match start, closing countdown and the animated winner reveal.
Show player contributions clearly and make the rematch route easy to follow.
Measure loading pauses before choosing transition behaviour. Preserve the deliberate
withholding of live coverage percentages so the ending remains a reveal.

<a id="level-build-pause-measured-2026-10-17"></a>
**Level build pause measured (2026-10-17, refreshed 2026-10-26; `GAP#5.1` step 0,
`POL#33` complete).** The audit's freeze
(no frame between stage select's last draw and the match's first,
[gap-audit 5.1](../review/gap-audit.md#51-every-screen-change-is-a-hard-cut-and-the-level-build-freezes-on-the-last-menu-frame))
is timed as construction, before the match's first draw. Debug's
[`perf`](../debug-console.md#perf) prints `build <ms>  <stage>  <n>P`:
wall time from the end of the director's `before_level_build` to the top of
`after_level_build`, which includes viewport layout plus `LevelBuilder::build_level`.
Release has no console; the device-free harness links the actual Release game
objects and times only `build_level`. The first four rows retain the 2026-10-17
results, whose one-off Release harness was not kept. The last two rows are fresh
2026-10-26 measurements. Milliseconds on the Ryzen 9 9950X3D:

| stage | Debug in game, 1P | Debug in game, 4P | Release, 1P | Release, 4P |
|---|---|---|---|---|
| `movement_course` | 6.6-7.2 | 6.7-6.8 | 1.5-1.8 | 1.4-1.8 |
| `close_quarters` | 3.6-3.7 | 3.6-4.0 | 0.8-0.9 | 0.7-1.0 |
| `king_of_the_hill` | 7.7-7.8 | 8.1-15.0 | 1.5-2.0 | 1.5-1.9 |
| `turbulence` | 8.6-8.8 | 8.7 | 1.7-2.4 | 1.7-2.2 |
| `crossfeed` | 5.1-5.5 | 5.4-6.3 | 0.6698-0.8756 | 0.6698-0.8916 |
| `press_tower` | 6.1-6.5 | 6.3-6.4 | 0.7542-0.9467 | 0.7453-0.9854 |

**Refresh method and scope.** Each new Debug cell is one actual game launch,
first build plus two `restart`s, with `+wait frames 3 +perf +status` after each
build and a graceful `quit`. Its three ordered build/status blocks confirmed the
stage, count and actual roster. All four launches were requested hidden; sampled
window observations were hidden, nonforeground and 1920x1080. They used fresh,
isolated muted saves, without input synthesis or forced activation. These are
unattended in-game construction samples, not visible-play or frame-pacing captures.
`perf` displays 0.1 ms precision. In first/restart/restart order, Crossfeed was
5.5/5.1/5.3 ms at 1P and 6.3/5.6/5.4 ms at 4P; Press Tower was 6.5/6.2/6.1 ms
at 1P and 6.4/6.3/6.4 ms at 4P.

Release retains every raw QPC interval: seven builds in each of three separate
processes per stage/count, 21 samples per cell and 84 in total. Resource metadata
setup, viewport layout, old-Level destruction, validation and CSV output are
outside the timed call; null texture handles and silent banks create no render or
audio device. Debug also excludes old-Level destruction and resource setup, but
includes layout. Both exclude the first draw. Fixed settings are seed 0,
1920x1080, Blue/Orange, all Sprayers, alternating A/B teams, keyboard first and
idle remaining seats. The 1P opening is off; 4P uses full on the first build and
quick on restarts. The private harness is `/MD /DNDEBUG /O2`, using the accepted
CPU resource seam and the existing Release objects; the original unretained
harness's internal setup is not claimed to be identical.

The first Release Crossfeed 1P process exited 0 with seven valid rows, a PASS
acknowledgement and empty stderr. Its wrapper then failed on an empty-stderr
`.Trim()` before CSV qualification and its immediate post-run quiet check. The
failed receipt is preserved in `pol33-release-native-v1`; a versioned wrapper
independently qualified those seven rows and ran only the remaining 11 processes
(77 new intervals). Pre-run quiet passed for the recovered cell, but its immediate
post-run quiet check did not execute. A later clean scan is not retroactive
evidence of past conditions. The other 11 processes passed their pre/post quiet
guards. This procedural limitation accompanies the retained samples; it is not a
game or build failure.

**Source and evidence pins.** The measured checkout was `e5dac2bd` plus five
pending, already-tested game API changes: `game/objects/level/level.cpp`, `level.h`,
`paintable_object.h`, `structure_paintable.cpp` and `structure_paintable.h`.
It was not a clean-HEAD measurement. The matching acceptance driver/probes make
15 pending paths in total, fully listed and hashed in the private manifests.
The prior game/editor and acceptance qualification remains recorded at `c030c054`
plus that same pending foundation; intervening commits through `e5dac2bd` change
only documentation. Labrador was `1e60fb26c4fdfcd1582c35c6862d8a06cc4c9b09`.
The Debug game SHA256 is
`B17E39A820D253950D2C620426EF0E46D24461699AB79BF295B4F3FA2AAEB17A`;
the Release timing executable is
`C0A10B18DAEC45D48401349F9C7D595D1607F8E3FDB259ADA3020C6827F84EC7`.
All 162 explicitly linked Release objects/libraries, staged assets, source and
producers are pinned in
`out/validation/todo-loop-20261025/pol33-prep-v1/pins-v1.json`
(SHA256 `98AAF12B9DC2FE42DB2294E75382AA7F749B420B419244DF1D4D0B55F979F183`).
The source-only preparation, recovery, original failed receipt, 12 Release process
CSVs and four Debug transcripts remain under that validation root in
`pol33-prep-v1`, `pol33-recovery-v2`, `pol33-release-native-v1`,
`pol33-release-resume-v2`, `pol33-debug-hidden-v2` and `pol33-debug-more-v2`.
The checked aggregate is `pol33-release-resume-v2/summary-v2.json`, SHA256
`6D830522FC4D5875889C5B3C9E759C6D447F99EF57EEB75082D6A60933FB4CE8`;
it hashes all contributing receipts/CSVs/transcripts and retains the recovery
limitation.

**Loading-card reassessment.** Neither new blockout changes the construction-only
conclusion on this machine: the largest new Release interval is 0.9854 ms and the
largest Debug build interval is 6.5 ms, each below one 60 Hz interval (16.67 ms).
These build durations do not establish dropped-frame counts, first-draw or startup
behavior, a supported hardware baseline, or performance on slower machines. They
do not create a construction-time reason for a loading card. Attended visible
performance and gameplay acceptance remain separate gates.

The hard cut itself is UI art for the later `POL#16` pass. The approved gameplay
style leaves room for a fade, a wipe, a redraw or a deliberate cut. Separately,
the startup window was suspected of showing a blank client area during the
asset walk (about 53 ms in Release, an unretained timing). Labrador answered
[report 19](engine-reports-closed.md#19-no-public-later-show-convenience-for-a-hidden-application--needs-more-evidence-cacf112)
by asking for default-visible and native-reveal `x64-release` captures to check
whether the flash occurs between `ShowWindow` and the first present. The author
waived those captures on 2026-11-05 and closed `GAP#5.1`. The captures were not
performed.

Re-measure with `perf` when later blockouts (`POL#17`, `POL#21`) add geometry: the
build makes paint tiles for every paintable face. The Crossfeed and Press Tower
refresh above completed `POL#33` for level construction. First-draw timing and
attended play were outside the measurement.

**Takeoff/landing production puffs implemented (2026-10-15, part of `POL#16`).**
The [drawing and evidence](../polish/polish-feedback.md#paintexe-production-puffs-2026-10-15)
replace the prototype squares with neutral, stepped, black-keylined silhouettes:
a rising takeoff crown and a lower, wider landing cloud. Existing timing,
impact strength, movement and paint ownership are unchanged. These shared cues
apply to all five tools; the reference-arena composition and match/UI treatment
remain open.

**Sniper/bucket quiet paint implemented (2026-10-15, part of `POL#16`).** The
[tool detail and evidence](../polish/polish-tools.md#sniper-residue-and-bucket-runoff)
extend the sprayer's cosmetic residual paint to a restrained precision-nozzle
bead and runoff from the bucket's wet rim stripe. Each has its own authored
attachment, size and quiet interval. This completes those two quiet-tool
details from §4; stage-entry, opening/closing accents and the remaining match/UI
treatment still belong here.

**Monitor scene artwork implemented (2026-10-15, part of `POL#16`).** The
[drawing and evidence](../polish/polish-monitor.md) give the physical computer around
the opening and reveal a stepped black keyline, a pale upper edge, airbrush
shade and small casing details. Notes and other bezel decorations draw over
the picture, including previews, the countdown push, pullback and the
closed-program ending. The story and picture layout keep their existing
behaviour. The remaining opening/closing accents and match/UI treatment stay
open; this does not establish reference-arena composition acceptance.

**Person and cursor artwork implemented (2026-10-15, part of `POL#16`).** The
[foreground drawing and evidence](../polish/polish-monitor.md#person-and-cursor-foreground)
complete the same monitor composition with a coarse dark silhouette contour,
restrained neutral rim and edge shade. Adult, child and mug personas keep their
existing poses. The shaded coarse-cell pointer keeps its tip on the selected
swatch or close button; brief detached click ticks follow the existing reveal
click and are suppressed by Reduce effects.

**Countdown artwork implemented (2026-10-15, part of `POL#16`).** The
[start-signal drawing and evidence](../polish/polish-countdown.md) replace the font-based
number/GO signal with coarse, black-keylined strokes, a stepped paper card and
quiet offset shade. A brief settling pulse and detached pen ticks follow the
existing countdown clock; Reduce effects keeps the settled signal. The shared
device reminders, story push, sound cues, control-release boundary and one-second
GO beat retain their behaviour. Closing/reveal accents and the remaining
interface treatment stay open.

**Closing and reveal accents implemented (2026-10-15, part of `POL#16`).** The
[drawing and evidence](../polish/polish-match-accents.md) give the final ten displayed
seconds a stepped pale clock card with black ink and brief detached pen ticks.
The reveal's exact team-labelled percentages appear on matching paper cards
with team-coloured, ink-outlined lettering only after the existing choice click.
Their local ticks follow that click; Reduce effects retains both settled cards.
Match clocks, sound cues, coverage, story timing and the solo overview keep their
existing behaviour. Menus, cards, stage preview, the remaining HUD, pause and
results treatment remain open, as does reference-arena composition acceptance.

**Fresh wall runoff implemented (2026-10-15, part of `POL#16`).** The
[surface detail](../polish/polish-paint-effects.md#wall-runoff) adds a short, downward
bead and wet trail within contiguous, already-owned wall paint. Each exposed
vertical strip has one bounded slot; opposing/neutral paint and occluded edges
stop it. Reduce effects hides it. Paint coverage, credit and collision remain
exact. Remaining arena and interface work keeps its existing order.

**Reservoir paint supply implemented (2026-10-15, part of `POL#16`).** The
[sprayer and mister windows](../polish/polish-tools.md#reservoir-paint-supply) now lose
and regain liquid rows from actual ammunition, retaining opaque neutral empty
interiors and permanent wet nozzles. Full-canvas layers preserve registration
through continuous aim, both facings and camera scaling. Reduce effects keeps
this information; selection previews show full reservoirs. Gameplay and the
remaining arena/interface work retain their existing behaviour and order.

**Stage-entry header implemented (2026-10-15, part of `POL#16`).** The
[entry drawing and evidence](../polish/polish-countdown.md#stage-entry) add the loaded
arena's name on a stepped paper header during the existing start countdown.
It fits above the signal in every pane layout, clears at GO and remains static
under Reduce effects. Solo practice and story skipping retain their existing
timing. Menus, cards, stage preview, the remaining HUD, pause and results stay
open, with arena production and review retaining their existing gates.

**Live HUD artwork implemented (2026-10-15, part of `POL#16`).** The
[per-pane paper drawing and evidence](../polish/polish-hud.md) carry the countdown's stepped
paper, dark keyline and quiet shade through player labels, health/paint meters
and the ordinary match clock. Labels, roster/device identity, meter quantities
and clock placement retain their existing meaning. The drawing is static under
Reduce effects; the final-ten clock keeps its existing brief ticks. Menus,
cards, stage preview, pause and results remain open, with reference-arena
production and human review retaining their existing gates.

**End-menu artwork and primary continuation implemented (2026-10-15, part of
`POL#16`/`POL#18`).** The [end-of-round page](../polish-plan.md#make-couch-play-comfortable-between-actions-and-rounds)
uses stepped pale paper, dark ink, offset shade and a persistent continuation
card. A detached ink arrow identifies the shared focus. Single matches offer
Rematch first; series keep their round-specific continuation. Remaining menus,
cards, stage preview, pause and results retain their existing owners, along
with the arena and human-review gates.

**Pause and confirmation artwork implemented (2026-10-15, part of `POL#16`).**
The [pause-page drawing and evidence](../polish/polish-pause-menu.md) carry the stepped
paper, dark ink, soft shade and detached focus arrow through ordinary pause,
controller loss and the Restart/Quit questions. Disabled Resume/Restart rows
have separate readable ink; only enabled focus gets a selection card.
The opening device, fallback navigation, safe No default and shared resume
count-in retain their existing rules. Remaining menus, selection cards, stage
preview and results stay open, along with arena production and human review.

**Results artwork implemented (2026-10-15, part of `POL#16`).** The
[results-page drawing and evidence](../polish/polish-results-menu.md) carry the same
stepped paper, dark ink and soft shade through the score panel and labelled
percentage cards. Centered headings and series lines use actual font widths;
the score bar has a neutral unpainted track and a dark keyline. Competitive
shares, solo arena coverage, device-owner contributions, reveal/continue timing
and series flow retain their existing rules. Point sampling keeps neighbouring
atlas colours out of the solid score track. Remaining menus, selection cards
and stage preview stay open, with arena production and human review retaining
their existing gates.

**Title and home artwork implemented (2026-10-15, part of `POL#16`).** The
[entry pages](../polish/polish-main-menu.md) carry the stepped paper, dark ink and quiet
shade onto a neutral surround. The title centers from actual font widths;
Home retains a persistent Play card and detached focus arrow. Existing copy,
actions, prompts and music retain their behavior. Options/Credits, match setup,
selection cards and stage preview remain open, with arena production and human
review retaining their existing gates.

**Options and Credits artwork implemented (2026-10-15, part of `POL#16`).**
The [settings pages](../polish/polish-main-menu.md#options-and-credits) extend the same
stepped paper, dark lettering, neutral surround and detached focus arrow.
Options cards include both label and value; disabled resolution and save
failure have readable separate inks. The complete authored Credits text,
staged changes, Apply, discard, fullscreen preset and Controls/audio return
retain their behavior. Shipped text fits at its natural font size, including
all palette names and the long save-failure status. Controls/audio, match setup, selection
cards and stage preview remain open, with arena and human-review gates unchanged.

**Controls/audio artwork implemented (2026-10-15, part of `POL#16`).** The
[shared settings page](../polish/polish-main-menu.md#controlsaudio) extends the stepped
paper, dark lettering and detached focus arrow to both Options and Pause.
Compact setting cards enclose each label and value; the complete controls
legend and Apply/save status fit beside and below the settings. Pending edits,
SFX audition, Apply, Back discard and the paused match retain their existing
rules. Match setup, selection cards and stage preview remain open, alongside
the existing arena and human-review gates.

**Mode and Player Count artwork implemented (2026-10-16, part of `POL#16`).**
The [setup-page drawing](../polish/polish-main-menu.md#mode-and-player-count) extends the
shared stepped paper, dark ink, neutral surround and detached focus arrow to
the two shared-choice pages. `main_menu.setup_box_size` supplies their common
footer-centered paper. A copy of `main_menu.art` supplies its colours and keyline;
the required `main_menu.setup_focus_padding` (`28, 7`) and
`main_menu.setup_shadow_offset` (`2`) override the card padding and shadow offset.
They preserve pressed-face/keyline clearance while the card with extra shade
clearance fits the existing 100-unit row spacing. The enabled focused row gets the shared card
and existing focus/press motion, with no persistent primary card. Reduce effects
retains the settled artwork. The legacy brand and stripe are suppressed on these two
pages while the controls footer remains visible.

Every existing text anchor, font, scale and logical widget bound is retained.
Text-shadow alpha is zero, preserving the offsets and measured extents while
drawing plain dark lettering. The duration row retains its label/value
positions and fitting path. Choice order, duration cycling, series/solo rules,
Back, device claiming, transitions, RNG and sound/music bindings are unchanged.
The drawing uses the existing solid texel and needs no new artwork asset.

Verification uses the focused `SetupPaperOnly` native scope, with evidence at
`out/validation/2026-10-16-setup-paper/verification.json`.
Both builds and all 31 consumer cases per preset pass, along with sixteen
native runs across eight relevant menu/resume scopes per preset. Each preset
passes 117 independent full-frame checks and 24 motion-envelope checks;
all 174 native PPM captures match between Debug and Release. Four startup
checks pass: the normal published-bank Debug/Release pair and extracted Release
with the published bank and optional-bank fallback under a system-only PATH.
The 53-file Release ZIP contains all 26 reviewed runtime assets byte for byte,
excluding source, debug and private audio; package evidence is in
`out/validation/2026-10-16-setup-paper/package-verification.json`.

Accepted arenas and human
review remain `POL#16`. Reference-arena, movement-feel, physical-controller
and listening acceptance retain their existing gates.

**Join artwork implemented (2026-10-16, part of `POL#16`).** The
[Join page](../polish/polish-main-menu.md#join) reuses the shared setup paper and captured
art overrides on the neutral Home surround, without new data fields or assets.
Its connected rows and bounded gutter acknowledgements use focus ink; reserved
missing and unclaimed rows use disabled ink. Heading and status use ordinary
dark ink. Join has no shared focus cursor, card or arrow. The controls footer
remains visible and the legacy brand is suppressed.

Transparent text shadows preserve fonts, offsets, anchors and logical bounds.
Actual generated row, heading, status and captured-gutter bounds must fit the
paper interior and retain their vertical order. Stable roster holes, claim and
release behavior, readiness barrier, Back/rescue, destinations, RNG and audio
retain their existing rules. Reduce effects and interrupted responses keep the
existing gutter-motion policy.

Verification uses the focused `JoinPaperOnly` scripted-reader scope, with evidence
at `out/validation/2026-10-16-join-paper/verification.json`.
Both builds and all 31 consumer cases per preset pass. The focused native pair
passes across six display sizes, with 216 independent full-frame comparisons
per preset and 162 PPM captures matching byte for byte between Debug and Release.
Seven related menu/resume scopes also pass in both presets, bringing the batch
to sixteen passing native runs; the [owner](../polish/polish-main-menu.md#join) lists them.
The four startup checks pass, including extracted Release with its published
bank and optional-bank fallback under a system-only PATH. The 53-file Release
ZIP contains all 26 reviewed runtime assets byte for byte and excludes source,
debug and private audio; package evidence is in
`out/validation/2026-10-16-join-paper/package-verification.json`.

Accepted arenas and human review
remain `POL#16`; reference-arena, movement-feel (`POL#3`), physical-controller and
listening acceptance retain their existing gates.

**Team Select paper and cards implemented (2026-10-16, part of `POL#16`).**
The [Team Select page](../polish/polish-main-menu.md#team-select) uses a wider shared-style
paper panel and static `focus_fill` cards enclosing each existing player label,
badge and three choice icons. The required `main_menu.team_box_size`
(`1840, 920`) preserves badge/card geometry, while
`main_menu.team_select.warning_position` (`150, 860`) places the existing
both-teams warning below the complete roster. Captured dark ink and transparent
text shadows retain the other fonts, anchors and logical extents. The controls
footer stays visible; there is no shared cursor or arrow.

The page reuses the setup art overrides and existing fill, with no new runtime
asset. Actual card bounds, row order, label/icon separation and warning placement
are checked against the usable paper interior. Atlas/frame choices, live
readiness colours, independent icon motion, Reduce effects, team rules,
shuffle/RNG, recovery and transitions retain their existing behavior.

Batch evidence is at
`out/validation/2026-10-16-team-paper/verification.json`.
Both builds, all 31 consumer cases per preset and the focused `TeamPaperOnly`
native pair pass. Each preset
passes 273 independent full-frame comparisons across six display sizes and
one-to-four-player rosters; fifteen moving cases cover thirty moving row
instances. The 132 PPM captures and CSV evidence match byte for byte between
Debug and Release. Eight related menu/resume scopes also pass in both presets,
bringing the batch to eighteen passing native runs; the
[owner](../polish/polish-main-menu.md#team-select) lists them. Four startup checks pass, including extracted Release with
the published bank and optional-bank fallback under a system-only PATH. Its
53-file ZIP contains all 26 reviewed runtime assets byte for byte and excludes
source, debug and private audio.

Accepted arenas and human review remain
`POL#16`; movement-feel (`POL#3`), reference-arena, physical-controller and
listening acceptance retain their existing gates.

**Weapon Select paper and tiles implemented (2026-10-16, part of `POL#16`).**
The [Weapon Select page](../polish/polish-main-menu.md#weapon-select) uses a wider paper
panel and stepped paper within the existing icon-border envelopes. The required
`main_menu.weapon_box_size` (`1840, 920`) preserves player-badge positions.
Captured setup art supplies the ink and shade; the tile retains its catalog's
sheet/fill, existing rule-width pen and live white/mint readiness face tint.
The original tile/border contraction remains cosmetic; tool, paint and supply
layers, lettering and input geometry stay fixed. No enclosing row card is added.
A fixed cream canvas preserves the preview's protected pixels beneath the
animated readiness surround, with bounded keyline bleed inside existing padding.

Dark lettering has zero-alpha shadows with its existing offsets and logical
extents. The authored description colour now ships as dark ink. Catalog/name,
description/font and artwork snapshots, neutral Random palette preview, final
Random RNG, readiness, recovery and transitions retain their existing rules.
Actual full-row bounds and maximum tile envelopes must fit the paper with
ordered rows, separate columns and positive moving faces. The drawing needs no
new runtime asset.

The focused `WeaponPaperOnly` scripted-reader scope has batch evidence at
`out/validation/2026-10-16-weapon-paper/verification.json`.
Both builds, all 31 consumer cases per preset and twenty native runs pass.
The focused pair passes 482 independent full-frame references per preset;
motion checks cover fifteen moving cases and twenty-one moving row instances. All 148
PPM captures and CSV evidence match byte for byte between Debug and Release,
with the outer profile preserved. Four isolated startup checks pass, including
extracted Release with the published bank and optional-bank fallback under a
system-only PATH. The 53-file Release ZIP contains all 26 reviewed runtime
assets byte for byte and excludes source, debug and private audio.

Accepted arenas and human review remain `POL#16`; movement-feel (`POL#3`),
physical-controller and listening acceptance retain their existing gates.

**Stage Select paper and briefing implemented (2026-10-16, part of `POL#16`).**
The [Stage Select page](../polish/polish-main-menu.md#stage-select) uses a shared-style
outer panel and a `focus_fill` briefing card, with the required
`main_menu.stage_box_size` (`1840, 920`). The briefing artwork encloses the
authored rectangle and actual text/status/hint bounds with pen/shadow clearance,
and follows actual refreshes without changing the authored layout or fit budget.
The new required `stage_select.selected_ink` supplies dark confirmed name/status
ink; the preview edge retains its live mint selection tint. The briefing label
and goal use captured focus ink; other static labels use captured ordinary ink.
Paper text has transparent retained shadows. Random's light question mark
and shadow remain on the existing dark preview.

StagePreview rendering, text/font snapshots, fitting, eligibility, browsing,
lock/unlock, recovery, final Random draw/outgoing view, stripe motion, input and
music handoff retain their existing behavior. Actual card containment and
preview separation are checked, without new arena content or runtime assets.

Batch evidence is at
`out/validation/2026-10-16-stage-paper/verification.json`.
Both builds and all 31 consumer cases per preset pass. The focused
`StagePaperOnly` scripted-reader pair passes 711 full-frame and 711 exact
preview references per preset, with fifteen moving cases, 123 pending-fade rows
and the immutable outer profile retained. All 246 PPM captures and CSV evidence
match byte for byte between Debug and Release. Ten related menu/resume scopes
also pass in both presets, bringing the batch to twenty-two passing native runs;
the [owner](../polish/polish-main-menu.md#stage-select) lists them. Four isolated startup checks
pass, including extracted Release with its published bank and optional-bank
fallback under a system-only PATH. The 53-file ZIP contains all 26 reviewed
runtime assets byte for byte and excludes source, debug and private audio.

Accepted-arena artwork is `POL#16`. On 2026-11-14 each arena then in Random
received its own backdrop in the approved kit
([per-arena backdrops](../polish/polish-terrain.md#per-arena-backdrops-pol16-2026-11-14)):
a printworks for Press Tower, a loading yard for Slab Yard, a paint warehouse
for Close Quarters and painter's-kit landmarks for Crossfeed. What remains is
the author's look at them on a real GPU and in play; the later UI art pass
stays deferred.
The human presentation/readability review it would have folded in (`POL#24`)
was waived on 2026-11-05 and not performed. The current material/prop kit is
approved for this development stage.
The [development order](../polish-plan.md#development-order-2026-10-17) starts with `POL#17`'s
level improvement, then movement tuning (`POL#3`), then small iterative changes
to both, with weapon tuning (`POL#27`) as the layout and movement settle.
Physical-controller and listening acceptance were waived on 2026-11-05 and not
performed.

Once the reference match meets its exit conditions, extend the approved character
poses and feedback to every weapon and finish the other accepted arena blockouts.
Give each arena its own material palette, landmarks and background composition.
Recheck gameplay after decoration, as visual emphasis can change route choices.

Carry the replacement audio through every arena, weapon and menu. Synchronise
movement, firing, UI and results cues with their visual events and review the
complete match's pacing and mix by ear using the new set.

**Exit condition:** a new player can join, identify their character and team,
understand the painting objective and controls, finish a match and rematch with
minimal explanation. All three arenas and all five weapons meet the same standard.

## 7. Acceptance and delivery

The reference milestone uses accepted Crossfeed, the approved environment and
animated character, all five tool treatments, stable
camera framing, movement polish and complete paint/damage/respawn feedback, taken
from setup through results. Include jump/landing/contact effects and replacement
audio for that complete experience, the idle muzzle drip, tool settling, character
idle motion and a few purposeful signs of life in the room. Review it in motion and
by ear before expanding asset production.

**Status, 2026-11-05.** For the reference milestone the author accepted the
built match as it stands and **waived** the attended parts of this section,
which were **not performed**: the finish review and fresh-player observations
below (`POL#24`), the physical-controller sessions (`POL#18`, the pad half of
`POL#3`), the attended performance captures and supported hardware baseline
(`POL#25`), the listening passes (`ROAD#3`) and the clean-PC Release check
(`ROAD#1`). The procedure stays as written for a later pass; nothing in this
section has been recorded as passed by those waivers.

Use a repeatable finish review for each major pass:

1. Watch an idle scene long enough to see occasional details, then move, aim,
   jump, land, fire, stop, exhaust paint and recover. Review the transitions too.
2. Repeat the same sequence with individual details disabled. Retain and refine
   details that contribute clear material, weight, state or personality; adjust
   those that draw attention without helping the experience. Seeded still
   frames of each detail off come from
   [`review_finish_details`](#finish-review-detail-ab-script-pol43).
3. Review at normal speed and actual display size, with audio on and muted. Use
   slow motion only to diagnose contact, attachment and timing problems.
4. Repeat in four-player combat and through pause, death, respawn and rematch.
   Quiet details must not multiply with view count, pile up or obscure action.
5. Get fresh-player observations about responsiveness, readability, tool identity
   and what still feels unfinished. Record concrete changes and repeat the review.
   Note each fresh player's shooter experience and how often their group plays,
   and whether they needed anyone to explain the game (persona P2's hypotheses),
   and, when the mouse seat plays with pads, whether pads lose fights to it
   (story B8); see [design-process.md](../design-process.md#open-points-for-the-author).

The finish gate combines technical acceptance with this play-and-observe review.
The reference match must look coherent, feel satisfying in repeated ordinary play,
and remain readable under pressure before its treatment becomes the production
standard. Count of assets, particles or completed tasks is not a quality metric.

For each implementation increment, retain a short evidence record:

- Game/engine revisions, configuration, stage revision, display, player count,
  input devices, team assignments, weapons and changed tuning.
- Matched screenshots and short clips before/after, including four-player combat.
- Movement/route failures, spawn pressure, painting distribution, readability and
  pacing observations. Name unresolved questions and the next experiment.
- Measured frame pacing and effect behaviour against the intended 60 fps target
  on a recorded reference machine. Set the supported hardware baseline before
  claiming performance acceptance. The [capture workflow](../polish/polish-frame-pacing.md)
  records bounded rendered intervals and machine/load metadata; hidden or shared-load
  diagnostics do not qualify the baseline.

Qualify these cases across the finished content:

| Check | Required evidence |
|---|---|
| Display | 720p, 1080p and QHD; one through four views; resize/fullscreen; stable framing, readable UI and pixel treatment. |
| Controls and movement | Keyboard/mouse and physical controllers; aim sweeps, required jumps, drops, collisions and buffered-input edge cases. |
| Action feedback | One takeoff effect per successful jump and one landing effect per actual landing; small hops, long falls, platform seams, slopes, pause and respawn; correct contact placement and no duplicate cues across views. |
| Quiet detail | Occasional muzzle drip, grounded idle motion and room life; correct attachments at aim angles/facing, no synchronised crowd of identical loops, pause/teardown behaviour and no effect on ammunition, damage or paint scoring. |
| Finish and restraint | Repeated action sequences and matches, comparisons with details disabled, actual four-player size, and reduced-effects settings that preserve information. Record human feedback and remaining rough transitions. |
| Level play | Two- and four-player matches, side swaps, all three arenas and all five weapons; route, spawn, paint-distribution and pacing notes. Exercise three-player sessions too. |
| Combat readability | Clean and heavily painted arenas, all palettes, crowded effects and muted audio. |
| Audio replacement | Complete old-to-new/retired inventory, source/permission records, no legacy audio in the finished bank or ZIP, and playback from the extracted release without private files. Check missing-bank fallback separately. |
| Audio quality | Listening passes for one, two and four players; movement/weapon identity, music balance, event timing, cue overlap, loops, volume settings, pause/focus/reconnect and transitions. |
| Session flow | Join, disconnect/reconnect, focus change, pause/settings, restart, draw, series completion, rematch and return to menu. |
| Correctness | Relevant retained consumer acceptance checks, Debug/Release builds and startup checks; release asset/package inspection for changed runtime content. |
| Editor | For editor changes, run its document/GUI checks. For level changes, reopen saved files and verify them in the game; editor validation alone does not prove playability. |

Add focused regression coverage where gameplay mechanisms change, such as jump
buffering, camera mapping, event emission or paint ownership. Automated checks
establish correctness; physical playtests and visual review establish readability
and feel. Keep the existing
outstanding clean-Windows deployment check in the release acceptance work.

Work stays in the game and its content, preserving its OOP design. Use the pinned
engine's existing interfaces; if an actual missing capability blocks an accepted
slice, record the client exhibit in [engine reports](../review/engine-reports.md) and
handle the engine change in Labrador. Balance numbers belong in tuning, presentation
choices in presentation data, and arena layout and decoration in level data.

Continue the gameplay artwork under the accepted Paint.exe rules. The workshop
comparison is historical; its retired presentation choices do not gate production.
On 2026-10-15 the author requested initial movement and puff decisions now,
with further tuning as the game develops. The [movement decisions](
../arenas/movement-course.md#initial-movement-decisions-2026-10-15) and
[feedback values](../polish/polish-feedback.md#authored-prototype-values) record them.

The author accepted the current movement on 2026-11-05 (`POL#3`); its
physical-controller half was waived that day and not performed. A later review
with keyboard/mouse and physical controllers, feedback enabled and disabled,
camera motion and aim sweeps would feed later tuning alongside the new character
poses and audio; it does not block implementing the remaining game.
Progress is gated by the exit conditions above, with each completed increment small
enough to review, validate and commit independently.

### Finish-review detail A/B script (`POL#43`)

**Done (2026-10-30).** Step 2 of the finish review above ("individual details
disabled") now has a repeatable form. `presentation.json` has ten `enabled`
flags: `hud.cursor_marker`, `hud.teammate_marker`, `player_identity`,
`combat_feedback`, `blocked_shot`, `idle_drip`, `weapon_feedback`,
`movement_feedback`, `tool_motion` and `figure.quiet`.

[`review_finish_details.cfg`](../../scripts/debug/review_finish_details.cfg), with
the helpers `finish_details_flag` and `finish_details_pass`, follows the
`review_feedback_ab` structure on Crossfeed with seed 7 and four seats: seat 1
(the keyboard seat) and seats 2-3 are paint bots, and seat 4 stands still
(`bot 4 idle`) with a sprayer, because a drip and the figure's quiet motion
appear only on a settled painter. It photographs three paused frames counted
from GO, `t07s`, `t17s` and `t54s`, once with every detail on (`all_on`) and once
per flag with that flag off (`no_<detail>`): 33 PNGs in
`screens\review-finish-details-<time>\`. Every variant uses
`tune <flag> off restart`, live-scoped flags included, so all eleven replay the
same seeded match from a fresh build; the flag is turned back on after its pass.
The script ends with `tune.reset presentation` and `tune.diff presentation`,
then puts back the strip, folder, bots, seed and timescale. It leaves seat 4's
sprayer and the Crossfeed match.

The frames were chosen from one-second sweeps over the first 60 match seconds:
`t07s` and `t17s` have seat 4's drip, `t17s` a blocked shot, `t54s` a hit
(combat feedback), and all three have teammate markers, quiet figures, tool
motion and weapon and movement feedback. The cursor marker is drawn at the real
mouse pointer while it is inside the window. A Debug bot on the keyboard seat
does not hide it, so its frames depend on where the pointer is.

[`scripts/check-finish-details.ps1`](../../scripts/check-finish-details.ps1) is the
opt-in local runner, like `check-debug-console.ps1`, whose driver it reuses. It
needs Windows PowerShell 5.1 because the driver does not compile under pwsh 7.
It launches `+exec review_finish_details +quit` on an isolated profile and
parks the pointer at 56%/25% of the client area, in the second pane's sky. It
requires a clean exit, no error or stopped script, 33 named PNGs, three
checksums per variant, the frames' hash, update and paint equal across all
eleven variants, and `tune.diff: no edits` after the last checksum. `bursts` is
reported but not compared, because it counts movement feedback. It writes
`finish-details-report.txt` listing, per variant, which frames differ from
`all_on` by bytes. That list is evidence for a person, not a pass condition.

Validation on 2026-10-30, Debug on MattPC, about 165 seconds per run:
`check-finish-details.ps1` passed twice. The checksums were `afa5d0f51a8185fa`
at update 601, `57ef68e8b67e8415` at 1201 and `5d0bd18ca9725af4` at 3421, equal
in every variant. All 33 PNGs were byte-identical between the two launches.
Every flag changed at least one frame: `combat_feedback` only `t54s`,
`blocked_shot` only `t17s`, and the other eight all three. The
`debug_console` acceptance case follows and lints the three new scripts (35
shipped files). Evidence is under `out/validation/finish-details/`.

This decides nothing about which details stay, are refined or cut. That was the
attended finish review (`POL#24`), which the author waived on 2026-11-05 without
it being performed: every detail stays as shipped, and these frames remain the
material for any later review.

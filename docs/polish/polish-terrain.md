# Tool Props terrain, shadows and backdrop (`POL#9`)

Implemented 2026-10-18. This page owns the terrain kit's rules, its runtime shape and
its stage approval and future work. The art rules it follows are the accepted
[Paint.exe rules](../polish-plan.md#1-establish-the-art-and-display-rules) (Tool Props
terrain, airbrush shadows, Zoom 400%) and the author's Muted Day palette. The picture
it was built to is the world the author chose that palette in, in the
[box-head builder](https://claude.ai/artifact/47ANdGfpipyeFa1W527cJq) (a private Claude artifact): drawn
stationery on tiled ground, airbrush speckle under floating platforms, and a crude
drawing of hills, trees, a house, clouds, a sun and birds behind.

## What it looks like

Every collision object in the five current levels wears a **material**, a drawing of
a piece of stationery that fills its collision shape exactly:

| Material | Worn by | Drawing |
|---|---|---|
| `ground` | solid structures; the big paintable floors | Halved-bond tile courses with black joints in the top four courses; about one joint in ten slips a cell off the bond, keyed on its world position ([drawing mistakes](../drawing-mistakes-research.md#7-recommendation-and-stages)), `ground_shade` below. Scoring faces use the common white primer described below. |
| `pencil` | long paintable platforms and walls | `pencil_body` with a shaded lower facet; an eraser and ferrule at the end away from the stage's mirror line, a cut wood end with its graphite core toward it. A pencil across the mirror line is cut at both ends; one standing up has its eraser at the top; one shorter than four times its thickness (or 60 units) has no end caps. |
| `eraser` | tall paintable blocks (King of the Hill's tiers) | `eraser_fill`, a keylined `eraser_shade` lower third and one shine dash below the paint band. |
| `paint_tin` | King of the Hill's summit | Metal tin side on: rim, `prop_accent` label band, shaded side. |
| `ruler` | jump-through platforms and fences | Light `ruler_fill` with tick marks rising from the lower edge (short every 16 units, long every 80). |
| `set_square` | ramps | A `metal_light` triangle stepped in whole cells inside the collision triangle, its engraved inner triangle drawn as a line, not a hole. |

Behind the terrain, each arena's decorations are a `paper` sky over the whole
out-of-bounds rectangle, rolling `bg_far` hills on the floor line, two kinds of tree,
a house, clouds, a sun with a flat little face and two flights of birds, all from the
`terrain` sheet. Under every exposed underside of a flat platform an airbrush shadow
hangs: baked speckle tiles, dense `shadow_deep` near the platform thinning to
`shadow`.

## Paintable and sealed faces (2026-10-24)

**A smooth white primer band accepts paint; a dark edge with light diagonal
hatching rejects it.** This shared face treatment applies to Close Quarters,
King of the Hill, Turbulence, Movement Course and Crossfeed. Material still
describes the object; the edge finish describes what paint does there.

Primer follows the actual exposed scoring strips built by `StructurePaintable`,
including authored `paintable_faces` and the builder's burial clipping. It marks
only the top of a top-only platform, and also the sides or underside when those
faces score. The same ruler can therefore be paintable in Crossfeed and sealed
in another level without asking the player to remember a level-specific rule.
The old ground-only light lip is removed.

Every material draws its sealed edges first; rectangular faces share the same
hatched band, and set-square ramps carry it along their slope. White primer
covers the scoring intervals with a dark inner border. All primer is drawn
before splashes and owned surface paint, so a neutral adjoining face cannot
overwrite a team's colour at a corner. Team paint replaces the white band;
sealed faces retain their hatching. Primer is clipped to the collision rectangle,
including thin one-way supports. This changes drawing only: level geometry,
collision, enabled scoring faces, paint area and ownership stay as authored.

The treatment needs inspection in clean and heavily painted gameplay panes,
especially four-player views and thin platforms. Renderer and geometry checks
support that review; recognising the distinction at speed remains part of the
human reference-arena readability review (`POL#17`/`POL#24`).

Retained native-size examples: [face comparison](../images/polish-terrain/surface-finish-board-720p.png)
and [one four-player Crossfeed pane](../images/polish-terrain/surface-finish-crossfeed-4p-pane-720p.png).
The comparison includes paintable/sealed thin rulers, top-only/all-face blocks,
a buried interval and a partly painted corner.

Validation evidence is under `out/validation/surface-finish-20261024/`:

- Debug and Release builds and all 42 consumer acceptance cases pass in each
  preset. The terrain case requires all five levels, checks the shared sealed
  finish and masked spans, and retains the shape, deterministic drawing and
  miniature silhouette checks. Existing paint and Crossfeed cases retain their
  authored score budgets and collision assertions.
- `check-painter.ps1 -SurfaceFinishOnly` checks literal primer/sealed ruler,
  enabled/disabled face, buried interval and owned-corner pixels at half,
  quarter and eighth scale, including fractional translation and miniature
  drawing. Each preset retains 20 real-Level clean/heavy 1P/4P context frames,
  50 native pane crops and two synthetic detail crops, with 52 readbacks.
  Frozen drawing preserves public state, paint ownership, player credit, RNG
  and Debug replay fingerprints. Stations and heavy-paint contacts are controlled
  fixture inputs; these are not route or multiplayer balance observations.
  Final runs are Debug `native/x64-debug/80078fbbe49243a4825f546669e860fe/`
  and Release `native/x64-release/6affb2211c10436b858a9dc213345f46/`;
  all 72 PPM files match byte-for-byte (`native-reconciliation.json`).
- Both normal startup checks pass with the accepted audio bank, isolated saves,
  system-only PATH, per-monitor-v2 DPI and graceful shutdown.
- The complete Debug `-MiniatureTerrainOnly` matrix passes in
  `native/x64-debug/9b407444fb2147a0b1b838286483ea00/`: independent projection,
  material, Scene/culling, StagePreview and all four older levels' 1P/4P story
  paths at 720p/1080p/QHD, including resize return.

The miniature resize oracle also records the Movement Course's active cameras
returning two floating-point steps away in Y in 1P and 4P (the 1P difference is
299 player/roller pixels; terrain is identical). In that specific state it
requires exact X/scale and controller/view agreement, permits at most four Y
steps per pane, temporarily restores all starting cameras for an exact whole-frame
comparison, then restores and verifies the returned cameras. Other resize beats
retain direct equality. This is fixture handling of camera history; gameplay
camera code is unchanged.

## Rules

- **One cell is four world units**, as the painter's. Keylines are one cell. Interior
  detail (ticks, tile joints) sits on the world grid so neighbours line up; outlines
  sit on the exact edges, so sizes that are not whole cells lose part of an interior
  cell, never an outline. Miniature overview, monitor and stage-preview views use
  the pixel treatment below when a cell projects below one pixel; gameplay keeps
  the authored drawing.
- **The drawing never leaves the collision shape.** No overhang, no hole in a
  walkable, no tip beyond the rectangle (the pencil's cut end is the honest version of
  its sharpened one). If it is black-lined you can stand on it; backdrop props are
  lined in `bg_line`, never black, and never look solid.
- **Outlines, sealed edges and end caps go only on exposed faces.** The same exposed-interval
  test that decides where paint can land (`paint_face_geometry.h`) decides where
  terrain is outlined, so abutting and stacked pieces (King of the Hill's castle, the
  Turbulence divider's ledge) read as one surface rather than a seam.
- **Thin rulers keep one keyline.** Under five cells thick the lower (or right) edge
  stays open. Their scoring top is smooth white; a sealed top retains the dark
  hatched finish, with no second outline consuming the thin board.
- **Material fits type.** `ground` on solid or paintable structures, `pencil`,
  `eraser` and `paint_tin` on paintable ones, `ruler` on jump-throughs, `set_square`
  on ramps only. The game, the editor and the schema refuse anything else
  ([level format](../level-format.md)). An object without a material keeps the legacy
  stretched frame.
- **Hues live in texels; tints stay grey.** Every JSON `colour` is still a grey (the
  terrain's and backdrop's are `WHITE`); Muted Day's muted hues reach the screen only
  through the `terrain` sheet's swatch frames and backdrop drawings, which the art
  build refuses to contain any colour outside the palette. No team hue appears in the
  scenery ([backstory](../backstory.md)).
- **Shadows land on the backdrop only.** They are plain scene objects drawn before
  every structure, so terrain and paint always cover them. One object per exposed
  underside, each culled by its own extent.

## Runtime

- [`TerrainMaterial`](../../game/objects/terrain/terrain_material.h) is a small hierarchy, in
  the game's OOP grain: the base resolves the swatch frames and replays a quad list;
  `OrientedTerrainMaterial` lays its drawing along the long axis; `GroundMaterial`,
  `PencilMaterial`, `RulerMaterial`, `EraserMaterial`, `PaintTinMaterial` and
  `SetSquareMaterial` each work their drawing out once, at construction, into an
  immutable list of swatch quads. Ordinary drawing only replays it. The explicit
  miniature path projects that same drawing for each view without mutating it.
  A `Structure` owns its material. Its ordinary virtual `draw` selects the normal
  or miniature material painter from a prepared path flag; it uses the stretched
  frame when no material is present. `StructurePaintable` calls that base painter
  once before drawing its primer and paint overlays.
- `StructurePaintable` overlays smooth white primer from its real scoring strips,
  then draws splashes, owned paint and runoff. Normal and miniature views share
  that face selection; the material's collision tag never decides paintability.
- [`AirbrushShadow`](../../game/objects/terrain/airbrush_shadow.h) lays the four baked speckle
  tiles along a span on the world grid, choosing a variant by grid index and cropping
  the last tile rather than stretching it.
- `LevelObjectBuilder` reads `material`, computes each object's exposed faces and the
  stage's mirror line (pencils point their erasers away from it, so mirrored halves
  stay mirrored), and builds the shadows. Level and the stage-select preview both
  take the shadows from it, so the preview shows the same arena.
- The [`terrain` sheet](../../game/art/terrain/README.md) is built by
  `scripts/build-terrain-art.ps1` from `game/art/terrain/terrain.json`.
- The opening and reveal's monitor palette uses those same swatch frames with a
  WHITE tint; its colours have no second RGB list in presentation data.

## Checks

`scripts/acceptance/terrain.cpp` builds every shipped stage and requires that every
collision object has a material fitting its type, that every quad lies inside the
collision rectangle (and, for ramps, inside the triangle), that two builds draw the
same quads, that each object stays within a quad budget, that every shadow hangs
under a real underside inside its cull bounds, that every backdrop is untinted on
paper, and that the material table refuses what it does not draw. Level-format and
editor acceptance cover the field ([level editor](../level-editor.md)).

The terrain case also checks miniature projection at native and subpixel scales,
negative/fractional camera origins, exposed seams, thin rulers, surviving
major marks and unchanged ramp pixel occupancy. These are geometry/raster rules,
not human style acceptance.

`terrain.cpp` remains the case's entry, holding the stage checks, the shared
geometry helpers and the material refusals; the cloud drift, miniature projection
and landmark checks live beside it in `scripts/acceptance/terrain/`
(`cloud_checks.h`, `miniature_checks.h`, `landmark_checks.h`).

## Decisions made while building it

These implementation choices are included in the author's 2026-10-20 stage
approval below; each remains easy to reverse.

- **Tool Props over the warehouse brief.** The plan's warehouse direction predates the
  2026-10-09 switch to Paint.exe. The kit follows the accepted Tool Props rule and the
  mockup the author chose Muted Day in. The paint workshop and supply warehouse remain
  Close Quarters' *subject*: its own backdrop and landmarks are fitted with its
  blockout (`POL#17`).
- **Which material each existing piece wears**: solids are ground, jump-throughs are
  rulers, long paintables pencils, tall ones erasers, the King of the Hill summit a
  paint tin. The 2026-10-24 face finish above makes paintability explicit independently
  of that material assignment.
- **The one-cell keyline**, matching the figure, with thin rulers keeping only the top
  one.
- **Paint covers the outline.** The paint band (12 units, keyline at its inner edge)
  sits over the top of the material, so a painted top's outer edge is the team colour
  against the sky. In the 2026-10-18 shots that reads clearly for every pair checked;
  if yellow or green on paper proves weak in play, the alternative is to redraw the
  outer keyline over the paint.

## Monitor palette coherence (2026-10-18)

The monitor's old row of 15 greys is replaced by the kit's 26 role swatches,
followed by the one empty slot the story is about. `opening.palette_sheet` and
`opening.palette_frames` in `presentation.json` name the atlas and the ordered
frames. The face and highlight roles deliberately remain separate white cells,
as they are in the kit. A later palette edit changes the shared atlas texels.

The row keeps square cells and visible gutters, shrinking together to fit the
program's width. The picker pair, including its panel and outline, stays inside
the picture above the row. The cursor follows these fitted targets through the
opening and reveal; saving fills only the final slot. The existing picture,
glass, opening/reveal timing and gameplay cameras retain their layout.

Startup checks the sheet and each indexed frame before a match can use it,
requiring positive square swatches with zero authored origins. Missing, empty or
wrongly typed fields and missing resources report their presentation keys.

Validation on 2026-10-18:

- Debug and Release build under `/W4 /WX` and pass all 36 consumer cases. The
  story/audio case also checks the shipped role order, malformed fields, missing
  resources, displaced/nonsquare frames and valid custom palettes.
- Both focused D3D11 monitor matrices pass on the NVIDIA GeForce RTX 5080 at
  640x480, 1024x768, 720p, 1080p and QHD, plus pushed framing. Actual pixels match
  all 26 Muted Day cells in order, with square cells and visible gutters. Preview
  and saving retain every existing swatch; the picker and panel remain contained.
  Existing 2P/4P opening/reveal/winner/draw, solo bypass, cursor targeting,
  reduced-effects and frozen raster/state/RNG checks pass; Debug also preserves
  replay fingerprints.
- Isolated Debug and Release startup pass with the accepted bank, a system-only
  PATH and graceful shutdown. `git diff --check` passes.

The retained [story preview at 720p](../images/polish-terrain/monitor-palette-story-720p.png)
shows the row with the arena; native-size palette/picker crops are retained for
[1280x720](../images/polish-terrain/monitor-palette-1280.png) and
[640x480](../images/polish-terrain/monitor-palette-640.png).
Local evidence is under `out/validation/monitor-palette/` and `out/acceptance/`.
Renderer run IDs are Debug `cab6344d19ea4df6a077b7f879b996e6` and Release
`40276642ba4c4c4e865b8bbce23d5c95`. The author's later stage approval is recorded below.

## Quiet cloud drift (2026-10-18)

The existing 23 clouds now drift slowly behind the four arenas. Each follows a
bounded horizontal cycle, with a 32- or 48-unit excursion and a 48–72-second
period. Different starting phases and periods keep neighbouring clouds from
moving in lockstep. Position changes in four-world-unit cells, preserving the
drawn grid. The atlas, palette and collision silhouettes are unchanged.

`Visual` entries opt in through the level's optional `drift` object
([format](../level-format.md#decorative-drift)). The authored rectangle is the
stationary anchor. [`DriftingVisual`](../../game/objects/terrain/drifting_visual.h) owns a
bounded cosmetic clock; Scene advances it once per world update, independently
of how many views draw it. Draws only read the chosen position. Pause, count-in,
the opening and the ending freeze it with the world. Rebuilding the stage starts
from its authored phase, and stage previews retain that initial pose.

Reduce effects immediately draws each cloud at its stationary anchor, including
when changed while paused. Its clock stays frozen while reduced and resumes
from the held phase when detail returns. Culling includes both drift extremes,
the anchor, authored frame origins and view-pixel quantization. Drift has no
collision, paint, audio or gameplay-randomness role.

The runtime, editor and schema check the optional fields. The editor's existing
numeric inspector can edit them; undo/redo and save/reopen retain them and
unknown metadata. A plain `Visual` without `drift` remains stationary.

Validation on 2026-10-18:

- Debug and Release build under `/W4 /WX` and pass all 36 consumer cases. The
  terrain case covers every shipped cloud, deterministic restart and phases,
  full-cycle bounds, four-unit snapping, large/nonpositive/nonfinite ticks,
  RNG independence, live reduction and named invalid-content diagnostics.
- Both editor document suites and hidden launch/selection/close checks pass.
  Drift checks cover schema agreement, numeric/type limits, float conversion,
  transactional inspector edits, history and metadata-preserving save/reopen.
- `scripts/check-painter.ps1 -Preset x64-debug -SkipBuild -DriftOnly` and its
  Release counterpart pass on the NVIDIA GeForce RTX 5080. Real D3D11 cloud
  rasters match the old static art at zero phase, move to distinct extremes
  and return exactly after a cycle at 1P/4P 720p, 1080p and QHD. Direct draws
  agree with Scene when only a drifting edge enters the view. Projected
  bounds, immediate reduction, held phases, frozen redraw/RNG and resize
  round trips pass. Actual arena captures preserve simulation observations
  and Debug replay fingerprints during drawing.
- Isolated Debug and Release startup pass with the accepted bank and a
  system-only PATH. The 55-file Release ZIP builds; all four packaged levels
  byte-match their sources, required runtimes and accepted audio are present,
  and no development files are packaged. Its extracted copy also passes
  isolated startup and graceful shutdown. `git diff --check` passes.

Retained native-size evidence includes the
[cloud/culling crops at 720p](../images/polish-terrain/cloud-drift-culling-720p.png),
Close Quarters [early](../images/polish-terrain/cloud-drift-cq-early-720p.png) and
[12 seconds later](../images/polish-terrain/cloud-drift-cq-later-720p.png), and a
[4P 1080p sky composition](../images/polish-terrain/cloud-drift-cq-4p-sky-1080p.png). The last
fixture explicitly places the real players above the platforms so the normal
cameras show clouds; it establishes no route or jump reachability. These are
art/renderer checks; the author's later stage approval is recorded below.

The probe first framed cloud_3. The selected C2 camera
([crossfeed.md](../arenas/crossfeed.md), 1280-unit minimum world width)
shows 720 world units of height in each 4P 1080p pane, and Close Quarters'
`camera_bounds` top is y 4300. A cloud's top therefore cannot project below
`(y - 4300) * 0.75` px. cloud_3 (y 4414) stays at 85.5 px in every 4P
composition. That is inside the probe's 120 px HUD band, although the
capture shows it clear of the actual HUD panels, under the clock. cloud_1 and
cloud_5 are in the same position. Since 2026-10-28 the fixture places the
roster right of cloud_4 (y 4551, 188 px). It still requires the cloud's whole
drift span to sit inside pane 1, below 120 px and above the bottom 100 px.
Whether the high clouds should move clear of the 4P HUD band is an art
decision that has not been made.

Local evidence is under `out/validation/cloud-drift/` and `out/acceptance/`.
Final renderer run IDs are Debug `d47fffce9a4342f3ade57904128a1741` and Release
`3b239ecb30a345f3bce5c803adfe3f1d`.

## Small-view terrain readability (2026-10-18)

The overview, monitor picture and Stage Select preview keep useful exposed
terrain strokes when the four-unit drawing cell projects below one pixel.
The old drawing lost some keylines and ruler marks because both projected
edges of their quads truncated to the same pixel. Changing the sampler would
not recover a quad with no area.

Materials now record which quads are exposed strokes or ruler marks while
constructing their unchanged authored drawing. The miniature path grows an
exposed stroke inward to one view pixel, clipped to its own filled extent.
Buried faces remain unlined. Ramp strokes stay within their original stepped
row bands, retaining the projected silhouette rather than inventing a ledge.
Incidental brick joints and engraved interior lines keep their ordinary
projection; the treatment does not widen everything drawn in black.

One-pixel miniature rulers retain their light silhouette; at two pixels the
sealed substrate can survive beneath one leading keyline. At these tiny overview
scales, primer and hatch detail can merge or disappear through pixel quantization;
the gameplay face treatment is not a promise of per-face recognition in a miniature.
Larger rulers can retain their opposite edge and marks where the sealed bands
leave room. Marks need three pixels of spacing to remain separate, so major marks
can survive after minor marks become unresolvable. No palette, atlas, collision shape, paint
budget, gameplay camera or world-grid value changes.

`TerrainMaterial::paint_miniature` reads the view's camera from the draw list
(`DrawList::camera()`), which the caller has set. At one pixel per cell or above
it calls the ordinary painting path. Smaller drawings use viewport-local integer
rectangles and restore the caller's camera; their point sampler remains unchanged.
Each paintable structure draws its material, primer, splashes, owned paint and
runoff in that order, with the base material and paint overlay each drawn once.

**`POL#29` integration (2026-10-24).** A `Structure`
now owns an explicit miniature flag. Its ordinary virtual `draw` chooses the
material painter directly, so overview and monitor rendering can call
`Scene::draw` without a second client traversal. Scene owns the view append
offset, scenery-before-collision order, culling and per-view fan-out, including
the existing monitor overlay. The production `miniature_view` files and Level's
borrowed scenery mirror are retired by this change; Scene continues owning the
objects, including shadows, idle drips and debug station labels.

The flag is selected by path, never inferred from camera scale. Level prepares
it for construction, zero-dt refreshes and state transitions: opening/reveal and
overview paths use miniature art, while ordinary active/countdown paths use the
authored drawing. The existing pre-draw `refresh_layout` preparation also
refreshes the choice before Scene starts its workers. Drawing itself reads that
choice through each view's own draw list and does not mutate shared object state.
A small active four-player pane therefore remains an ordinary gameplay view.

StagePreview keeps its `UiWidget` traversal, supplied draw list, pane, camera
restoration and decorative order. It marks newly built structures as miniature
when the selected stage is prepared, then uses their ordinary virtual `draw`.
It has no render-time structure dispatch. The explicit `Structure::draw_miniature`
and `StructurePaintable::draw_miniature` methods remain unchanged as the native
probe's independent old-path oracle; this change does not delete every legacy
miniature API. Engine [report 20](../records/engine-reports-closed.md#20-scene-drawing-gives-client-objects-no-view-context--accepted-narrowed-11ec1fc)
provides the view context without changing the virtual draw contract.

The integration checks compare actual `Scene::draw` frames against the
separate frozen legacy traversal, retaining order, append-offset, cull, material,
paint-ownership, frozen state/RNG and Debug fingerprint oracles. Miniature terrain
and story coverage explicitly includes Crossfeed alongside the four earlier
stages at 1P/4P and 720p/1080p/QHD. Landmark and parallax coverage retains the four
arenas with authored brush-pot/tape-roll placements; no Crossfeed prop coverage
is implied. The parallax prototype remains local to the probe and the shipped
backdrops remain static.

A separate actual four-player Crossfeed Level checks eleven construction/story
path states. Its three 320x480 readbacks compare ordinary active drawing,
a deliberately wrong miniature flag and zero-dt restoration. Both builds measure
`min(480/1080, 160/1280) = 0.125` in the physical 160x240 panes. The source-derived
floor-bottom witness at local (32,211) is ordinary metal_dark `6E7275` versus
miniature keyline `000000`. Forcing the wrong mode changes 607 pixels in each
build; zero-dt restoration recovers exact pixels/state/paint/RNG and Debug
fingerprints. Each run records eleven path rows, three counterexample rows,
two zero-dt refreshes and 642 positive-time updates.

**Qualification (2026-10-24).** Debug and Release game/editor builds and the
`terrain` and `paint` CPU cases pass (four case runs). MiniatureTerrain,
Landmark and Parallax native modes pass in both presets. MiniatureTerrain has
459 CSV rows per preset, including all five stage previews and actual story
contexts. Landmark/Parallax retain the four authored prop stages. Exact
source/binary/content pins and per-mode receipts are reconciled in
`out/validation/miniature-scene-20261024/validation-reconciliation-v4.json`.

Miniature/Landmark retain their qualified v3 probe binaries. Fresh v4 Parallax
probes use the accepted C2 height/pane-width scale before seeding the previous
camera. That correction changes only the Parallax fixture's local view setup;
the other components' executed source and all production producers remain
unchanged. The first Miniature run exposed an inherited per-stage positive-delta
assumption: Crossfeed's preview can match ordinary pixels, while all five exact
references and the original four positive-delta guards remain. The first
Parallax run exposed its stale height-only camera expectation. Both failed
receipts and source-derived corrections are retained; no production values or
pixel tolerances were changed to satisfy those fixtures.

Previous dated evidence below remains the evidence for its own implementation.
The existing Release ZIP predates this integration; no new package was produced
by these checks. Renderer checks establish no human readability,
comfort, balance, physical-pad, listening or uncontended-performance acceptance.
The existing art treatment remains included in the author's 2026-10-20 stage
approval below.

Retained native-size crops from a 1280x720 window compare the Close Quarters
Stage Select preview [before](../images/polish-terrain/small-view-cq-legacy-720p.png)
and [with the miniature treatment](../images/polish-terrain/small-view-cq-adapted-720p.png).
The [four-player monitor picture](../images/polish-terrain/small-view-monitor-720p.png)
shows the same treatment in the opening. These captures support renderer review;
they do not replace readability review in play.

Validation on 2026-10-18:

- Debug and Release build under `/W4 /WX` and pass all 36 consumer cases each.
  The terrain case independently checks known exposed/masked edges, touching
  ground, horizontal/vertical ruler marks and light bodies, ramp occupancy,
  every shipped material, fractional/negative projection and invalid cameras.
- `scripts/check-painter.ps1 -Preset x64-debug -SkipBuild -MiniatureTerrainOnly`
  and its Release counterpart pass on the NVIDIA GeForce RTX 5080. Each records
  379 comparisons; both CSVs and all 46 retained capture pairs are byte-identical.
  Checks include independent pixel oracles, owned-paint dominance, ordinary
  material/Scene parity, culling and append offsets, actual StagePreview panes,
  all four arenas at 1P/4P framing and 720p/1080p/QHD, real story/overview and
  solo-bypass paths, frozen observations/RNG/Debug fingerprints and resize returns.
- Both `-StagePaperOnly` regressions pass, retaining the independent complete
  paper/text oracle, original physical preview pane/camera, all shipped stages,
  Random latching, ordinary destinations, live recovery and reduction checks.
- Both `-MonitorOnly` regressions pass. The original shipped full-drift story
  captures remain. A second identical 2P/4P story uses a private stage copy with
  only five decorative cloud `drift` fields removed; reinserting them must
  reproduce the original JSON. This isolates click accents from the legitimate
  cloud-to-anchor change under Reduce effects. Six before/at/after comparisons
  retain timing, containment, state, draw-RNG and Debug fingerprint assertions;
  41 story records and compact cursor/card crops accompany the original captures.
- Four hidden isolated startups pass with a system-only PATH and per-monitor-v2
  DPI awareness: Debug and Release beside their builds, the extracted Release
  ZIP, and a separate package copy with only its bank removed. All shut down
  gracefully. The 55-file ZIP retains all 28 reviewed runtime assets, accepted
  audio/provenance, runtimes and licences; Release developer RTTI is absent.

Local evidence is under `out/validation/miniature-terrain/`; the consumer runner's
new optional `-OutputDirectory` keeps this batch's CPU evidence separate from
earlier runs. Initial native fixture failures and their diagnoses remain there:
explicit float arguments, capacity for the prefix-view check, the stale monitor
comparison and its newly declared third-party header path were repaired without
changing production after the builds. Miniature/Stage paper results retain exact
source-hash proof that subsequent edits affect only the monitor fixture/runner.
Rendering was muted and may have shared the machine with Unreal validation;
these checks establish no listening, physical-pad or performance acceptance.

| Native scope | Debug run | Release run |
|---|---|---|
| Miniature terrain | `04f6840b7e344f31996eba4d8d8a0363` | `215ddb09e4c243c4b3da7d81eb360c79` |
| Monitor | `384c0f05495744998586d217693486da` | `06ca1dc8100f40a99a0e7dd25a067800` |
| Stage paper | `576301748e6c438db96b4d15368e4c67` | `52e2ed07aebc47748e7cc8a4163e15f0` |

## Reusable static landmarks (2026-10-19)

The kit adds a brush pot and tape roll, each used once in the four arenas present on 2026-10-19.
They are quiet background silhouettes in the existing backdrop roles, with
`bg_line` outlines rather than the black edges that identify walkable terrain.
There are no captions, team colours or new runtime types. Both use ordinary
WHITE-tinted `Visual` entries at their authored atlas size: 256x320 and 256x160.
They remain stationary under pause and Reduce effects.

The placements form part of the current environment kit approved with the
painter and tools on 2026-10-20; they remain provisional as layouts evolve. Each
sits behind an existing floor or platform, whose collision and
paint cover the decoration. Close Quarters uses the two lower side regions;
King of the Hill uses the lower castle interior; Turbulence uses the side
chambers; the Movement Course uses a short-gap landing and the right runway.
This adds reusable room details to the existing layouts. Close Quarters' own
composition and fitting to a redesigned blockout remain with `POL#17`.

The atlas appends a new shelf after the original 39 frames. Every old frame's
coordinates and the full original 2048x596 texel region are retained; the
expanded atlas is 2048x920. The recipe and generator remain the editable source,
and the [lineup](../../game/art/terrain/lineup.png) includes both silhouettes. The
completed `POL#29` change keeps these objects static: game and overview/monitor
views use Scene's scenery order, while StagePreview retains its supplied-list
traversal. The dated placement and validation record here covers those four
arenas; it does not add brush pots or tape rolls to Crossfeed.

Validation on 2026-10-19: both builds and all 38 consumer CPU cases per preset
pass under `/W4 /WX`. The terrain case checks actual DDS/frame resolution,
each arena's exact two native-size placements and drawing order, ordinary
static Visuals, conservative fractional-camera culling, restart/time/reduction
invariance and gameplay RNG. Existing material, cloud and miniature checks pass.
Two complete art regenerations produce byte-identical PNG, JSON, DDS and lineup.
The first reproduction exposed desktop-dependent ClearType fringes in lineup
labels; explicit bitmap text rendering fixes those labels without changing the
atlas. Both initial outputs and the original generator are retained as evidence.
An independent byte/pixel proof also passes: removing only the two inserted
decorations restores each original level byte-for-byte, including collision,
spawns, bounds, sound and stations. The previous recipe data, all 39 frame
definitions and every texel in the original atlas region are unchanged. Source
PNG and runtime DDS pixels agree; the two additions use only backdrop roles,
constant four-by-four cells and transparent gutters.

`scripts/check-painter.ps1 -Preset x64-debug -SkipBuild -LandmarkOnly` and its
Release counterpart pass. Each makes 48 clean/heavy paired comparisons, or 96
primary coverage states: all four arenas, three team pairs, 1P/4P pane layouts
and 720p/1080p. These static Scene compositions use each arena's unchanged
authored overview bounds. Actual projectile contacts establish more than 99%
owned paint area; every prop retains visible pixels. Independent raw-atlas draws
replace only the two landmark calls before actual terrain and paint, including
the King of the Hill ruler that visibly crosses the brush handles.

Supplementary checks cover 64 native clipped-edge cases, eight actual StagePreview
size cases and 24 actual Level monitor/overview size cases. Scratch twin stages
omit only the two decorations, with reconstruction checked against the original.
Frozen state, paint attribution, RNG, Debug fingerprints, solo monitor bypass,
static Reduce effects behavior and resize returns pass. Each preset records all
1,100 reference/repeat render readbacks separately from its primary case count,
and retains exactly eight compact clean/heavy crops. All 12 CSV/PPM files are
byte-identical between presets; the contact sheet was inspected. These are
scripted composition and renderer checks. Human style/route readability,
listening, physical pads and uncontended performance remain unaccepted.

Both editor document suites and their three hidden launch/selection/close
checks per preset pass. A fresh 55-file Release ZIP retains all 28 reviewed
runtime assets, accepted audio/provenance, runtimes and licences, with developer
RTTI absent. Four isolated system-only-PATH startups pass with per-monitor-v2
DPI awareness and graceful shutdown: both builds, the extracted ZIP, and a
separate bank-free package copy. No existing artifacts or source bank were
deleted. Local receipts, source snapshots and initial failure evidence are
under `out/validation/terrain-landmarks/`.
The evidence-only helper's initial PowerShell compatibility failures are retained
alongside its final passed proof; they changed no game content.

## Parallax comparison prototype

The comparison belongs to the native painter probe, with the shipped rendering
path and content kept static. It compares the existing scene with two small
horizontal offsets: distant sun/cloud/bird art at two percent of camera travel,
capped at 32 world units, and the same distant motion plus hills at one percent,
capped at 16. Displacements snap to the existing four-unit pencil cells. The
anchor is the authored overview's horizontal center; each view calculates its
own displacement from its visible world center. Every hill uses the same
offset, preserving the overlapping joins. Vertical movement is excluded: the
hill bottoms already meet the foreground floors with no spare artwork below.

House/tree details, brush pots, tape rolls, shadows, terrain and paint keep the
ordinary camera. Each moving range gets a local camera for both drawing and
culling, then restores the ordinary one. The cloud's existing conservative
drift bounds remain valid in that camera; there is no per-view object mutation,
extra world update, random draw, asset rewrite or new scene owner.

Primary comparisons use scenery built from the current arenas, with clean or
measured heavy paint. They use the actual `PlayerCamera` framing policy,
camera bounds and authored spawn centers, plus explicitly placed focus points
near the landmarks, at 1P/4P. A far layer outside those
views is recorded as such; the probe does not zoom out to make motion visible.
This is a scenery comparison through the current framing policy, rather than
an active player match or a claim about route reachability. The compact paired
captures include both 1P and 4P context.

CSV cull-candidate counts use the objects' conservative bounds; they do not
claim that every candidate contributes a visible pixel. Separate frame-wide
pixel deltas measure static-to-distant and distant-to-distant-plus-hills changes.
Per-view rows repeat those frame-wide deltas; the totals count each frame once.

The explicit-camera traversal is local to the probe. Labrador's `Scene`
culls before an object's `draw(DrawList&)`, which can now read its view's
camera from the list ([report 20](../records/engine-reports-closed.md#20-scene-drawing-gives-client-objects-no-view-context--accepted-narrowed-11ec1fc));
its callback runs after the world.
Runtime adoption would need a separate review of world ordering, scene-owned
object admission/retirement, overlays and rendering cost. The current preview,
editor, monitor and overview paths retain their static behavior; Reduce effects
and zero prototype motion use the static comparison path.

Validation on 2026-10-19: `scripts/check-painter.ps1 -Preset x64-debug -SkipBuild -ParallaxOnly`
and its Release counterpart pass under `/W4 /WX`.
Each preset covers 32 primary contexts: four arenas, clean/heavy paint, 1P/4P
and two camera poses at 720p. Supplementary checks cover clipped layer edges,
fractional and negative camera origins, displacement caps, independent views,
1080p and return to 720p, static StagePreview, zero motion, Reduce effects,
ordinary Scene/static parity, anchor cameras and frozen state/paint/RNG.
An independent raw-atlas reference checks moving decorations without using
the candidate layer-camera helper. Black/white masks compare opaque static
coverage against the static image; transparent holes and partial shadows are
excluded. Matching prop-reference samples prove agreement with that reference,
not a prop's unique contribution when another object has the same colour.

Each preset records 372 render readbacks, 80 primary per-view CSV rows and 48
supplementary rows. Exactly eight native 1536x720 comparison sheets show static,
distant and distant-plus-hills columns, with a 1P crop above a 4P crop. The eight
PPMs total 26,542,208 bytes per preset; all 12 CSV/PPM files are byte-identical
between Debug and Release. Counting each primary frame once gives 60,742
static-to-distant changed pixels and 141,418 additional hill-changed pixels.
Fourteen of the 32 contexts have no distant change, and fourteen have no
additional hill change; current framing can exclude those layers.

Visual inspection of all eight sheets finds small decoration/hill-outline
shifts, with foreground landmarks, terrain and heavy paint staying aligned.
The comparison establishes no readability improvement. Keep the shipped
backdrops static and retain the prototype for possible future iteration.
These are scripted scenery comparisons, with explicit focus placement, rather
than active-match traversal, human acceptance or uncontended performance data.

Receipts and source archives are under `out/validation/parallax-prototype/`.
The initial compile failure and its source are retained: value-initializing the
fixture's `PlayerCamera` fixes MSVC's `/WX` uninitialized-const warning; both
presets then pass. Game code, content, executables and staged presentation are
unchanged from the verified Arena-count batch (`76a607a`). Its two game builds,
38 CPU cases per preset and two isolated accepted-bank/DPI-v2 startups are
retained baseline evidence, not newly rerun checks for this probe-only change.

## Stage approval and remaining environment work (2026-10-20)

The author has seen and approved the current environment kit for this early
development stage, including its small-view treatment and reusable static
landmarks. This closes the current-arena review held by `POL#9` and supplies the
working art baseline for the next phase. It does not freeze the kit or establish
final quality, and records no particular device, play session or test result.
The retained parallax comparison recommends keeping the current static backdrop.

- Close Quarters' own backdrop and fitting the kit to its blockout were left
  with `POL#17`, which closed when the author accepted Crossfeed as the
  reference arena (2026-10-25). Close Quarters is now preserved as a
  comparison, so its own backdrop is not planned; it returns under `POL#16`
  only if Close Quarters is taken forward.
- Per-arena palette, composition and production remain in `POL#16`/`POL#21`.
- Signage and captioned Paint-artefact jokes still need the author's wording
  (`POL#35`, deferred to the `POL#16` production pass); further room life
  remains open to iteration.
- Physical-controller, audio and performance acceptance retain their separate
  owners.

## Ready implementation slices (2026-10-18)

The small-view treatment, reusable static landmarks and current-arena parallax
comparison above are implemented, with checks and evidence retained. The shipped
treatment and landmarks are included in the author's 2026-10-20 approval of the
current stage. That approval closes the current style gate; these implementation
checks alone did not do so. The comparison supplies no reason to change the
shipped static backdrop. Runtime parallax would need a separately
scoped implementation and the world-traversal review described above.
Captioned jokes need the author's wording and do not gate non-text landmarks.
Close Quarters' own composition and fitting the kit to revised geometry stay
with `POL#17`, with readability rechecked in `POL#24`; further per-arena production
stays with `POL#16`/`POL#21`.

## Per-arena backdrops (`POL#16`, 2026-11-14)

The four arenas in Random on 2026-11-14 gained backdrops in the same kit.
Twenty-four arena props (`press_*`, `yard_*`, `cq_*`, `cf_*`) follow the original
eleven in the [recipe](../../game/art/terrain/terrain.json). The build packs them on the
landmark shelves, growing the atlas to 2048x3232 while every original frame keeps
its coordinates. Each arena's brief, prop list, layering and checks are in its
own doc: [Press Tower](../arenas/press-tower.md), [Slab Yard](../arenas/turbulence.md),
[Close Quarters](../arenas/close-quarters.md) and [Crossfeed](../arenas/crossfeed.md).

- The palette is unchanged. Props draw only with the five backdrop roles, so
  each arena's identity is its composition, its props and its mix of structure
  materials; per-arena hues would change the accepted 26-role contract and
  remain the author's call.
- Close Quarters is now a paint warehouse interior. It no longer uses the
  countryside kit or drifting clouds, so the cloud-drift crops above are a
  dated record of the old composition; Movement Course, King of the Hill and
  Turbulence keep the drifting clouds.
- In the 2026-11-14 baseline, no arena carried lettering: signs and labels were blank boards (`POL#35`).
- **Updated post-2026-12-13 (`POL#16` / `POL#35`).** Crossfeed now renders
  `ArenaCanvasLayer` (the `#F2F2EC` drafting canvas) and `CrossfeedGagsLayer`
  ([arena_backdrop.h](../../game/objects/terrain/arena_backdrop.h)) with six
  localised `menu_text.arena_gags` captions (`cloud_marquee`, `slot_sixteen`,
  `sun_label`, `ctrl_z_sign`, `drafts_label`, `untitled_bar` in
  [presentation.json](../../game/content/presentation.json)), awaiting
  `POL#16`/`POL#35` author review.
- The author still needs to review these four backdrops on a real GPU and in
  play for props that read as platforms or cover.

Sluice Works joined Random on 2026-11-20. Its stage guide describes the pump-hall
art and the [couch check for tanks and trestles](../arenas/sluice-works.md#play-review).

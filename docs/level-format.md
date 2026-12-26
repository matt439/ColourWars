# Level format 1

A level is one UTF-8 JSON object. Start from [editor/template.json](../editor/template.json)
or **File > New** in the [level editor](level-editor.md). The template uses shipped
resources and supplies a closed grey room, a paintable floor and four spawns per
team. It is an authoring example, outside the runtime asset list and manifest;
copy it before editing. Its geometry is not an accepted arena design.

The format's key names, object and collision vocabulary, material table and
size [limits](#limits) have one engine-free owner, [level_format.h](../game/contracts/level_format.h), which the game's
loader and the editor both read; the stations, gates, movers and slabs keep their
rules in the contracts it names.
[level.schema.json](../game/contracts/level.schema.json), beside it, is a JSON Schema Draft-04 structural check,
compatible with the repository's bundled RapidJSON `SchemaValidator`. The runtime
still validates through [LevelLoadedInfo](../game/objects/level/level_loaded_info.cpp),
[LevelObjectBuilder](../game/objects/level/level_object_builder.cpp) and loaded assets.
Passing the schema alone does not establish that a stage loads or plays correctly.

## Version and compatibility

Write `"format": 1` on new files. An absent `format` is accepted as legacy format
1. An explicit version must be the JSON integer `1`; a string, boolean, null,
decimal representation such as `1.0`, or another integer is rejected before the
level is decoded. Every level registered in `game/content/manifest.json` and
newly created editor documents write the version. Opening a legacy file does not require rewriting unrelated fields.

Unknown keys are ignored by the runtime, including `_comment`, per-object `name`
and metadata belonging to an authoring tool. The editor preserves unknown keys
when loading, editing and saving. The schema consequently allows additional
properties at every object. An ignored field does not become an extension point:
for example, adding `rotation`, `velocity`, `layout` or `layer_depth` does not
rotate, move, position or reorder a level object. Unsupported `type` and
`collision_type` values are errors.

Old historical JSON examples (previously under `game/art/archive/levels/`,
removed from the live tree on 2026-12-20) remain in Git history; all used
`level_name` instead of the current metadata and some carried unsupported
object tags, so `base.json` there is not a template for the current loader. The
Publisher documents in [game/art/sources/levels](../game/art/sources/levels)
are layout source material, not runtime assets.

## Complete runtime source admission (`ROAD#33`)

**Done (2026-10-28).** The runtime now enforces the documented UTF-8,
single-object source contract, including unknown keys and values. Its existing
private fingerprint parse validates encoding, then checked the complete owned
snapshot for raw NUL bytes that an explicit-length parse can otherwise treat
as end-of-input (the engine has done that since `v0.3.0`; see below). Newly rejected data names the source and original byte offset.

The engine syntax parse and format check still run first, preserving their
diagnostic precedence.

**Changed at the engine `v0.3.0` bump (2026-11-03).** The engine's own
`parse_json` now refuses a raw NUL anywhere in its input ("Reject raw NUL
bytes throughout JSON input" in the engine's `CHANGES.md`), so the client's
NUL scan in `hash_stage_snapshot` could no longer be reached and is deleted.
A raw NUL is now an engine syntax refusal, so it outranks the format check:
`{"format":2}` followed by NUL and more bytes reports the NUL, not the
unsupported format. `user_stages` pins the new order. The two parses, one owned snapshot, BOM behavior,
decoded values and semantic hash algorithm/version are unchanged. No engine,
submodule, schema or gameplay change was needed at the time.

The actual private-file baseline reproduced acceptance of a complete stage
followed by raw NUL and suffix bytes. Both presets now pass raw-NUL/BOM suffix
refusal, 24 malformed UTF-8 key/value/BOM cases, exact offsets, unchanged
syntax/format precedence, valid UTF-8/escaped-NUL/equal-number hash equivalence
and cached-snapshot checks. A mixed private scan retains its valid sibling and
refuses malformed files before registry publication. Runtime assets remain
byte-identical and no player's stage folder is used.

Both game builds, the full `user_stages`, `level_format` and `debug_console`
cases, and native stage-scan details pass. Independent review and final source
immutability checks pass. Attended editor play, wording and hardware gates
remain separate.

Evidence under `out/validation/implementation-loop-20261028/`: failing baseline
`road33-baseline/e9a3468ea16645848abbdf0ea273f176`; Debug build/console/user-stage
results in `road33-candidate/47497c7e22ac4733b6042b40e458358f`; remaining Debug
checks and full Release qualification in
`road33-recovery/c6852b42363d4db4bf2f876e1dd01da0`.

## Root fields

| Key | Type | Meaning |
|---|---|---|
| `format` | Optional integer | `1`; omission selects legacy format 1. |
| `display_name` | String | Authored stage label. Startup checks it against the game's drawable text rules and fonts. A shipped stage is drawn by its `presentation.json` `menu_text.stage_names` entry, whose English must equal this byte for byte ([Stage names](localisation.md#stage-names)); a user stage draws this itself. |
| `icon_frame` | String | Existing frame in `sprite_sheet_1`. Required legacy icon metadata; stage selection now draws a live arena preview. |
| `include_in_random` | Optional boolean | Defaults to `true`; `false` keeps an experimental stage out of Random without removing its explicit menu entry. A [user stage](feature-roadmap.md#user-stages-road16) defaults to `false` instead: it joins Random only when its file says `true` (since 2026-11-05). |
| `backdrop` | Optional string | Optional arena backdrop mode. Currently only `"crossfeed_canvas"`, which reads Crossfeed-specific anchor coordinates (`paper_sky`, `cloud_a`, `sun`, etc.) from string-named decorative entries; omit on other arenas. |
| `sound` | Object | Bank identifier and independent optional music/sting pairs, below. |
| `spawn_locations` | Object | `team_a` and `team_b` arrays of points, at least four entries each. |
| `level_bounds` | Object | All four named rectangles, below. |
| `stations` | Optional array | Named developer-console destinations, each with an optional practice `lesson`; defaults to no authored stations. |
| `paint_fill` | Optional object | Paint-fill trigger/receiver feature ([Paint fill](#paint-fill)); omitted on arenas without one. |
| `collision_objects` | Array | Structures, paintable structures and ramps; may be empty, at most 512 entries ([Limits](#limits)). |
| `non_collision_objects` | Array | Decorative `Visual` entries; may be empty, at most 512 entries. |

Keys and enum spellings are case sensitive. JSON numbers may be integral or
fractional except `format`, which uses the integer representation. Coordinates
become game `float` values. Use ordinary finite world coordinates: a JSON number
can overflow or underflow a game float even though a schema accepts it (the
opt-in `reader_mutations` case feeds such numbers to the reader and requires a
load or a refusal). Required
fields have no implicit default unless this document names one. Empty strings
are not useful asset identifiers; loaded-resource lookup determines whether a
sheet, frame, bank or effect actually exists.

## Coordinates, bounds and spawns

World coordinates increase rightward on X and downward on Y. They are game
units, independent of display resolution and split-screen layout. Level files
do not choose the match's player count, layout, weapons, palette, duration or
series length; setup and tuning supply those values.

Each `level_bounds` member uses the following encoding:

```json
{ "x": 0, "y": 0, "width": 3000, "height": 1400 }
```

| Bounds key | Purpose |
|---|---|
| `out_of_bounds` | Scene retirement boundary. Leaving it retires projectiles; a player whose box leaves it is eliminated, credited to nobody, and respawns. |
| `camera_bounds` | Limits the player-follow camera. |
| `zoom_out_start_bounds` | Authored start framing for the ending camera transition. |
| `zoom_out_finish_bounds` | Authored end/overview framing; also the editor's initial arena view. |

All four require finite coordinates and positive width/height, with every edge
within 1,048,576 units of the origin and neither side longer than that
([Limits](#limits)). They are separate
rectangles: the loader does not require them to nest or enforce an aspect ratio.
Only object rectangles, not these bounds, accept `rectangle_tlbr`.

**Leaving the arena is an elimination.** A player whose box lies wholly
outside `out_of_bounds` is eliminated at the end of that tick, as a fatal hit
would be, with nobody credited for it, and respawns at its spawn after the
normal delay
([`REV#1`](review/2026-11-10-project-review.md#a-player-leaving-the-arena-ends-the-process-rev1)).
A gap in the walls, floor or ceiling is therefore a pit, not an error, and the
loader does not check that an arena is enclosed. Put `out_of_bounds` where a
fall should end: a player keeps falling until its whole box is past the edge.
Spawns must stay inside it (below), or a player would be eliminated on every
respawn.

Spawn entries are `{ "x": 100, "y": 1075 }`, the character's **top-left**, not its
feet or centre. Character size comes from `tuning.player.size`; the template
places the current 52-by-120 character five units above the floor. The loader
checks each point is inside `out_of_bounds`, including its edges. This point
test does not prove the whole character fits, has a supporting floor or avoids
overlap with terrain or other players. Test those conditions in play.

Team A spawn X coordinates must be strictly left of
`out_of_bounds.x + out_of_bounds.width / 2`; Team B coordinates must be at or
right of that midpoint. Each array needs at least four points even if the
intended match has fewer players. Players consume their own team's points in
roster order; the first player on Team B uses `team_b[0]`, regardless of their
device slot or view index. The same position is retained for respawn.

## Objects and geometry

Every object needs `type`, `sheet_name`, `frame_name` and `colour`. Collision
objects also need an allowed `collision_type` and may name a `material`
([Materials](#materials)). A `name` is optional authoring
metadata: the editor uses a string name as its list label, and the runtime
inspects string `name` metadata when binding `paint_fill` objects or
`crossfeed_canvas` backdrop anchors (non-string `name` values are ignored by
backdrop anchor lookup).

| Array | `type` | Allowed `collision_type` | Geometry and extra fields |
|---|---|---|---|
| `collision_objects` | `Structure` | `STRUCTURE`, `STRUCTURE_JUMP_THROUGH` | Rectangle; optional `material`. Fixed solid or jump-through terrain; no scoring paint. |
| `collision_objects` | `StructurePaintable` | `STRUCTURE_PAINTABLE`, `STRUCTURE_JUMP_THROUGH` | Rectangle plus all four `paintable_faces` booleans; optional `material`, `gate` (`"paint"`, solid static only) and horizontal or vertical `motion` (vertical requires `STRUCTURE_PAINTABLE`). Paint-scoring solid or jump-through terrain. |
| `collision_objects` | `FixedSlabPaintable` | `STRUCTURE_FIXED_SLAB` | `slab` (`x`, `y`, `rise`: `"left"` or `"right"`), required `material: "eraser"` and all four `paintable_faces` booleans; fixed 160x80x24 scored slope (no sprite fields or motion). |
| `collision_objects` | `StructureRamp` | `STRUCTURE_RAMP_RIGHT`, `STRUCTURE_RAMP_LEFT` | `triangle` with six coordinates; optional `material`. Fixed ramp collision; no scoring paint. |
| `non_collision_objects` | `Visual` | None is read | Rectangle; optional `drift`. Decorative art with no collision or score; backdrop props use sheet `terrain`. |

Flat terrain and visuals use either of these object members:

```json
"rectangle": { "x": 100, "y": 600, "width": 400, "height": 40 }
```

```json
"rectangle_tlbr": { "left": 100, "top": 600, "right": 500, "bottom": 640 }
```

Width and height must be finite and positive; for TLBR, `right > left` and
`bottom > top`. Every edge lies within 1,048,576 units of the origin and
neither side is longer than that; a ramp's `triangle` meets the same rule on
its bounding box ([Limits](#limits)). If both encodings are present, `rectangle` takes precedence and
the runtime ignores `rectangle_tlbr`, even if that ignored field is malformed.
The schema preserves that precedence. Neither encoding accepts anchor names,
relative positions or a layout expression.

### Horizontal paintable motion

A flat `StructurePaintable` may add:

```json
"motion": { "type": "horizontal", "travel_x": 120, "period": 6.4, "phase": 0.25 }
```

The rectangle is the **leftmost anchor**, rather than the initial world pose.
The body travels right by `travel_x`, then returns along the same horizontal
path. `period` is the complete round trip in seconds. `phase` is a fraction of
that trip: 0 is the left endpoint departing right, 0.5 is the right endpoint
departing left, and 0.25 starts halfway to the right endpoint. The initial pose
is used by gameplay, culling and the stage preview; paint and credit stay on
the object's local faces. Omission retains the original static object path.

All four fields are required. Travel must be finite and positive and reach a
distinct representable endpoint. The full period must span at least two fixed
simulation steps (currently 1/30 second); phase must remain in [0,1) after float
conversion. The anchor and endpoint must have finite, positive represented
edges. Both solid and jump-through paintables are supported. Motion on plain
structures, ramps or visuals, a motion `type` other than `horizontal` or
[`vertical`](#vertical-lift-motion), and `axis`, `travel_y` or `rotation` in a
horizontal record are errors, as are a `drive` other than `cycle` or `paint`
and the paint-drive rules below. Other unknown keys remain ignored metadata,
as elsewhere in format 1; they do not add motion capabilities.

A mover may instead be a **paint ferry**:

```json
"motion": { "type": "horizontal", "travel_x": 320, "period": 4, "phase": 0,
            "drive": "paint", "team_a_heads": "right" }
```

`drive` is `"cycle"` (the default, the triangular round trip above) or
`"paint"`. A paint drive moves along the outgoing leg only while one team holds
more of the mover's own paint, by area over all its faces: toward
`team_a_heads` (`"right"` or `"left"`) for team A, and the other way for team
B. It holds on a tie, including no paint, and stops at either end. Its speed is
a cycle's leg speed, `2 * travel_x / period`. `phase` must be in [0, 0.5],
where 0 is the left end and 0.5 the right. `team_a_heads` is required with a
paint drive and refused with a cycle. The game's loader and the
[editor](level-editor.md#moving-structure-authoring-gapd5) read both fields
through one rule in `game/contracts/horizontal_motion_contract.h`, so the editor refuses
a bad record before save and the game refuses it at load.

This is the existing horizontal triangular mover, with its existing safety
limits. On both startup source validation (`validate_stage_objects`) and actual
Level admission, the entire platform envelope and expanded standing corridor
must lie inside Scene bounds and clear every other structure over its complete
path, and the actual player dimensions/rates must leave safe relative
displacement at the fixed step. Two individually valid records can therefore
still fail when combined into a stage; the JSON schema alone cannot establish
this scene-level contract.

Moving anchors do not permanently bury static paint or terrain edges and do
not leave a static airbrush shadow. A material-bearing moving platform casts
the existing translated shadow tied to the actual Scene-owned mover.

The [editor](level-editor.md#moving-structure-authoring-gapd5) now exposes solid
and one-way horizontal paintables, anchor/motion fields and full travel/standing
guides. Its document model requires explicit source `tuning.json` context for
player size and validates envelope edits transactionally. Both-preset document
and editor-save/public-loader checks pass. Slab Yard (`turbulence_slab_trial.json`)
ships horizontal movers in Random alongside `turbulence_mover_trial.json` and
`turbulence_ferry_trial.json`; public-loader record/play reconstruction is CPU-qualified in the
`moving_structure` acceptance case. Useful arena placement and native/human
acceptance remain separate.

### Vertical lift motion

A flat, **solid** `StructurePaintable` may instead travel up and down
(`ROAD#28`):

```json
"motion": { "type": "vertical", "travel_y": 256, "period": 3.2, "phase": 0 }
```

The rectangle is the **topmost anchor**. The body travels down by `travel_y`,
then returns up the same path; `period` and `phase` mean what they mean for a
horizontal mover, with phase 0 the top departing down and 0.5 the bottom
departing up. A lift has one axis: `travel_x`, `axis` and `rotation` in its
record are errors. `drive` may be omitted or `"cycle"`, or `"paint"` with
`"team_a_heads": "up"` or `"down"` (`ROAD#28`'s second slice): the lift then
follows the [paint ferry's rule](#horizontal-paintable-motion) on y, moving at
its cycle's leg speed only while one team holds more of its paint, team A's
paint toward `team_a_heads` and team B's the other way, holding on a tie and
stopping at either end. A paint lift starts at phase 0 (top) to 0.5 (bottom);
`right` and `left` are a ferry's headings and are refused on a lift, as `up`
and `down` are on a ferry. It hangs a sign below itself, `ferry_direction.lift_width`
wide in `presentation.json`. A lift must use `STRUCTURE_PAINTABLE`
collision: a jump-through landing compares the rider's previous feet with the
platform's current top, which a rising lift has already passed.

A rider moves with the lift's top before its own movement, and a jump, drop or
walk-off leaves with no lift velocity. On Level admission, as for a horizontal
mover, the whole shaft and the standing corridor one body height above the
**highest** pose must lie inside Scene bounds and clear every other structure.
The lowest pose must also leave a full body height (plus the corridor's
rounding pad) clear **beneath** it, widened by a body on each side, so a lift
never meets its floor flush and no player can stand under it to be closed on.
And nothing may stand within a body width **beside** the shaft anywhere
between the two: a rider can overhang the lift's edge by almost a body, so a
ledge closer than that would meet the rider's head or feet. Together these
keep the lift's whole column clear, so a rider steps off at the top by hopping
the body-wide gap rather than walking onto a flush ledge.
The lift's own travel per step joins the vertical relative-displacement bound.
If a step would still push a living player through geometry, the lift holds
its phase for that step; with the clearance above, that should never happen.
Paint and credit stay on the lift's local faces; splash, runoff, paint
samples, culling and the translated shadow follow it on y. The editor's
**Vertical lift** palette entry writes one, and its guides show the shaft, the
corridor and the whole clear column. The explicit-only `turbulence_lift_trial`
stage carries two cycling lifts, and `turbulence_paint_lift_trial` two paint
lifts, each starting at its foot and raised by its own side's team.

A ramp reads `triangle` instead of either rectangle:

```json
"triangle": { "x1": 100, "y1": 600, "x2": 500, "y2": 600, "x3": 500, "y3": 400 }
```

This example is an upright right ramp: a horizontal bottom edge, with the high
corner on the right, paired with `STRUCTURE_RAMP_RIGHT`. For a left ramp, put
the high corner at the left and use `STRUCTURE_RAMP_LEFT`. The editor accepts
the three distinct corners in any order and checks that they match the tag.
The runtime enforces the same shared `level_format::validate_ramp_triangle`
rule at construction (positive width and height, three distinct corners of
an upright axis-aligned right triangle matching `collision_type`). The schema
checks the coordinate fields, not that geometric relationship. Author upright
nondegenerate ramps.
The loader mirrors the sprite horizontally for a left ramp, so its source
`frame_name` should contain the right-facing artwork. Paint projectiles pass
through ramps under the current collision masks.

Paintable rectangles require every face explicitly:

```json
"paintable_faces": { "left": false, "top": true, "right": false, "bottom": false }
```

Paintability and player collision are independent: `StructurePaintable` with
`STRUCTURE_JUMP_THROUGH` keeps upward passage and Down-drop behavior while its
enabled faces paint and score. Projectiles still collide with that support.
Use `ruler` for this collision tag. Thin rulers can score just their top face;
this avoids overlapping top and bottom strips when paint thickness exceeds the
support's depth. Paint strips do not change the physical support rectangle.

All-false is allowed. An authored true face creates scoring paint only where
it remains exposed: other flat `Structure`/`StructurePaintable` rectangles,
including jump-through terrain, clip buried face intervals during construction.
Ramps and decorative visuals do not clip paintable faces. Tile granularity and
paint-strip thickness come from tuning, not per-level fields. The editor's
blockout aids show the same exposed-face calculation.

Objects are created in array order, with non-collision objects before collision
objects and players. Put backgrounds in `non_collision_objects`. A frame is
stretched into the authored rectangle or ramp bounding box; its source texel
size does not change collision dimensions.

### Team gates

A solid, static `StructurePaintable` may add `"gate": "paint"`
([`ROAD#15`](feature-roadmap.md#team-gate-road15-second-slice)):

```json
{ "name": "centre_gate", "type": "StructurePaintable", "collision_type": "STRUCTURE_PAINTABLE",
  "sheet_name": "sprite_sheet_1", "frame_name": "square_white_4", "colour": "WHITE",
  "material": "eraser", "rectangle": { "x": 1960, "y": 1040, "width": 80, "height": 240 },
  "paintable_faces": { "left": true, "top": true, "right": true, "bottom": false },
  "gate": "paint" }
```

Players of the team holding more of the gate's own paint, by area over all its
faces, walk through it, once that team also holds at least
`paint.gate.open_share` of its paintable area (`tuning.json`, 0.25 for now).
Everyone else collides with it as with any wall, and it is shut to both teams
on a tie or while unpainted. Shots of both teams always hit and paint it. The
gate is settled once a step from the paint held before that step, and it never
closes on a player of the team it is open for: while one is inside, it stays
open for that team until they are clear.

`"paint"` is the only value. The record must be a `StructurePaintable` with
`STRUCTURE_PAINTABLE` collision (a one-way gate is refused), must not carry
`motion`, and needs at least one paintable face. A gate on any other type,
including a decorative `Visual`, is refused. At startup no spawn body (the
tuned player size at a spawn point) may overlap a gate. The game's loader,
its startup check and the [editor](level-editor.md#team-gate-authoring-road15)
read all of this through `game/contracts/team_gate_contract.h`, in the same words.

### Paint fill

A level can link exposed scoring faces of fixed rectangular paintables
with one optional top-level `paint_fill`. Its receiver can be another face
of the same object. [Crossfeed](../game/content/levels/crossfeed.json),
[Sluice Works](../game/content/levels/sluice_works.json) and the
[Yard Fill Trial](../game/content/levels/turbulence_fill_trial.json) use it;
the Yard Fill Trial uses both sides of its central baffle to control the top.

```json
"paint_fill": {
  "trigger": { "object": "centre_baffle", "faces": ["left", "right"] },
  "target": { "object": "centre_baffle", "face": "top" }
}
```

Optional keys on `paint_fill`:

- `extra_targets`: an array of `{ "object": "<name>", "face": "<side>" }`
  entries painted alongside `target` (each distinct and non-overlapping with
  the trigger).
- `unlock_time_remaining`: remaining match seconds in `[0, 3600]` at which the
  fill unlocks (`0`, the default, unlocks from match start).
- `cooldown`: per-stage cooldown override in live match seconds in `(0, 3600]`
  (omitted uses `paint.fill.cooldown` in `tuning.json`).

Use unique collision-object names. Each endpoint must be a stationary
`StructurePaintable`. Choose one to four distinct trigger faces and one
destination face (plus any `extra_targets`) from `top`, `bottom`, `left` and
`right`. Each face must be enabled and have exposed scoring area. The target
must be separate from the trigger. Partially covered faces use only their
exposed strips. The editor validates each edit against the same declaration
that startup reads (`game/config/paint_fill_json.h`).
See [Paint fill authoring](level-editor.md#paint-fill-authoring) for the JSON
and inspector workflow.

At the end of a live step, the team holding a strict lead and at least
`paint.fill.open_share` of the trigger area can claim the destination. The
last team to activate must lose a fill to the other team before it can
activate again. A tie clears the pending claim. During the
`paint.fill.cooldown` interval, paint still changes hands on both the
trigger and target. When the cooldown expires, the painter who established
the surviving lead earns credit for each destination tile that changes.
Friendly tiles retain their individual owners. Both thresholds are in
[tuning.json](../game/content/tuning.json).

### Decorative drift

A `Visual` may carry a bounded horizontal drift around its authored rectangle:

```json
"drift": { "distance": 32, "period": 60, "phase": 0.25 }
```

All three fields are required when `drift` is present. `distance` is the maximum
horizontal excursion in world units, greater than zero and at most 256; `period`
is a full cycle in seconds, from 1 through 3600; `phase` is the initial fraction
of a cycle, from zero inclusive to one exclusive. Values must be finite numbers
and stay in range when converted to the game's float numbers; the editor checks
that conversion too.
The offset is `distance * sin(2 * pi * (time / period + phase))`, snapped to the
four-world-unit art grid. The authored rectangle is the stationary anchor, not
the left edge of the motion. A distance between grid steps can round outward by
up to two units; culling rounds the distance up to the next whole grid step so
it includes the entire possible excursion.

The initial pose follows `phase`; the stage preview retains that pose. Reduce
effects holds the drawing at its anchor. Drift never changes collision, scoring
or gameplay randomness, and cannot be authored on a collision object. Without
`drift`, a `Visual` keeps its ordinary stationary drawing. The editor preserves
the fields through loading and saving and exposes their numeric values in the
property inspector.

## Materials

`material` is an optional string on a collision object. It names the look the
object is drawn with from the `terrain` atlas, instead of stretching its
sheet/frame into the rectangle. An absent `material` keeps that legacy stretched
draw unchanged. Each material may sit only on these collision types:

| `material` | Allowed `collision_type` (object `type`) |
|---|---|
| `ground` | `STRUCTURE` (`Structure`) or `STRUCTURE_PAINTABLE` (`StructurePaintable`) |
| `pencil`, `eraser`, `paint_tin` | `STRUCTURE_PAINTABLE` (`StructurePaintable`) |
| `ruler` | `STRUCTURE_JUMP_THROUGH` (`Structure` or `StructurePaintable`) |
| `set_square` | `STRUCTURE_RAMP_LEFT` or `STRUCTURE_RAMP_RIGHT` (`StructureRamp`) |

Any other value, a non-string, or a value on a type the table does not allow is
an error in the runtime builder, the editor and the schema alike. A material
does not replace the sprite fields: `sheet_name` and `frame_name` stay required
and validated, so keep them `sprite_sheet_1` / `square_white_4`, or the ramp
frame for a ramp. Collision, scoring faces and geometry do not depend on it.
Decorative backdrop objects take no material; they are ordinary `Visual`s whose
`sheet_name` is `terrain` and whose `frame_name` is one of its props.

## Grey tints and resource identifiers

Authored tints are grey; scenery takes its muted hues only from the `terrain`
sheet's texels, and no team hue appears until players add paint. `colour` accepts six hex digits
`RRGGBB` without `#`, case insensitive for hex digits, with equal red, green and
blue values, such as `404040`, `808080` and `DCDCDC`. Named colours use the
engine's exact uppercase spelling:

`BLACK`, `DARK_GRAY`, `DARK_GREY`, `DIM_GRAY`, `DIM_GREY`, `GAINSBORO`, `GRAY`,
`GREY`, `LIGHT_GRAY`, `LIGHT_GREY`, `SILVER`, `WHITE`, `WHITE_SMOKE`.

The list is `level_format::scenery_grey_names`, which the editor reads and the
`level_format` acceptance case holds to the engine's colour table.
The schema recognizes these names and six-digit hex syntax. Equality of the
three hex channels is checked by the game/editor, so a coloured hex value can
pass the schema and still fail content validation. Tinting art grey does not
validate that every source texel follows the art direction.

Hues come only from atlas texels: the `terrain` atlas carries the stage
palette, and every JSON `colour` tint stays grey, with `WHITE` on `terrain`
backdrop visuals so their texels show unchanged. A collision object with a
`material` still needs a grey `colour`; neither a material nor a backdrop prop
makes a coloured tint valid.

`sheet_name` is a sprite-sheet manifest identifier; `frame_name` names a frame
inside that sheet, not an animation strip or a file path. The template uses
`sprite_sheet_1` / `square_white_4`. `icon_frame` resolves in `sprite_sheet_1`
independently. Runtime startup constructs the objects and resolves these names
after the manifest has loaded. The level editor warns about names that do not
resolve in the source manifest's sheets and banks
([Resource names](level-editor.md#resource-names)); it does not load the
resources, and startup stays the authority. A new shipped stage needs entries
in the manifest, the runtime asset list and `menu_text.stage_names` in
`presentation.json`. See [Play the level](level-editor.md#play-the-level).

## Sound

`sound_bank_name` is required; the current shipped bank is `paint_exe`. The
optional pairs are independent:

| Pair | Meaning |
|---|---|
| `music_name` and `music_volume` | Looping arena music. Omit both for an arena with no looping music. |
| `end_sting_name` and `end_sting_volume` | One owned nonlooping sting at time-up. Omit both for no sting. |

A half-present pair is rejected, including when its provided value is null.
The gain is authored gain multiplied by the saved music preference; the shared
presentation mix controls fades and ducking. Both gains must be finite and in
`0..1`, in the runtime, the editor and the schema alike, so a gain above one is
refused at load rather than clamped by playback.

`music_name` resolves first against **manifest `"kind": "music"` Ogg Vorbis
streams** (`game/content/music/*.ogg`), falling back to a bank effect instance
only if no stream matches. `end_sting_name` resolves as an **effect instance**
identifier in the bank's JSON definition (`game/content/sounds/paint_exe.json`),
not a raw wave index or audio path. For example, the template uses
`music.close_quarters` (stream) and `music.end_sting.close_quarters` (bank
effect); the other accepted arena tracks are `music.crossfeed`,
`music.king_of_the_hill` and `music.turbulence` (with ending stings
`king_of_the_hill` and `turbulence`).
Movement Course omits
both pairs. The optional missing-bank substitution remains supported: an absent
bank becomes silent and cannot establish whether named cues exist in the real
bank. See the [audio inventory](audio-inventory.md).

## Fixed scored slabs

`FixedSlabPaintable` is a bounded static solid: a 160-unit horizontal span,
80-unit rise and **24-unit normal thickness** (`slab_span`, `slab_rise` and
`slab_thickness` in `game/contracts/fixed_slab_paint_geometry.h`). It accepts the two mirrored
orientations below, rather than arbitrary angles, sizes or moving rotation.

```json
{
    "type": "FixedSlabPaintable",
    "name": "shoulder_a",
    "collision_type": "STRUCTURE_FIXED_SLAB",
    "material": "eraser",
    "slab": { "x": 1240, "y": 880, "rise": "right" },
    "paintable_faces": { "left": true, "top": true, "right": true, "bottom": true }
}
```

`x,y` names the **leftmost endpoint of the top walking edge**. `right` ends
at `(x+160,y-80)`; `left` ends at `(x+160,y+80)`. Both endpoints must remain
finite game floats within -65,536 to 65,536 and retain the fixed footprint
after conversion. The dedicated eraser treatment resolves its own resources;
this type does not require the ordinary sprite sheet, frame or colour fields.
Unknown metadata survives editor round trips. Motion, drift, arbitrary rotation,
alternate rectangle/triangle geometry and slab size/thickness requests are
refused. Intersecting slabs need a separate shared-boundary contract and are
refused; ordinary flat terrain can meet or overlap their ends.

The top is supported by its actual sloping segment. End caps and underside
remain solid; the existing paint-pass ramps keep their original behavior.
Flying paint uses four-axis continuous contact selection, including growing
rectangular projectile volumes and mixed static/moving cover. Paint tiles live
in the slab's local frame. Score uses their authoritative local areas, while
public surface samples publish transformed corners. Friendly repaint retains
credit and enemy capture transfers it. Exposed faces are clipped against actual
flat terrain; reciprocal flat faces use the slab polygon, never its bounding
box. Adjacency uses the authored top endpoints and normal extrusion, correcting
only OBB reconstruction drift within four coordinate float ULPs. Obstacle
coordinates and real authored gaps are preserved; larger corrections fail.
The collider and published tile corners retain their represented OBB pose.
The slab's material, paint, splash, culling and static underside shadow
follow that fixed frame. Sloped gravity runoff has no separate policy yet.

The editor offers both fixed orientations, actual outline/top-edge guides,
translation and rise edits. Resize is refused. These contracts do not qualify
a placement's routes, competitive value, native composition or attended play.

## Stations and validation limits

Optional stations are `{ "name": "centre", "x": 1474, "y": 1075 }` entries for
Debug `goto`. Names must contain one or more lowercase ASCII letters, digits
or underscores; `spawn_a` and `spawn_b` are reserved, and authored names must be
unique. Points use the same top-left convention and inclusive out-of-bounds
check as spawns. After authored stations, the game appends `spawn_a` and
`spawn_b` for each team's first spawn. Stations do not create geometry or
affect normal gameplay.

A station may carry a `lesson` object with `title`, `text` and `area` (a
rectangle); other keys inside it are ignored. Untimed solo practice shows the
lesson card while the player's centre is in its area
([practice workshop](arenas/movement-course.md#practice-workshop)); only the
Movement Course authors lessons today. The runtime refuses an area with
non-finite coordinates or a non-positive size, one that leaves
`camera_bounds`, and one that does not contain its own station point, so
`goto` always lands inside the lesson. `title` and `text` must contain
something other than spaces and line breaks and must be drawable text; startup
content validation also checks that the menu detail font can draw the title and
the match controls font the text. The editor preserves lesson blocks unchanged
and exposes no station or lesson controls.

The editor applies the same station and lesson-geometry rules
([station_contract.h](../game/contracts/station_contract.h)), so a bounds resize or a
loaded file the game would refuse is refused in the editor too
([`ED#23`](records/level-editor-record.md#station-validation-in-the-editor-ed23)). Only the
lesson fonts stay a game-side check.

The schema covers required keys, scalar/array types, positive rectangle sizes,
the coordinate, extent and object-count [limits](#limits) it can state,
spawn counts, type/collision combinations, material values and the collision
types each allows, paint-face booleans, sound-pair
presence, sting gain and station-name syntax/reserved names. It leaves these
checks to their owners:

- Runtime: finite bounds/object rectangles after float conversion; TLBR ordering;
  every [limit](#limits), including the right and bottom edges, TLBR and
  triangle extents, paint length and file size the schema cannot state;
  spawn/station containment and spawn halves; duplicate station names; lesson
  area size, camera containment and station containment, nonblank lesson text
  and its fonts; grey
  hex channel equality; assets and drawable text; and the engine's
  anti-tunnelling bound ([tunnelling_limits.h](../game/config/tunnelling_limits.h)):
  a stage is rejected when a player at its farthest step would travel at
  least its own extent plus an object's width or height, so it could pass
  through that object. That step is `tuning.player.max_velocity`, widened
  on x to `x_initial_velocity` if that is larger (the first step of input is
  unclamped) and on y by `drop_down_velocity` (a drop-through adds it after
  the clamp). The `tunnelling`
  acceptance case prints each shipped stage's margin. Flying paint is exempt
  because each shot's whole path is tested against the geometry every step.
- Editor: the [limits](#limits) on coordinates, extents, object counts,
  paint length and file size; its additional nonempty-string, numeric and
  upright-ramp checks, and warnings, not refusals, for resource names that do not resolve.
  Unknown metadata, stations and their lessons remain preserved even when not
  exposed as dedicated editor controls. The editor applies the runtime station
  and lesson-geometry rules above through the shared contract (`ED#23`).
- Play/review: supported spawns, routes, weapon roles, fair side swaps, paint
  budgets, readability, timing and frame pacing. Format validity supplies none
  of those acceptance results.

Schema ranges apply to JSON numbers before conversion to game floats; rounding
near a numeric boundary can therefore differ from a runtime comparison. Keep
runtime validation in the authoring workflow even after a schema pass.

## Limits

The format has upper limits, named once in
[level_format.h](../game/contracts/level_format.h) (`level_format::limit`).
Before them a width typed with four extra digits passed validation: the game
then built paint tiles along it at startup and again at Stage Select, and a
large enough quotient reached an undefined float-to-int conversion. An object
placed around a billion units from the origin was worse: a float there cannot
represent the 32-unit step the terrain outline walks, so that loop never ended.

| Limit | Value | Largest shipped | Headroom |
|---|---|---|---|
| Distance of any rectangle or ramp edge from the origin (`max_coordinate`) | 1,048,576 units | 7,388 | 142x |
| Width or height of a `level_bounds` rectangle (`max_bounds_extent`) | 1,048,576 units | 6,200 | 169x |
| Width or height of an object (`max_object_extent`) | 1,048,576 units | 7,000 | 150x |
| Entries in `collision_objects`, and in `non_collision_objects` (`max_objects`) | 512 each | 41 and 25 | 12x and 20x |
| Paintable face length over the stage (`max_paint_length`) | 524,288 units | 26,560 | 20x |
| Paint tiles on one face (`max_face_tiles`) | 1,048,576 | 1,500 (a 6,000-unit face) | about 700x |
| Level file size (`max_file_bytes`) | 1,048,576 bytes | 35,076 | 30x |
| Arrays and objects open at once (`max_nesting`) | 64 | 5 (a lesson's `area`) | 12x |
| `.json` files read from the user stage folder (`max_user_stage_files`) | 256 | 15 shipped stages | 17x |

The shipped object/file figures were originally measured on 2026-11-10 over the
files in `game/content/levels/` and `editor/template.json`; the count now
stands at 15 shipped stages and up to 25 decorative objects (`press_tower.json`). Each limit sits an order of
magnitude or more above the largest shipped value, so a stage several times
the size of anything shipped is still inside all of them and only a mistake
meets one.

- **Coordinates** stop at 2^20, where a game float still resolves an eighth of
  a unit. A rectangle is checked on all four edges, a ramp on its bounding box,
  and a `rectangle_tlbr` after conversion. A fixed slab is not checked against
  this number because its own rule is tighter: both endpoints within 65,536
  ([Fixed scored slabs](#fixed-scored-slabs)), in the game, the editor and the
  schema.
- **Bounds and object extent** are the same number because the schema has one
  rectangle definition for both. Two acceptance fixtures use arenas 140,000
  and 140,200 wide, so the limit could not usefully be much smaller.
- **Object count** is per array so the schema can state it as `maxItems`.
- **Paint length** bounds the paint tiles: for each `StructurePaintable`, its
  width for each enabled top and bottom face plus its height for each enabled
  left and right face, as authored. Clipping against other terrain only
  shortens a face, so the sum is an upper bound on what is built. At the
  shipped 4-unit tile the limit is 131,072 tiles. Fixed slabs are a fixed size
  and are bounded by the object count.
- **Face tiles** is the check that makes the tile count's float-to-int
  conversion defined. The tile size comes from `tuning.json`, which only has to
  be positive, so the game checks the quotient where it is computed
  (`StructurePaintable::generate_paint_tiles`). With the shipped tile a face at
  the extent limit is 262,144 tiles, so this one is reached only with a far
  smaller tuned tile. No acceptance case drives it: that needs a tuning
  fixture, and the object and paint limits are met first with the shipped one.
- **File size**: a stage at both object limits is about 0.6 MB at the shipped
  560 bytes an object, so the file limit and the object limit agree. The game
  stops reading at the limit instead of reading the rest.
- **Nesting** (since 2026-11-10, `REV#62`) is counted on the file's text
  before any parser sees it: brackets and braces outside strings. The game's
  reader parses a level twice and walks it once to hash it, each a native
  stack frame for every level of nesting, so a file of a few thousand brackets
  overflowed the stack and ended the game at startup instead of being
  refused. Text that is not JSON can meet this rule before the parser's own
  error. An unknown member counts like any other.
- **File count**: past 256 the folder's first 256 `.json` files by file name
  are read and one line gives the folder's count. The rest are not opened and
  get no line of their own.

Game, editor and schema checks

| Limit | Game | Editor | Schema |
|---|---|---|---|
| Coordinates | Yes | Yes | `x`, `y`, TLBR and triangle fields only; not a right or bottom edge, which is a sum |
| Bounds and object extent | Yes | Yes | `width` and `height` only; not a TLBR or triangle extent, which is a difference |
| Object count | Yes | Yes | `maxItems` |
| Paint length | Yes | Yes | No |
| Face tiles | Yes | No | No |
| File size | Yes | At open and at save | No |
| Nesting | Yes | At open | No (Draft-04 cannot state a depth) |
| File count | Yes | Warns when a saved My Stages file sorts past the cutoff | No |

A stage past a limit is refused where any other invalid stage is. A user
stage is left out with one `user stage refused: <file>: <reason>` line; a
shipped stage goes through the same reader, so one past a limit fails startup
like any content bug. The editor refuses the file at open, refuses an edit
that would pass a limit and leaves the document as it was, and refuses to
write a file over the size limit. The schema's `rectangle` definition also
serves a lesson's `area`, which therefore takes the same ranges; the runtime
already keeps that area inside `camera_bounds`.

The limits bound each quantity. They are not a time budget: a folder of 256
stages each at the paint limit still takes a long time to check, and nothing
here measures or promises how long. Paint is also not the only work that grows
with size. A collision object with a `material` is drawn as quads along its
extent, whether or not it is paintable: a set square adds a row for every 4
units of its height, and the outline, the ground's brick joints and the
ruler's marks repeat along an edge. No limit sums that over the stage, so it
is bounded only by the object count times the object extent. One over-wide
object, the typing mistake these limits are for, is at most 262,144 ramp rows;
a file written to sit just inside every limit can still ask for far more
terrain than any real stage and be slow to load.

Three things stay uncapped on purpose: a mover's `travel_x` and `travel_y`
(bounded by level admission), the lengths of the spawn and `stations` arrays
(bounded only by the file size), and the folder listing itself, which names
every entry before the first 256 are kept.

This closed `REV#2` of the
[2026-11-10 project review](review/2026-11-10-project-review.md#user-stage-geometry-and-folder-have-no-caps-rev2).
The `user_stages` case covers each refusal, the two at-limit acceptances, the
manifest's reader and the folder count; `level_format` holds the schema's
numbers to the header's and covers what the schema cannot see; the editor's
document acceptance covers load, edit and save.

The nesting limit came later the same day, from `REV#62`'s
[mutation probe](code-hygiene.md#mutation-probe-for-the-save-and-user-stage-readers-rev62),
whose first deep mutant overflowed the stack. `user_stages` covers a stage at
the limit, one array past it and one 100,000 deep, through the scan and the
manifest's reader; the editor's document acceptance refuses the last two at
open; and the opt-in `reader_mutations` case keeps two deep files as named
inputs and sweeps the rest of the format with fixed-seed mutants.

## Validation and authoring workflow

Point a JSON editor at [level.schema.json](../game/contracts/level.schema.json), then open the file
in ColourWarsEditor and save a copy. To ship the stage, follow the registration
steps in [Play the level](level-editor.md#play-the-level).
Rebuild and run it in the game: the schema does not resolve its assets, the
editor only warns about names, and neither establishes playability. To try a
stage without registering or rebuilding, put it in the player's stage folder
instead; the game applies the same checks to it at startup and refuses it
alone if it fails ([Play the level](level-editor.md#play-the-level)).

From an x64 Visual Studio Developer shell at the repository root:

```powershell
./scripts/run-acceptance.ps1 -Preset x64-debug
./scripts/check-level-editor.ps1 -Preset x64-debug
```

Repeat with `x64-release`. The `level_format` consumer case uses bundled
RapidJSON Draft-04 validation and the actual `LevelLoadedInfo`/`LevelObjectBuilder`
paths with CPU resource metadata; it checks source and staged copies of every
level the manifest registers plus the template, with an untagged legacy clone of
each. The case dynamically cross-checks `manifest.json` against source and
staged `levels/*.json` with no hardcoded stage count
([level_format.cpp](../scripts/acceptance/level_format.cpp); 15 stages currently
ship).
Its fixtures also exercise invalid
versions, structural failures, unknown and mismatched materials, unknown metadata, rectangle precedence,
the format's [limits](#limits) and runtime checks beyond the schema. It also holds the editor's resource-name
catalog to the engine's sprite-sheet and sound-bank loaders. Editor acceptance checks version compatibility,
new-document versioning and template/unknown-field round trips.

On 2026-10-15, Debug and Release production builds passed under `/W4 /WX`, all
25 consumer cases passed on each preset, and both editor document suites and
hidden editor launch/selection/toggle/close checks passed. Final focused checks
also reject unsupported, string and decimal schema version tags. Real-bank game
startup and graceful shutdown pass in both builds. The retained
[validation evidence](../out/validation/level-format) accompanies the ordinary
logs under `out/acceptance/x64-debug` and `out/acceptance/x64-release`. The
[content comparison](../out/validation/level-format/content-compatibility.json)
records that adding `format: 1` was the only data change in the four shipped
levels.

The schema is an authoring and acceptance artifact. Normal builds and runtime
loading add no Python or external schema-package dependency. Manual editor and
saved-stage play checks (`ED#5`, accepted as built), physical multiplayer
sessions (`ROAD#2`) and visible uncontended frame-pacing/hardware qualification
(`POL#25`) were waived by the author 2026-11-05, not performed.

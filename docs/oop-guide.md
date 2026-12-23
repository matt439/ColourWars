# Reading ColourWars as an OOP example

ColourWars demonstrates object-oriented design through a playable game. Its
objects own state, preserve rules, collaborate through interfaces, and specialize
behavior through inheritance. The hierarchies are deliberate. Labrador's
preference for a different style inside the engine does not govern this client.

Start with `Session` and `PaintTile` for small objects, then follow `Player`,
`Weapon` and `Projectile`, and finally the menu state stack. This guide describes
the current code; the documents under `review/` remain historical records.
[The architecture overview](architecture.md) covers the layout, the dependency
direction, the services and the state stack these classes sit in.

## Where the concepts live

| Concept | Read | What to notice |
|---|---|---|
| Encapsulation and invariants | [Session](../game/match/session.h), [implementation](../game/match/session.cpp) | The win ledger is private. `finish_round` and `next_round` express allowed operations; repeating `finish_round` cannot award another win. |
| Abstraction | [PaintableObject](../game/objects/paintable_object.h), [Projectile](../game/objects/projectiles/projectile.h) | A consumer asks for paint totals or projectile behavior without knowing the concrete representation. Pure virtual functions make required behavior explicit. |
| Single and multilevel inheritance | [WeaponBucket](../game/objects/weapons/weapon_bucket.h), [Weapon](../game/objects/weapons/weapon.h), [ProjectileMist](../game/objects/projectiles/projectile_mist.h) | Bucket specializes `RelativeVelocityWeapon`, which specializes `Weapon`; mist specializes `DiffusingProjectile`, which specializes `Projectile`. Each intermediate class shares meaningful behavior. |
| Multiple inheritance | [StructurePaintable](../game/objects/terrain/structure_paintable.h), [FixedSlabPaintable](../game/objects/terrain/fixed_slab_paintable.h), [Player](../game/objects/player/player.h) | A painted structure has both structure behavior and the scoring interface. `FixedSlabPaintable` takes the same two bases directly rather than deriving from `StructurePaintable`: its sloping face keeps paint in its own rigid frame, so it implements `paint_total` and `append_paint_surfaces` over its own tiles instead of inheriting the axis-aligned ones. A player combines movement, collision, animation and texture roles; its two drawing bases share an engine base, [explained below](#players-two-drawing-bases). |
| Specializing a concrete class | [TeamGateStructurePaintable](../game/objects/terrain/team_gate_structure_paintable.h), [TranslatingStructurePaintable](../game/objects/terrain/translating_structure_paintable.h) | `StructurePaintable` is concrete and built directly for ordinary painted walls; these two are `final` subclasses. The gate adds a team permission settled from its own held paint and overrides `mask`; the translating structure adds horizontal motion or vertical lifts and overrides its geometry, contact and paint-surface functions. Both keep the base's tiles and scoring. |
| Implementation inheritance | [CrudeDrawing](../game/objects/terrain/crude_drawing.h), [PlayerBadge](../game/objects/player/player_badge.h), [Monitor](../game/objects/opening/monitor.h) | A base over the engine's `TextureObject` whose constructor and drawing helpers (`fill`, `blob`, `ring`, `line`, `paper_card`, `keyed_block`, ...) are protected. Fourteen leaves reuse those helpers: `ArenaCanvasLayer`, `BackdropSplats`, `BlockedShotFeedback`, `CountdownArt`, `CrossfeedGagsLayer`, `FigureActing`, `FigureAttachments`, `Monitor`, `PlayerBadge`, `RevealArt`, `ScreenCursor`, `Silhouette`, `TeammateMarker` and `WeaponFeedback`, all `final` but the last. The three scene layers (`ArenaCanvasLayer`, `BackdropSplats`, `CrossfeedGagsLayer`) inherit `private CrudeDrawing` alongside `public labrador::GameObject`, so `Scene` holds them through `GameObject`; the other eleven inherit `public CrudeDrawing` and are owned and called by their concrete types. The HUD and menu paper panels, which are not `CrudeDrawing`s, share its card through the static `paper_card`. |
| Runtime polymorphism | [Player::update_weapon_and_get_projectiles](../game/objects/player/player.cpp), [WeaponBuilder](../game/objects/weapons/weapon_builder.cpp) | Player owns a `unique_ptr<Weapon>`; the factory chooses its concrete type and virtual calls select the behavior. Player does not switch on weapon classes. |
| Double dispatch and role queries | [Collider](../game/objects/terrain/collider.h), [Structure](../game/objects/terrain/structure.h), [Player::on_structure_contact](../game/objects/player/player.cpp) | The engine names the other party of a contact only as a `CollisionObject`. `Collider::on_contact` asks that party to `touch` this one, and its `touch` calls the handler for its own class: `on_structure_contact`, `on_player_contact` or `on_projectile_contact`. A structure then answers queries (`jump_through`, `ramp`, `slab_geometry`, `top_paint_team`, `cover_point`, `passable_for`) instead of being cast to its leaf. `Collider::of` is the one conversion from the engine's type, and no class reads another's tag to decide how to respond. |
| Factory over a closed family | [LevelObjectBuilder](../game/objects/level/level_object_builder.cpp), [TerrainMaterial](../game/objects/terrain/terrain_material.h), [implementation](../game/objects/terrain/terrain_material.cpp) | The level object builder reads a record's `type`, `gate` and `motion` fields and returns a `StructurePaintable`, `TeamGateStructurePaintable`, `TranslatingStructurePaintable` or `FixedSlabPaintable` as an owning collision object. `TerrainMaterial::make` maps a level's `material` name and collision type to `GroundMaterial`, `PencilMaterial` and their siblings, refusing a mismatch. Each leaf works out its drawing in its constructor ([terrain_material_drawings.cpp](../game/objects/terrain/terrain_material_drawings.cpp)); `OrientedTerrainMaterial` shares the long-axis layout between pencil, ruler, eraser and tin. A `Structure` owns its material and never asks which one it has. |
| Overriding and shared algorithms | [WeaponRoller](../game/objects/weapons/weapon_roller.cpp), [WeaponBucket](../game/objects/weapons/weapon_bucket.cpp), [ProjectileRolling](../game/objects/projectiles/projectile_rolling.h) | Roller changes aim, tint, its sleeve's motion and pose, and answers `has_aim_marker` with false; bucket changes firing sound. The rolling projectile overrides its contact handlers, `resolve_travel`, `launch_hits_players` and `duds_on_bare_cover`. Shared ammunition, firing and sweep work remains in the base workflow, which never asks which tool or kind it is running. |
| Template method over a second family | [SubWeapon](../game/objects/weapons/sub_weapon.h), [implementation](../game/objects/weapons/sub_weapon.cpp), [ProjectilePlanted](../game/objects/projectiles/projectile_planted.h) | `SubWeapon::update` is the whole use: the press, the cooldown, paying from the tool's tank and the throw and empty cues. Its three `final` leaves, `SubGrenade`, `SubSprinkler` and `SubWall`, supply only the pure virtual `release`. `ProjectilePlanted` is an abstract `Projectile` that plants on its first cover and then overrides `takes_hits`, `take_hit` and `take_burst`, leaving its leaves, `ProjectileSprinkler` and `ProjectileWall`, one pure virtual hook, `spray`; the wall also overrides `launch_origin`. Level spends enemy shots on, and admits drops from, any projectile through those virtuals, never by its class. |
| Composition | [PaintTile](../game/objects/terrain/paint_tile.h), [OptionRow](../game/states/option_row.h) | A tile owns its splash animation. A settings row owns its label and value, and accepts an adjustment callback. |
| Ownership and borrowing | [Level](../game/objects/level/level.h), [LevelBuilder](../game/objects/level/level_builder.cpp) | Scene owns its objects; Level owns Scene and the parts it is composed of ([MatchOpening](../game/objects/opening/match_opening.h), [MatchAudio](../game/objects/level/match_audio.h), [CountdownCards](../game/objects/opening/countdown_cards.h) and the rest) and borrows Player pointers. Moving a `unique_ptr` transfers ownership. |
| Dependency injection | [Player constructor](../game/objects/player/player.h), [GameData](../game/game_data.h), [main](../game/main.cpp) | Constructors receive their services and tuning. The application entry point owns and connects their lifetimes. |
| Polymorphic states | [MenuPage](../game/states/menu_page.h), [MainMenuPage and RosterSetupPage](../game/states/main_menu/main_menu.h), [SettingsPanelPage](../game/states/settings/settings_panel_page.h), [PauseMenuPage](../game/states/match/pause_menu.h), [GameMenu and GameLevel](../game/states/match/game_states.h) | The state stack calls common `init`, `update` and `draw` operations; individual pages supply their behavior. Each intermediate page base is named for its role and carries only what that role shares: a main-menu frame page, the roster setup pages under it, the settings panels that can only pop, and the pause pages that `finish` with a `PauseMenuAction`. The two states also implement [MenuOwner](../game/states/menu_owner.h), through which the pages above them reach their music and stage folder. |
| Resource lifetime | [Level destructor](../game/objects/level/level_audio.cpp), [GameLevel destructor](../game/states/match/game_states.cpp) | Destruction stops match audio and restores the previous screen layout as well as releasing owned objects. |

`Weapon` and `RelativeVelocityWeapon` are concrete classes. Sprayer and mister
are constructed directly as `RelativeVelocityWeapon` with different tuning.
`Collider`, `Projectile`, `DiffusingProjectile`, `ProjectilePlanted`,
`SubWeapon`, `PaintableObject`, `MenuPage`
and its page bases (`MainMenuPage`, `RosterSetupPage`, `SettingsPanelPage` and
`PauseMenuPage`) are abstract. `CrudeDrawing` is not abstract, but only its
leaves can construct it. `override` checks that a declaration actually
overrides a base function; `final` closes a leaf class to further derivation.
An overload has a different parameter list and is a different function, even
when its name matches a virtual base function. Most `CrudeDrawing` leaves show
this: their `draw` functions take the leaf's own parameters, so they hide
`TextureObject`'s virtual `draw` rather than override it. `Monitor::draw`'s
parameters match the base's `(DrawList&, const RectangleF&) const` exactly, so
it does override it, though it is not marked `override`. MatchOpening owns a
`Monitor` and calls it by that type, so no call reaches it virtually.

An OO example does not need every class to be polymorphic. `Session` protects
behavior without a base class, while `PlayerInputData` and `PaintTotal` carry
values between objects. Their roles are different and useful.

## Inheritance and ownership answer different questions

`WeaponBucket` **is a** `Weapon`; a `Player` **has a** `Weapon`. Public inheritance
lets code use a bucket through the weapon interface. Composition gives a player
exclusive ownership of whichever weapon the builder supplied. The player does
not become a weapon, and inheritance does not decide who deletes an object.

The principal ownership chain is:

```text
Application owns the state stack
  GameLevel owns Level
    Level owns PaintAudio, GrenadeBurstAudio, BlockedShotFeedback, MatchAudio
      (which owns MatchVoices), an optional PaintFill, and Scene
      Scene owns Players, Structures and Projectiles
        Player owns Weapon, SubWeapon and FigureAttachments
        StructurePaintable (and its gate/translating leaves) owns PaintTiles
        FixedSlabPaintable owns its own PaintTiles
          PaintTile owns PaintTileSplash
      Level owns LevelStructures, by value (borrowed movers, gates, targets)
      Level owns LevelBotWorld (the BotWorld its MatchBotDriver reads)
        and the MatchBotDriver, which owns a MatchBot per bot seat
      Level owns PaperCard and CursorMarkerOverlay, by value
      Level owns PracticeLessons, by value (each lesson's TextDropShadow pair)
      Level owns PlayerIdentityHud (a PlayerBadge and each bot's label Text)
      Level owns TeammateMarkers (a TeammateMarker and each pane's fade ages)
      Level owns CountdownCards (a CountdownArt, the card headings, the stage
        title and each controls reminder's TextDropShadow pair)
      Level owns MatchOpening, when the match has an intro (a Monitor, a
        Silhouette, a ScreenCursor, a FigureActing and a RevealArt)
      Level owns InterfaceGameplay (which owns a PlayerBadge) and DebugText
```

Level also borrows pointers to the Scene's players. Its
[LevelStructures](../game/objects/level/level_structures.h) part, a value member,
borrows the stage's translating structures, team gates and projectile targets,
collected once when the match's objects are admitted. Its
[LevelBotWorld](../game/objects/level/level_bot_world.h) borrows the scene, the
player vector, that part and the admitted shot list by reference, and answers the shipping bots'
[BotWorld](../game/ai/bot_world.h) queries with values, so the bots never see
a `Level` or a `Player`. Its [PaperCard](../game/objects/terrain/paper_card.h),
[PracticeLessons](../game/objects/level/practice_lessons.h) and
[CursorMarkerOverlay](../game/objects/hud/cursor_marker_overlay.h) parts are value
members too: the first borrows the presentation, the window and the render
resources to draw the window-space cards, the second is empty unless the match
is practice, and the third holds the mouse pointer and draws its marquee
through the first. Its [MatchOpening](../game/objects/opening/match_opening.h)
exists only when the match has an intro; it borrows MatchAudio for the story
voices, Level hands it the state and the timers as an `OpeningClock` on each
call, and Level applies each transition it returns. Players respawn rather
than being removed from Scene, and structures stay for the match, so these
pointers remain valid while Level exists. The
index in Level's player vector is a stable roster participant; `player_num()`
identifies a human input slot. Bots have no device or pane. Explicit mappings
connect human pane indices to participants, so a bot in P2 does not rename P3
when P3 owns the second pane. UI containers similarly reference
widgets owned by pages or compound widgets such as `OptionRow`.

Sound has one idiom. Anything that makes a noise reaches its bank by
inheriting the carried
[SoundBankObject](../game/carried/sound_bank_object.h) - Level,
GrenadeBurstAudio, MatchOpening, MatchVoice, Player, Weapon, SubWeapon,
MovementAudio, PaintAudio, MenuPage, ConnectionAudio, ResumeAudio and
ScreenMusic alike - and
resolves its handles once, at construction. Level plays nothing through its
base any more; it keeps it because resolving the stage's bank there is the
first check a Level makes, before its roster checks. A sound that keeps playing and has to stop is a
[MatchVoice](../game/objects/level/match_voices.h) member of its owner: the stage
music, the match and room cues, a tool's firing loop, the redraw pen. Level's
[MatchAudio](../game/objects/level/match_audio.h) registers the level's own voices
and Level's constructor then registers each player's, which adds its
tool's loop and its pen, in one `MatchVoices` list; pause, resume and teardown
walk that list and nothing else. A voice with its own rule overrides it: the
pen pauses only while it sounds and stops on resume if the redraw has ended,
and the music resumes only from a pause, at the gain its fade and duck have
reached. A new looping or stoppable cue becomes a `MatchVoice` and is
registered, rather than another line in three lists. The menu layer's screen
music, connection and count-in sounds are their own small `SoundBankObject`
components, owned by the state that owns the screen.

Polymorphic ownership requires safe destruction through the base type.
`PaintableObject` declares a virtual destructor. Engine
[GameObject](../external/labrador/engine/core/game_object.h),
[DrawObject](../external/labrador/engine/render/draw_object.h) and
[State](../external/labrador/engine/core/state.h) provide virtual destruction
for their hierarchies, including Projectile, Weapon and MenuPage. Derived
destructors remain virtual even when not redeclared. Do not copy these objects
into base values: that would slice off their derived state and behavior.

Constructors establish usable objects. `Session` rejects unsupported series
lengths; builders supply complete object dependencies; tuning and resource
names are checked before gameplay. Borrowed services and tuning must remain
valid for every object using them. In [main.cpp](../game/main.cpp), Save, the
settings session, the stage catalog, tuning, presentation and GameData are declared before
Application, so Application's states are destroyed first. `unique_ptr` members
clean up owned subobjects if later construction throws.

`GameData` is a borrowed service bag for the shell, not a global singleton.
Gameplay builders pass the narrower dependencies individual objects need.
Tuning describes balance and presentation describes layout; C++ implements
behavior. A numeric change normally belongs in data. A new behavioral rule may
belong in a subclass.

## Player's two drawing bases

`Player` derives from `colourwars::AnimationObject` and `labrador::TextureObject`,
and both derive, non-virtually, from the engine's `SpriteSheetObject` and
through it `DrawObject`. A player therefore holds two complete `DrawObject`
subobjects, each with its own sheet, frame, colour, rotation, origin, flip and
layer depth. The two are used for different parts of one figure:

- The `AnimationObject` subobject is built with the player's tint and plays the
  body strip of the current animation state; `draw_figure` draws it with
  `draw_with`.
- The `TextureObject` subobject is built with the team colour and is given each
  state's uniform frame with `set_frame`. `Player::draw` never draws it as a
  texture: its colour is the team colour that the clothing, sleeves, idle paint
  and resting arms are drawn in, replaced by the opening's grey until the
  figure is coloured.

Because the two bases are separate, an unqualified call to a `DrawObject`
member such as `colour()` or `render_resources()` would be ambiguous, and the
compiler refuses it. [player_figure.cpp](../game/objects/player/player_figure.cpp)
and [player.cpp](../game/objects/player/player.cpp) name the base every time:
`colourwars::AnimationObject::colour()` for the body and
`TextureObject::colour()` for the uniform, `TextureObject::set_frame` when the
animation state changes. A `Player*` also cannot convert to a single
`DrawObject*`; nothing in the game needs it to, because Scene holds players as
`CollisionObject`s and calls the one `GameObject::draw` that `Player`
overrides. Virtual inheritance would merge the two into one subobject with one
colour and one frame, so it is not used here.

## Follow one shot from input to score

1. [PlayerInput::player_inputs](../game/objects/player/player_input.cpp) converts engine
   device snapshots into a `SlotInput` per input slot: a seat's command
   (`PlayerInputData`) plus the pause and intro-skip signals only the shell reads.
   [GameLevel::update](../game/states/match/game_states.cpp) checks match-level input
   such as pause, then
   [SeatCommandBuilder](../game/objects/level/seat_commands.cpp) maps each slot to the
   participant playing from it and adds the camera-dependent aim direction for the
   keyboard/mouse player.
2. [Level::apply_player_inputs](../game/objects/level/level.cpp) hands each player its
   command, after the bots and any seat filter have had theirs. Player owns the
   resulting input for its update.
3. [Player::update_weapon_and_get_projectiles](../game/objects/player/player.cpp)
   suppresses firing while dead and calls the owned Weapon. The weapon's shared
   firing workflow updates aim, timers, ammunition and sound, then creates
   projectiles through its firing hooks. The player's
   [SubWeapon](../game/objects/weapons/sub_weapon.h) then takes the Sub request,
   spends from the same Weapon's tank and adds its own projectile (a
   `ProjectileGrenade`, or a sprinkler or wall, both
   [ProjectilePlanted](../game/objects/projectiles/projectile_planted.h)s). A sub's
   projectile may name its own launch origin (`Projectile::launch_origin`):
   the wall is set down beside the player rather than thrown from their
   centre.
4. [ProjectileBuilder](../game/objects/projectiles/projectile_builder.cpp) selects the
   concrete projectile class and returns owned `Projectile` objects. Player
   checks their launch paths for obstructions. Level transfers the surviving
   objects into Scene through the engine's `CollisionObject` interface.
5. [Level::update_level_logic](../game/objects/level/level.cpp) coordinates Scene's
   update/contact phases and the game's swept projectile movement.
   [Projectile::resolve_movement_contacts](../game/objects/projectiles/projectile_contacts.cpp)
   prevents a fast flying shot from passing through intervening cover. Level
   also passes the planted sprinklers and walls standing at the start of the
   sweep and the players holding open Umbrella canopies. Once a breakable
   takes its final hit, later shots in the same step pass it. The engine calls
   each party's `on_contact`, and
   [Collider](../game/objects/terrain/collider.h) dispatches it a second time on the
   other party's class; the engine does not know what painting means.
   After the tick's contacts, `Level::strike_breakables` spends each enemy
   roller whose unswept volume reached a planted sub on it, and `Level::burst_projectiles`
   asks each projectile for the drops it releases this tick
   (`Projectile::take_burst`: a retiring grenade's ring, a planted
   [ProjectileSprinkler](../game/objects/projectiles/projectile_sprinkler.h)'s spray, a
   [ProjectileWall](../game/objects/projectiles/projectile_wall.h)'s drips) and
   admits them like a fresh launch.
6. [StructurePaintable::on_projectile_contact](../game/objects/terrain/structure_paintable.cpp)
   identifies the reached tiles and calls
   [PaintTile::paint](../game/objects/terrain/paint_tile.cpp). A capture changes team and
   player ownership; friendly repaint retains the original player's credit.
   The splash is a tile-owned animation, not a separate Scene object.
   The projectile accumulates cosmetic contact results, which the surface
   reports through `Projectile::note_paint_contact`. Level-owned
   [PaintAudio](../game/objects/weapons/paint_audio.h) plays the completed batch with
   limits per paint owner across every surface. Player flushes launch hits
   before discarding blocked shots, and Level flushes Scene contacts before
   retirement. This feedback does not alter paint credit or collision response.
7. [Level::level_end_info](../game/objects/level/level.cpp) requests `PaintTotal` from
   scored objects and builds [LevelEndInfo](../game/objects/level/level_end_info.h).
   [GameLevel::open_results_menu](../game/states/match/game_states.cpp) takes it and
   passes it to [Session::finish_round](../game/match/session.cpp), which records
   a decisive round's win, and [ResultsMenuPage](../game/states/match/results_menu.h)
   displays it.

The score is surface still held, not accumulated shots or paint events. A
paintable object's totals must include neutral area in `total`, credited team
area in `team_a`/`team_b`, and player area indexed by paint owner. Humans use
their input slots. Bots and device-less Debug players use their roster
participant indices after the device slots. See
[paint_owners.h](../game/match/paint_owners.h). Read the `PaintableObject`
contract and Level's enrollment rule together. The object must be in Scene's
collision collection and implement `PaintableObject`.
That scoring role is independent of its collision tag: a painted one-way
platform keeps `structure_jump_through` and contributes held area in full.

Rendering follows another contract: engine `GameObject::draw` is const because
several views may draw the same object concurrently. Change animation state
during update; compute per-view tint and offsets locally during draw. The
roller's `paint_colour` override, which reads state set during update,
demonstrates this separation.

So in this game `const` means draw-safe: a const member function is one a
draw worker could call while other views draw, and it changes nothing, its own
members or anything it drives through a pointer. A method that plays, stops,
pauses or resumes a sound, answers a contact, moves a held part or consumes a
one-shot flag is not const, even when the only thing it changes sits behind a
borrowed pointer (`Weapon::stop_sounds`, `Level::suspend`,
`Projectile::note_paint_contact`). `mutable` is kept only for a cache whose fill
is synchronised or safe under concurrent draws; no drawable `GameObject` in
`game/` has any `mutable` member today (only non-drawable
`Save::newer_save_version_` in [save.h](../game/save/save.h) uses `mutable`).
Labrador supplies a mutable contact participant. A paintable surface records
its result on the projectile during its half of the contact. See report 33 in
[the engine ledger](review/engine-reports.md#consume-typed-renderer-refusals-mutable-contacts-and-release-adapter-selection).

## Add a weapon without losing the contracts

`Weapon::update_and_get_projectiles` is the shared workflow. It dispatches
virtual movement/aim and ammunition/sound hooks, then calls
`shoot(direction, player_velocity)` when a shot is due. The default `shoot`
calls `calculate_projectile_launch_velocity(direction, starting_speed,
player_velocity)` and delegates construction to ProjectileBuilder.
`RelativeVelocityWeapon` overrides that same launch-velocity signature and
reads its velocity mode and scale from tuning; it inherits the rest of the
workflow. Subclasses normally override the relevant hook and inherit this
sequence. The workflow calls hooks virtually; an explicit `Weapon::hook(...)`
call instead selects the base implementation and suppresses that dispatch.
All firing results are `std::vector<std::unique_ptr<Projectile>>`; ownership
is widened to the engine collision interface only when Level adds them to
Scene.

`ready_to_shoot()` reads the same cooldown and full-shot paint gate as that
workflow. Ammunition warnings and recovery cues belong to the shared update;
the optional sniper readiness cue follows a paid cooldown. After contacts,
Player calls the virtual `update_ground_contact` hook. Its default is inert;
Roller overrides it for lift/settle sounds, after buffered jumps and spawn
settling have been accounted for. Lifecycle `stop_sounds()` stays silent.

First decide whether the change is data or behavior. Sprayer and mister show
two tuned configurations of the same concrete class. Roller, sniper and bucket
show subclasses with different behavior. Reuse an existing concrete class when
it already expresses the new weapon; introduce a subclass when it has a new
rule to implement.

[WeaponUmbrella](../game/objects/weapons/weapon_umbrella.cpp) inherits the Bucket's
relative-velocity base and overrides `shoot` to build a fan from one paid
shot. The weapon owns canopy durability and recovery. Level prepares canopy
poses before resolving projectiles, so an incoming shot sees this step's
aim and Shoot input. Later shots in the same step see a canopy that an
earlier shot has broken; see
[projectile contacts](../game/objects/projectiles/projectile_contacts.cpp).

For a new selectable primary weapon, keep these registrations together:

1. Add its enumerator in [weapon_type.h](../game/objects/weapon_type.h) among
   concrete primaries, before `random_primary`. Selection cycles the contiguous
   range from the first primary through Random; random selection excludes
   Random itself. `tuned_weapon_count` beside the enum counts the concrete
   primaries; [GameTuning](../game/config/tuning.h)'s `weapon_count_` and the
   presentation's per-weapon arrays are sized from it, so no count is edited by
   hand. `max_prim_wep` aliases `random_primary`. Compile-time checks beside the
   enum enforce this contiguous order and the boundary after `umbrella`; update
   them with the registrations.
   `none` marks an unset weapon (and is the ignored secondary `Player` still
   takes); it does not belong in the primary range. Sub weapons are a separate
   list, `SubType`. Give it a name
   in `weapon_names` beside the enum, at the same position: that one spelling
   is its key in tuning.json and presentation.json, in the save's `last_match`
   and in the Debug match plan.
2. Add its record under `weapons` in [tuning.json](../game/content/tuning.json),
   keyed by that name. There is no list to extend: the reader in
   [tuning.cpp](../game/config/tuning.cpp) and `validate_resources` in
   [tuning_validation.cpp](../game/config/tuning_validation.cpp) both walk
   `for_each_tuned_weapon`, so the name makes the record required. Supply the sprite,
   projectile kind, ammunition/timing values, sound names and relative-velocity
   settings required by its chosen implementation. A looping sound needs
   independent voices for each team and player position. Each weapon supplies
   `feedback_sounds.empty`, `recovered` and a positive `empty_repeat_delay`;
   `stop`, `ready`, `lift` and `settle` are optional mechanism cues, and any
   weapon may add `low`, played once as a shot leaves it low on paint. Their
   volumes are SFX multipliers in [0, 1], and startup checks their wave names.
3. Add a case to [WeaponBuilder](../game/objects/weapons/weapon_builder.cpp) that returns
   an owning `unique_ptr<Weapon>` of the appropriate type. For a new subclass,
   declare changed hooks with `override`; add its `.cpp` to
   [game/CMakeLists.txt](../game/CMakeLists.txt). Return Projectile objects from
   firing hooks, and preserve the base's ammunition, sound and lifetime rules.
4. Add its Weapon Select entry under `main_menu.weapon_select.choices` in
   [presentation.json](../game/content/presentation.json) (`name`, `frame`,
   `paint_frame`, `supply_strip`) and its description under
   `main_menu.weapon_descriptions`, both keyed by that name.
   [presentation_read_menu.cpp](../game/config/presentation/presentation_read_menu.cpp)
   reads both for every `weapon_names` entry and refuses a missing one, and
   [MainMenuWeaponSelect::update_weapon_select_visuals](../game/states/main_menu/main_menu_weapon_select.cpp)
   only draws what they hold. The choice and description arrays in
   [presentation_menu.h](../game/config/presentation/presentation_menu.h) are
   `selectable_weapon_count` long, which includes `random_primary`; keep that
   relationship if reorganizing the enum. The match
   presentation needs a record keyed by the name in three more tables, which
   [presentation_read_match.cpp](../game/config/presentation/presentation_read_match.cpp)
   reads for every tuned weapon and refuses a missing one: the muzzle size under
   `weapon_feedback.muzzle_sizes`, the tool motion under `tool_motion.tools`
   (`shot_recovery`, `valve_time`) and the figure's grip under `figure.grips`
   (`rear`, `front`). Idle drips are read only for the tools
   `idle_drip_tools` names (sprayer, sniper, bucket and umbrella); a new tool has none
   until it is added there.
5. Supply any new frames/animations in the sprite-sheet definition and texture,
   and any new wave/effect names in the live
   [sound-bank definition](../game/content/sounds/paint_exe.json). New audio
   needs source permission, master acceptance and bank publication through the
   [audio workflow](../game/audio/paint_exe/README.md). Existing asset
   files are staged on build. New resource files also need the manifest and
   [runtime asset list](../cmake/runtime_assets.cmake) updated. Optional audio
   remains optional; the game must still work with its silent bank.
6. Build Debug and Release, cycle through the new menu choice and Random, and
   start a match. Check its distinctive hook, ammo exhaustion/regeneration,
   obstruction and paint behavior, death/respawn, pause/resume and restart.
   Compare with an existing weapon to catch shared-workflow regressions. The
   `weapon_catalog` acceptance case pins the existing choices (`keys`, `names`
   and `types` in [weapon_catalog.cpp](../scripts/acceptance/weapon_catalog.cpp)),
   so extend it with the new one, then run the default acceptance list. This
   repository deliberately has no `ctest` suite; engine tests cover the engine.

If the weapon introduces a new projectile kind, add its enumerator to
[projectile_type.h](../game/objects/projectiles/projectile_type.h) (`ProjectileType`, with
snake_case scoped enumerators) before the `ProjectileType::count` sentinel.
Every per-kind table is sized from that sentinel (`GameTuning`'s
`projectile_count_`, PaintTuning's `splash_animations` and `impact_sounds`,
PaintAudio, PaintTile and ProjectileBuilder's arrays), so no count is edited by
hand; what the sentinel cannot do is fill a slot. Give the kind its spelling
in `projectile_names` beside the enum, at the same position: that name is its
key in tuning.json, and every reader and validator in
[tuning.cpp](../game/config/tuning.cpp) and
[tuning_validation.cpp](../game/config/tuning_validation.cpp) walks
`projectile_from_name` or `for_each_projectile`, so there is no per-name list to
extend. Add its records under that name to tuning.json's projectiles,
`paint.splash.animations` and `paint.impact_sounds`. Add its concrete class and
a case in [ProjectileBuilder](../game/objects/projectiles/projectile_builder.cpp). Decide
whether it is swept: list it in `is_swept` beside the enum, or
[tunnelling_limits.cpp](../game/config/tunnelling_limits.cpp) refuses to compile
until the unswept kind has a tunnelling bound.
Follow the existing team-tag mappings in
[collision_object_type.h](../game/objects/terrain/collision_object_type.h) and
[collision_object_type.cpp](../game/objects/terrain/collision_object_type.cpp), which
choose its layer and mask. Its contact rules belong to its class: the base
[Projectile](../game/objects/projectiles/projectile.h) dies on its first contact and sweeps
its travel, and a kind that behaves otherwise overrides `on_structure_contact`,
`on_player_contact`, `resolve_travel`, `launch_hits_players` or
`duds_on_bare_cover`, as [ProjectileRolling](../game/objects/projectiles/projectile_rolling.h)
does. Players and structures receive it as a `Projectile` through
`on_projectile_contact` and need no change. A new shape or trajectory must still
satisfy the launch/sweep assumptions; changing the enum alone does not
establish that behavior.

The classes named `WeaponBuilder` and `ProjectileBuilder` are factories: one
call selects and constructs finished objects. `LevelBuilder` assembles a larger
object graph using the other construction helpers. These names describe their
job in the game; they do not imply the classical staged Builder pattern with
separate construction steps and interchangeable representations.

Keep the guide and contracts in sync when changing an extension point. This
example needs clear, working interfaces and observable specialization; it does
not need artificial inheritance or every design pattern to fill a checklist.

## Add a sub weapon

A sub is not a tool. It has no tank of its own, and `SubType` is a separate
list from `WeaponType`, so a sub never takes a tool's place. `SubWeapon::update`
is the use, and a leaf supplies only what one paid use releases. The steps
below are what the sprinkler and the wall needed after the grenade.

1. Add its enumerator to `SubType` in [sub_type.h](../game/objects/sub_type.h),
   before `count`, and its spelling in `sub_names` at the same position. That
   one name is its key under `subs` in tuning.json and under
   `menu_text.subs.choices` in presentation.json, in the Debug match plan, and
   in the save's `last_match` and the Debug replay seats, which both write it
   only when it is not the grenade. `sub_count`, Weapon Select's sub row
   ([LoadoutChoice](../game/states/main_menu/loadout_choice.h), Random included) and
   Random's draw follow from `count`, so no list is edited by hand.
2. Add its record under `subs` in [tuning.json](../game/content/tuning.json).
   `read_sub` in [tuning.cpp](../game/config/tuning.cpp) is called through
   `for_each_sub`, so the name makes the record required, and it refuses a
   member it does not know. Every sub has `cost`, `cooldown`, `throw_speed`,
   `burst_count`, `burst_speed`, the `body` and `burst` projectile records
   (both read as paint balls), `sound_bank`, `throw_sound` and `empty_sound`
   (and `burst_sound` for the grenade).
   `read_sub` decides by type which subs also read `interval`, `lifetime` and
   `hits` (the planted ones) and which reads `reach` (the wall), so a sub that
   plants is added to that test. `validate_resources` and `sound_references`
   in [tuning_validation.cpp](../game/config/tuning_validation.cpp) walk
   `for_each_sub` too, and check its two strips and its two waves at startup.
3. Write the leaf in [sub_weapon.h](../game/objects/weapons/sub_weapon.h): a `final`
   `SubWeapon` whose constructor passes its `SubType` to the base and resolves
   its strips once, and whose one override is `release(origin, direction,
   velocity)`, returning owned `Projectile`s. Leave the use rules to the base:
   the press edge, the cooldown, `Weapon::spend_paint` on the tool's tank (so
   Endless paint and the tool's low-paint state apply to the sub too), both
   cues, and a velocity of the aim times `throw_speed` plus the player's run,
   never their fall. `release` spends nothing and plays nothing. Add a case to
   `build_sub_weapon`; a type it does not name throws `std::invalid_argument`
   when [PlayerBuilder](../game/objects/player/player_builder.cpp) builds the seat.
   `Player` owns the result, calls `update` after its tool so both draw on one
   tank, and resets it on respawn.
4. Choose what it releases. A thrown burst is a
   [ProjectileGrenade](../game/objects/projectiles/projectile_grenade.h). Something that
   sticks and sprays derives from
   [ProjectilePlanted](../game/objects/projectiles/projectile_planted.h) and overrides
   `spray(release)`, making each drop with `drop`; planting, the emptied mask,
   zero damage, the interval, the lifetime and the `hits` count are the
   base's. Level hands every projectile whose `takes_hits` is true to the
   swept movement step as a breakable (and `Level::strike_breakables` to the
   roller's volume), so enemy shots are spent on it along their path, and
   `Level::burst_projectiles` admits whatever
   `take_burst` returns like a fresh launch, so neither gains a case. Override
   `launch_origin` only for a sub set down beside the player rather than
   thrown from their centre, as [ProjectileWall](../game/objects/projectiles/projectile_wall.h)
   does. Add the new `.cpp` to [game/CMakeLists.txt](../game/CMakeLists.txt).
5. Give it copy: a `name` and a `description` under its key in
   `menu_text.subs.choices` in
   [presentation.json](../game/content/presentation.json).
   [presentation_menu_text.cpp](../game/config/presentation/presentation_menu_text.cpp)
   reads one for every `sub_names` entry and `random`, and refuses a missing
   or unknown key; startup checks that the labels fit. Add the bracketed copy
   to the test locale, `game/content/locales/qps-ploc.json`.
6. Give it a body strip in the `paint_fx` sheet (built by
   [build-paint-fx-art.ps1](../scripts/build-paint-fx-art.ps1)) and a throw
   cue in the bank through the [audio workflow](../game/audio/paint_exe/README.md),
   as for a tool.
7. Teach the bots. `MatchBot::sub_use` in
   [match_bot_combat.cpp](../game/ai/match_bot_combat.cpp) switches on the bot's own
   `SubType` to decide when and where to use it; a sub with no case there is
   thrown at a visible enemy like the grenade. A new planted sub overrides
   `ProjectilePlanted::sub_type`, and `BotWorld::planted_subs` then lists it
   while it stands; decide whether an enemy's blocks a bot's sight (as the
   wall does, in `MatchBotDriver::clear_sight`) and whether bots shoot it (as
   the sprinkler is shot, through `MatchBotObservation::enemy_sprinklers`),
   which is `REV#21`'s answer in
   [the roadmap](feature-roadmap.md#sub-weapons-road11).
8. Extend the `sub_weapons` acceptance case
   ([sub_weapons.cpp](../scripts/acceptance/sub_weapons.cpp)), which names each
   sub and checks its tuning, its use and a seat that carries it, then build
   Debug and Release and run the default acceptance list. Cycle Weapon
   Select's sub row and Random, and play a match with it.

## Add a scored paint object

Scoring is a role, not a registration. Level keeps no list of scored objects:
[Level::level_end_info](../game/objects/level/level.cpp) and
[LevelBotWorld::paint_surfaces](../game/objects/level/level_bot_world.cpp) (behind
`Level::paint_surfaces`) walk Scene's collision objects and ask each for its `paintable()` role
([Collider](../game/objects/terrain/collider.h)). Whatever answers is scored, whatever
its collision tag. The only check runs the
other way: an object tagged `structure_paintable` that is not a
`PaintableObject` throws. The steps below are what the team gate and the fixed
scored slab needed.

1. Choose the base. If the paint lies in axis-aligned bands on a rectangle,
   derive from [StructurePaintable](../game/objects/terrain/structure_paintable.h) and
   override only what changes, as
   [TeamGateStructurePaintable](../game/objects/terrain/team_gate_structure_paintable.h)
   (permission, `mask`, drawing) and
   [TranslatingStructurePaintable](../game/objects/terrain/translating_structure_paintable.h)
   (pose, contact, paint surfaces) do. Both are `final` and keep the base's
   tiles, `paint_total` and capture credit. If the paint lives in a different
   frame, take `Structure` and `PaintableObject` directly, as
   [FixedSlabPaintable](../game/objects/terrain/fixed_slab_paintable.h) does, and own
   the scoring state: its own `PaintTile`s, `PaintCredit` and
   `PaintSplashClips`, and answer `paintable()` with itself. Tiles borrow the
   splash clips, so copying is deleted in both bases.
2. Keep the [PaintableObject](../game/objects/paintable_object.h) contract.
   `paint_total` reports area held now (neutral area in `total`, team areas,
   owner areas by paint owner) and the match's `PaintCredit`.
   `append_paint_surfaces` appends the same tiles in the same order under the
   given `source_index`, and changes nothing else.
3. Pick a collision tag in
   [collision_object_type.h](../game/objects/terrain/collision_object_type.h). Reuse
   `structure_paintable` or `structure_jump_through` when the object collides
   like one of them; the gate passes `structure_paintable` to the base
   constructor. A new tag, as `structure_fixed_slab` was, is appended after
   `none` so existing replay and debug tag values keep their numbers, and is
   added to `is_structure` in that header and to `collision_layer` and
   `collision_mask` in
   [collision_object_type.cpp](../game/objects/terrain/collision_object_type.cpp).
4. Build it in `LevelObjectBuilder::build_collision_object`
   ([level_object_builder.cpp](../game/objects/level/level_object_builder.cpp)),
   returning an owning `unique_ptr<CollisionObject>`. The record's `type`
   selects the slab; a `gate` or `motion` field on a `StructurePaintable`
   record selects the gate or the translating structure. If its shape changes
   how neighbouring faces clip their paint, add it to the `StageContext`
   pre-pass as well, as the slab does through `context.slabs`. Scene owns the
   result from there.
5. Give per-step behaviour a typed borrow through a role. Level's
   `LevelStructures` part collects its movers and then its gates in `admit`
   ([level_structures.cpp](../game/objects/level/level_structures.cpp)), which
   `build_opening_frame` calls, by asking each
   [Structure](../game/objects/terrain/structure.h) for its `mover()` or `gate()`,
   which those two leaves answer with themselves, and Level calls them each
   step through it (`settle_gates`). The slab is static and needed none of this.
6. Teach contacts only what the shape needs, as answers to `Structure`'s
   queries rather than as a new case in its callers. The gate inherits the
   base's painting `on_projectile_contact` and answers `passable_for`; the
   translating structure overrides the handler only to shift the splash back
   into its rest frame before handing it to the base's `paint_from_projectile`.
   The slab answers `slab_geometry`, `top_paint_team`, `top_paint_colour` and
   `cover_point` for its sloped face, which `Player::on_fixed_slab_contact` in
   [player.cpp](../game/objects/player/player.cpp) and the projectile resolution in
   [projectile_contacts.cpp](../game/objects/projectiles/projectile_contacts.cpp) read;
   the translating structure's relative sweep lives there too.
7. Make it authorable and refused in the same words by game and editor: the
   format's vocabulary and tables in the engine-free
   [level_format.h](../game/contracts/level_format.h), the
   [level schema](../game/contracts/level.schema.json) and [level format](level-format.md), the
   editor's [level document](../editor/level_document.cpp) and
   [level JSON](../editor/level_json.cpp), and startup validation. The gate's
   rules sit in the engine-free [team_gate_contract.h](../game/contracts/team_gate_contract.h),
   read by the builder, [content_validation.cpp](../game/config/content_validation.cpp)
   and the editor; the slab's paint polygon in
   [fixed_slab_paint_geometry.h](../game/contracts/fixed_slab_paint_geometry.h) is
   shared the same way.
8. Add its `.cpp` to [game/CMakeLists.txt](../game/CMakeLists.txt), build Debug
   and Release, and run its acceptance case (the existing ones are
   `fixed_slab`, `team_gate` and `moving_structure`). A match on a stage that
   uses it should move the results' totals by its painted area.

Do not reach for a registry, a variant or a flatter hierarchy to make this list
shorter; AGENTS.md keeps this game's object model as it is.

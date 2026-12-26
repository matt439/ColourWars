# Menu presentation data

Shared menu geometry and artwork choices live in `presentation.json`. Pages
still own their widgets, navigation, row/column indices and screen transitions.
The menu design coordinate system remains 1920 by 1080; the existing camera maps
it to the physical window.


> Closed historical records were split to [Menu presentation closed records](records/menu-presentation-record.md) (`REV#18`).

## Shared layout and fills

| JSON path | Shipped value | Use |
|---|---|---|
| `menu_style.layout.position` | `(150, 150)` | Base widget origin |
| `menu_style.layout.size` | `(300, 75)` | Base widget size |
| `menu_style.layout.spacing` | `(250, 150)` | Per-column and per-row offsets |
| `menu_style.sprite_sheet` | `sprite_sheet_1` | Shared fill atlas |
| `menu_style.fill_frame` | `pixel` | Solid frame stretched and tinted for menu shapes |

`MenuPage` copies the layout when it is constructed. Existing page-specific
positions, sizes and spacing continue to override those defaults. Changing the
shared origin does not replace Home, Options, Controls or pause-page overrides.
Each component must be finite. Position is nonnegative, size is positive, and
the first widget must fit the design rectangle. Spacing is nonnegative and at
most the design width/height; zero is valid for a single row or column. A page's
complete arrangement still needs review with its own row count and text.

The shared fill names feed menu chrome, plain backgrounds, paper artwork, stage
preview/briefing shapes, results bars and stick-response previews. Their
identifiers must be nonempty, and startup validates the named frame against the
named atlas. An art replacement must supply an appropriate solid fill.

## Menu sounds

Every menu sound is an object, `{ "name": "<wave>", "volume": <gain> }`, with
the gain in `0..1` and multiplied by the player's SFX preference when it plays.

| JSON path | Shipped value | Plays on |
|---|---|---|
| `menu_style.sounds.direction` | `ui.move` at `1.0` | Focus moves, on every menu page |
| `menu_style.sounds.confirm` | `ui.confirm` at `1.0` | A row or choice is accepted |
| `menu_style.sounds.cancel` | `ui.cancel` at `1.0` | Back |
| `main_menu.sounds.error` | `ui.error` at `1.0` | A refused setup choice |
| `main_menu.sounds.ready` | `ui.ready` at `1.0` | A player readies |
| `main_menu.sounds.unready` | `ui.unready` at `0.7` | A player unreadies |
| `pause_menu.window_open_sound` | `ui.pause_open` at `1.0` | Entering pause |

The name must be a nonempty wave in `menu_style.sound_bank`; startup reports a
missing one under its `.name` path. The other menu-owned cues (`pad_lost`,
`pad_back`, `resume`, `volume_preview`, `series`, the results stings) take the
same shape. `docs/audio-inventory.md` owns which wave each name is.

## Home return focus

Home selects its initial focus once after registering its actions. How to play,
Play a bot, Options and Credits return to their own Home actions. Title, both
Mode Select return paths and the developer page factory use Play. Each child
handles its Back row and B/Escape alike.

### Return focus to Play a bot (`ROAD#45`)

Both exits from the preset review restore focus to **Play a bot**, so the next
Confirm reopens the review. `-HomeReturnFocusOnly` checks the highlighted
Home action and one-Confirm reopen after both Back paths using keyboard and
scripted pad. It also checks that Title entry and ordinary Mode Back focus
**Play**. The [first-match rehearsal](../scripts/probes/painter_visual/menus/first_match_flow_checks.h)
reopens the review from the restored focus and checks that cancellation
preserves the saved setup and controls.

## Home Exit confirmation

Home's Exit action pushes a confirmation child with No initially focused. No
or B/Escape resets actions and pops the child, returning to the same Home page
with Exit focused. Back has priority and an update can make only one focus move;
confirmation requires a later accepted action. Yes alone uses the existing
music fade and application quit. Pending exit suppresses ordinary input and
freezes motion; developer dismissal cancels the queued callback before popping.
Pause and End behavior is unchanged.

The new required `menu_text.confirmations.exit` ships as `Exit ColourWars?`.
It follows the existing normalized, nonblank, single-line text rules. The
heading uses `menu_text.items.exit`, with existing Yes/No labels. Fonts and
paper geometry reuse the shared heading/item/detail fonts and `pause_menu.art`,
`box_size`, `layout`, `heading_y` and `status_y`; the surround uses Home's neutral
fill. No numeric field or artwork asset is added. The page captures its text
and uses the existing input rearming, shared motion and Reduce effects policy.

## Open save folder

From Home, open Options, move right from Graphics and select **Open save
folder**. Windows Explorer opens the folder containing the game's save JSON
and the `stages` subfolder. The action resolves the same location as the save
system, including the executable-relative fallback when Local AppData is
unavailable. Options shows a warning if the folder cannot be opened. The
action minimises the game in fullscreen so Explorer is visible.

## Options Vsync

The required `menu_text.items.vsync`, shipped as `Vsync`, is the forty-sixth
menu item. Options shows it as an On/Off row 2, after Fullscreen and before
Team palette. Controls/audio, Restore defaults, Apply and Back move to rows 4
to 7 (after Graphics later joined as row 5, the nine rows in
`game/config/presentation/menu_geometry.h` place Controls at 4, Graphics at 5,
Restore defaults at 6, Apply at 7 and Back at 8). Eight rows at the menu item font (`lato_black_48`, 77-pixel lines) do
not fit between the first-row anchor and the status at y = `885`, so Options'
rows and their values draw in the new required `main_menu.fonts.options`,
shipped as `lato_black_36`, with `main_menu.options_spacing.y` at `82` (later
adjusted to `80` when Graphics joined as the ninth row, with Open save folder
beside it from Home). Every
other page keeps `menu_style.fonts.item`. Startup validates the Options rows,
values, resolution text and Back card against the Options font.

## Options Restore defaults

The required `menu_text.items.restore_defaults`, shipped as `Restore defaults`,
is appended as the thirty-seventh menu item. Options places it at row 4 after
Controls/audio (row 3); Apply and Back are rows 5 and 6. The existing first-row
anchor and status y = `885` remain, with `main_menu.options_spacing.y` changed
to `100` for the seven rows. `GAP#L9` later added Vsync as row 2, which moved
Restore defaults to row 5 (and Graphics later moved it to row 6, Apply to 7
and Back to 8), and gave the rows their own font
([Options Vsync](#options-vsync)).

Options captures geometry from `main_menu.setup_focus_padding` (`28, 7`) and
`setup_shadow_offset` (`2`) while its paper colours remain live in
`main_menu.art`. The local paper-geometry override keeps the existing item font
and does not change other pages. No numeric field, font or asset is added.

Restore defaults stages only the canonical `SaveData{}` resolution, fullscreen
and palette values: 1920x1080, windowed and Random. It does not write Save,
change the application display or reset play/pad settings. Display-changing
Apply uses the trial below; palette-only or unchanged-display Apply retains
direct persistence. Back discards the pending
values, and returning from Controls/audio retains them. Applied fullscreen
still disables resolution and shows its live dimensions until Apply, even when
the restored pending fullscreen value is Off.

## Options display trial

Changed resolution/fullscreen preferences or application-reported fullscreen state open a
display-trial child above the retained Options page. It owns the three candidate
display/palette fields and the prior configured Save preset plus the prior
application-reported fullscreen state from `Application::fullscreen()`. Save and
file bytes remain unchanged until Keep.
Palette-only and unchanged-display Apply retain the direct path. Keep preserves
current play/pad settings; a failed write leaves the new active display/palette
preferences and prior file intact, with the existing save-failure status.

The appended required `menu_text.items.keep` and `revert` bring the item count
to 39. The question is `menu_text.confirmations.display`, shipped as
`Keep these display settings?`. Required `menu_text.display_trial_countdown`
ships as `Reverting in {seconds}s` and must contain exactly one `{seconds}`
token. This is a bounded countdown substitution, not a general formatting
language. `main_menu.display_trial_seconds` is finite, from `1` to `60`, shipped
as `15`. The page captures Pause art/fonts, overriding focus padding and shadow
with the existing `main_menu.setup_focus_padding` (`28, 7`) and
`setup_shadow_offset` (`2`). It retains the Pause palette and keyline (`4`).
This display-only padding/shadow recipe leaves Pause art unchanged and adds no
numeric layout field. It uses the existing Options heading, Keep row 0,
safe initial Revert row 1 and a centered countdown below the two rows.
Countdown information remains visible with Reduce effects.

Revert, B/Escape, expiry, deactivation, coverage, developer reset and owner unwind
cancel the trial. A covered terminal child closes only itself when uncovered.
Rollback reissues the prior configured preset and `Application::fullscreen()`
state. On Win32 this is the last requested application state and fullscreen uses
borderless window styling, without an independent OS success/readback guarantee.
It does not restore arbitrary dragged size, placement or maximized state. Options can retain its
candidate for retry. Time accounts for elapsed updates and steady-clock time on
the next update; no rollback can run while the process is stopped. The status
roles `options_reverted`, `options_display_failed` and `options_rollback_failed`
report revert and display/rollback exceptions. Human/hardware qualification
remains open under its existing owners.

## Paused Options

Pause's four rows are Resume, Restart, Options and Quit. Options is a pushed
child of the retained Pause page. Both Back routes return to that same Pause
with Options focused, without resuming the match or starting its resume count-in.
Main-menu Options retains its existing Home return. Paused Options, its display
trial and the nested Controls/audio and Pad Sticks pages share the opening-device
and disconnected-device fallback policy. A paused Options page cannot use the
developer match-start route.

The existing `pause_menu.layout.spacing.y` is now `120` rather than `115`.
Options' measured item-font height (`82`) and two 18-unit focus pads require
`118`, leaving two design units of row-envelope clearance. The final row moves
15 units lower, and Pause-derived confirmations reuse the same spacing. No new
field, font or art asset is introduced.

The required `menu_text.options_palette_timing` ships as
`Palette applies next round or restart.` It is persistently shown only in paused
Options, using the existing detail font without scaling at
`(main_menu.options_value_x, main_menu.options_heading_position.y)`. Text and font
are captured when the page opens; the shipped detail-36 caption measures 834 by
62 design units. No numeric geometry field is added. Applying
the saved palette affects the next round/restart, preserving the running match's
player, paint and HUD colours. Display/palette save and trial behavior retain
their existing limits, including configured-preset/application-state rollback
without independent OS success/readback or arbitrary-window-placement guarantees.
Human and hardware qualification remains separate.
The implemented defaults, return focus, Exit confirmation, display trial and
paused access complete `GAP#3.2`.

## Mode and Player Count paper

The required `main_menu.setup_box_size` supplies the common paper panel for Mode
and Player Count. Its shipped value is `(1760, 920)`, centered in
`(1920, menu_style.chrome.footer_y)`. The pages copy `main_menu.art` for paper,
ink, shade colour and pen width, replacing its card padding and shadow offset
with the required `main_menu.setup_focus_padding` (`28, 7`) and
`main_menu.setup_shadow_offset` (`2`). The solid surround uses
`main_menu.backgrounds.home`. `MenuPaperArtwork` draws only the enabled
focused row's card and detached arrow; neither page has a persistent
primary-action card.
The legacy brand and focus stripe are suppressed on these two pages. The
controls footer remains visible.

The panel dimensions must be finite and positive, at most `1760` wide and at
most `menu_style.chrome.footer_y - 40` high, leaving at least 20 design units
above and below. Shared paper-art validation includes this panel's size. Startup
requires positive, finite setup padding no greater than `(48, 24)`, with each
component greater than `setup_shadow_offset + main_menu.art.keyline_width`.
The setup shadow offset must be finite and between `0` and `24`. This leaves
clearance for the pressed face, its keyline and its shadow. Startup also checks
each actual heading, row and solo hint against the usable paper
interior, retaining the transparent text-shadow extents. Focused rows reserve
their card padding, detached arrow and extra shade clearance; this reserved
height must fit the authored row spacing. The drawing includes its shade inside
the card, while validation conservatively reserves the extra clearance. The
setup-specific vertical padding keeps each actual text envelope, retained
shadow extent, both 7-unit pads and 2-unit shade clearance within that page's
authored row stride. These checks reject content that would cross the paper
edge or another row, without adding a new fitting path.

Heading, item and hint shadows have zero alpha, while their authored offsets
still participate in layout bounds. Mode's three `OptionRow`s (Match length,
Series stage and Variant) use a local style copy with transparent shadows and
the paper inks. Their values retain scale 1. Startup requires positive
value-column space within the usable paper interior; each value refresh checks
the actual compound label/value bounds with the full card and arrow reserve.
The page captures the item font, paper art and row spacing for those checks.
The current row positions and choices are [below](records/menu-presentation-record.md#mode-and-player-count-labels).
The paper uses the existing shared solid texel with point sampling; the text
layer remains linear-filtered. Each page captures its setup-art copy when it
opens; reopening adopts edited values.

## Join paper

Join reuses `main_menu.setup_box_size` and the captured setup-art copy described
above, including the focus-padding and shadow-offset overrides. Its solid
surround uses `main_menu.backgrounds.home`. There are no new data fields
or artwork assets. `MenuPaperArtwork` draws the outer panel without a
focused-row card or detached arrow. A static underline identifies the row P1
can edit: Up/Down selects an unclaimed non-host human or an existing bot, and
Left/Right changes Human, Bot (Easy), Bot (Normal) or Bot (Hard). A new bot
starts at Normal; a joined human must leave before its row can change. The
underline uses the row's measured width and `menu_style.chrome.rule_height`
for its thickness and gap. The controls footer remains visible and the legacy
brand is suppressed.

Connected humans, bot rows and the existing claim/release gutter stripe use captured
`focus_ink`; unclaimed rows and reserved missing devices use `disabled_ink`.
Heading and status use ordinary `ink`. Heading, item and status shadows have
zero alpha but retain their authored offsets, fonts, anchors and logical
bounds. Device/roster labels, reconnect suffix and status copy remain unscaled;
their words come from `menu_text.labels` and `menu_text.connection`.

Page checks use the actual generated row labels, host underline and captured gutter rectangles,
plus heading and status bounds, to require containment in the usable paper
interior. They also preserve the heading, player rows and status in that
vertical order. These checks retain text-shadow extents and add no fitting or
wrapping. The paper and gutter use point sampling; lettering stays linear.
Bots need no device to make setup ready. Every human must be connected before
P1 can continue; only human seats contribute screen panes. One-player practice
stays bot-free. Stable device claims, reconnect, Back/rescue and the bounded
gutter motion retain their existing behavior.

On Team and Weapon Select, P1 uses Up/Down to select P1 or a bot row, marked by
the same static underline. Left/Right and Confirm/Back apply to that row; other
humans control their own rows. Every participant must confirm separately.
`menu_text.prompts.bot_team` and `bot_weapon` describe this host routing only
when the roster contains bots. Random teams includes bots and clears all
readiness; multiplayer still needs both teams. Bot labels retain their stable
participant number and explicit difficulty. The runtime and attended gameplay
qualification belong to [ROAD#10](feature-roadmap.md#ai-bot-players-road10).

Weapon Select also shows each row's handicap (`menu_text.labels.handicap_none`,
`handicap_plus_one`, `handicap_plus_two`) under the row's label in the tool-name
font, which keeps the row within its spacing. X / R cycles an unready row's level; presentation validation fits every
level beside every label before the first tool tile. The mechanic belongs to
[ROAD#5](feature-roadmap.md#handicaps).

The same line names the row's sub weapon (`ROAD#11`): `menu_text.subs.line`,
`"{handicap}   Sub: {sub}"`, and `choosing` while the sub is being chosen.
A row picks its tool, then A moves it to its sub, where Left/Right cycles the
grenade, sprinkler, paint wall and Random and the description column shows the
sub's `menu_text.subs.choices.*.description` in place of the tool's; A again
readies it, and B steps back one step at a time. The page advances when every
row is ready. Back leaves the page when all rows began the frame on their
tool. Validation fits every Boost level with every sub in both steps before
the first tool tile, and every sub description in the
description column. The rule is `LoadoutChoice`
([loadout_choice.h](../game/states/main_menu/loadout_choice.h)).

### Show readiness on each setup row (`ROAD#46`)

**Built 2026-11-20.** Team Select shows **Choose a team**, **Confirm team** or
**Ready** beside each row's choice icons. Every Team card reserves space for
all three states, so its paper stays put when a player confirms, backs up or
shuffles. Weapon Select shows **Choose tool**, **Choose sub** or **Ready**
below the active description. Its original Boost and Sub line still names the
sub and shows the selection arrows during that step.

`menu_text.setup` in [presentation.json](../game/content/presentation.json)
provides the five labels. Startup validates the status glyphs, row spacing and
paper bounds. Team labels follow the selected team and its confirmation, while
Weapon labels follow `LoadoutChoice::Step`. The host underline marks the host's
current row and guest pads control their own.

`-TeamSetupOnly` checks the mixed states across two to four rows, including
shuffle, Back and final confirmation. `-FirstMatchFlowOnly` checks host and
sparse guest input with a bot between them, in English and `qps-ploc`.
`-TeamPaperOnly`, `-TeamFocusOnly` and `-WeaponPaperOnly` compare the rendered
labels and paper geometry against independent references.

## Shared paper focus and press motion

The required `menu_style.motion` object controls the shared paper focus arrow,
accepted-press response and setup-choice accents:

| JSON path | Shipped value | Use and accepted range |
|---|---|---|
| `menu_style.motion.focus_duration` | `0.14` seconds | Arrow settling time, greater than zero and at most `0.5` seconds |
| `menu_style.motion.press_duration` | `0.12` seconds | Card release time, greater than zero and at most `0.5` seconds |
| `menu_style.motion.arrow_travel` | `1.5` keyline widths | Initial inward arrow offset, from `0` to `2` |
| `menu_style.motion.press_fraction` | `0.65` | Initial card depression as a fraction of its existing shadow offset, from `0` to `1` |
| `menu_style.motion.selection_inset_fraction` | `0.04` | Setup-choice inset on each side as a fraction of the icon's shorter side, from `0` to `0.08` |

Every value must be finite. A zero travel, press or selection-inset fraction
disables that part of the drawing. Each page captures these values when
constructed, so reloading presentation does not change an in-flight response;
reopening uses the new values. Paper colours, keyline width, focus padding and
shadow offset retain their page-specific art records.

The arrow responds to an actual change between visible, enabled focused widgets;
initial focus is settled. On retained pages, successful activation such as Apply
and permitted left/right value adjustment restart one visible press response.
The paper face moves within the existing card envelope, leaving labels and
widget/navigation bounds fixed. Title proceed, transitions and pops run
immediately, before an outgoing-card press can be shown. Repeated draws sample the same state; only
positive, finite active updates advance the timers. Suspension, deactivation,
resume and developer input reset clear interrupted responses.

The applied Reduce effects preference suppresses both ornaments immediately
and retains the settled arrow and card. Pending Controls / audio edits take
effect on Apply through the existing preference policy. Turning Reduce effects
off starts settled; the next ordinary event can animate. Title/Home,
Options/Credits, Mode/Player Count, Controls / audio, Pad sticks,
Pause/confirmation and End use this shared drawing. Results has no shared focus
cursor and stays static.

## Setup selection motion

Mode and Player Count use the shared paper focus arrow and press response above.
Their panel, lettering and navigation rectangles stay fixed. Accepted duration
changes briefly depress the focused card face; rejected actions do not create
an acknowledgement.

Team selection owns one motion clock per player row. An actual team-choice
change briefly contracts the chosen team icon inside its unchanged canvas.
Successful ready/unready changes acknowledge that row; a successful team
shuffle restarts one bounded response per row, including rows whose team does
not change. The existing selected frame, confirmation tint and team rules
still determine the visible choice.

Weapon selection uses the same per-row response on actual choice changes and
successful ready/unready changes. Only the tile and border contract, clamped
to their existing icon padding. The tool, paint mask, supply art, lettering and
player badge retain their positions. Initial choices start settled; repeated
navigation replaces the current response rather than stacking it. Confirmation
of the final player advances immediately with the existing random-choice
resolution and transition timing.

The setup clocks share `focus_duration` and `press_duration`; their maximum
inset uses `selection_inset_fraction`. Only finite positive active updates
advance them, and drawing samples the same state. Applied Reduce effects
immediately draws the settled selection. Inactive or missing-player gating,
suspension, resume, deactivation, developer interception and input reset clear
interrupted responses. Input callbacks, readiness, navigation and widget bounds
do not depend on the drawing.

### Join and arena-stage motion

Join retains one response clock for each player row. An accepted claim or release
briefly draws a thin stripe in that row's existing left focus padding; it slides
and shrinks away using the captured press clock and existing accent width. The
final roster is refreshed before the response starts. Releasing and replacing a
seat in the same update restarts one response for that row. Empty rows retain
their positions, so another player's response does not move when a seat leaves.
Row lettering, connection status, heading, roster and widget bounds remain fixed.
The paper treatment above changes the stripe to captured focus ink without
changing its gutter rectangle or clocks.

The stripe is absent at rest and with applied Reduce effects. A connection or
input-slot change quietly clears the old response; reconnecting does not pretend
that a new join was accepted. The existing readiness snapshot, final-claim
barrier and Player 1 Back behavior remain unchanged.

Arena selection moves only the existing briefing stripe inward within the
padding above its text. An actual browsed-slot change uses the captured focus
clock; successful lock and unlock use its press clock. Repeated events replace
one bounded response. The travel uses the existing accent width and is clamped
inside the briefing padding. Initial and reduced-effects stripes are settled.
Preview, briefing text, status, navigation, selection geometry and input timing
remain fixed. The final Random confirmation keeps its outgoing Random view and
music-exit behavior. Resolving the stage adds no motion response or visual
refresh and preserves the existing single Random selection draw. Accepted final
Start settles any unfinished lock or browse response before the outgoing fade,
without refreshing the displayed Random text/preview or adding a new pulse.

Both pages register these clocks with the shared interruption and Reduce effects
policy described above. No new presentation fields or artwork assets are needed.
All planned menu-motion surfaces are implemented, and the author accepted the
focus and selection motion on 2026-10-17
([`POL#10`](records/polish-plan-record.md#movement-and-interaction-feedback)).

## Team paper and cards

The required `main_menu.team_box_size` supplies Team Select's outer paper panel,
shipped as `(1840, 920)` and centered in
`(1920, menu_style.chrome.footer_y)`. This wider panel preserves the player
badges and card padding at their existing positions. Dimensions must be finite
and positive, at most 1840 wide and at most `footer_y - 40` high. The page
captures `main_menu.art` with the existing `setup_focus_padding` and
`setup_shadow_offset` overrides; row cards copy this art with their paper fill
set to `focus_fill`. The solid surround uses `main_menu.backgrounds.home`. There
is no shared focus cursor, focused-row card or detached arrow. The controls
footer remains visible and the legacy brand is suppressed.

Each static row card is the union of its actual player label, retained
transparent text-shadow extents, player badge and three choice-icon rectangles,
inflated by setup focus padding. Fonts, player/icon anchors and logical bounds
are unchanged. Heading, label and warning text use captured dark ink. Their
shadows have zero alpha, while the original shadow offsets still participate
in bounds. The required
`main_menu.team_select.warning_position`, shipped as `(150, 860)`, places the
existing warning below the roster. It must be finite, nonnegative and within
the design area above the footer. Generated player labels and the warning use
the captured `menu_text.labels` and `menu_text.connection` copy.

Team spacing and icon size must be finite and positive. Startup resource checks
validate actual heading/warning glyphs and retained shadow bounds. Runtime
checks require complete row cards inside the usable paper interior, rows after
the heading without overlap, labels ending before choice icons and the warning
following the complete cards. No new fitting or scaling path is introduced.
The existing icon motion and readiness tints remain independent of the static
paper; Reduce effects retains the settled choices. Texture artwork uses point
sampling and lettering stays linear. The shared solid texel reproduces the new
paper without a new runtime asset.

## Team-selection pictures

`main_menu.team_select.sheet` selects the team-choice atlas. The `frames` and
`selected_frames` objects each name three fixed roles: `a`, `center`, and `b`.
The selected frame marks the current choice; confirmation still changes its tint.
The shipped atlas is `sprite_sheet_1`, with these unchanged frame names:

| Role | `frames` | `selected_frames` |
|---|---|---|
| `a` | `team_select_a` | `team_select_a_selected` |
| `center` | `team_select_center` | `team_select_center_selected` |
| `b` | `team_select_b` | `team_select_b_selected` |

All seven identifiers are required and checked against loaded resources before
menus can open. The page captures its frame names with its atlas, so an open
page keeps a coherent asset set if presentation is reloaded or saved while it
exists. Opening the next page uses the new choices. Team selection, readiness,
shuffle behavior and frame tinting are unchanged.

Debug `tune` reports shared layout numbers as **next screen**. Rejected values
leave the live records and pending edits intact; strings remain outside the
numeric tuner. See [live tuning](debug-console.md#live-tuning).

## Weapon paper and tiles

The required `main_menu.weapon_box_size` supplies Weapon Select's outer panel,
shipped as `(1840, 920)` and centered in
`(1920, menu_style.chrome.footer_y)`. Dimensions must be finite and positive,
at most 1840 wide and at most `footer_y - 40` high. The wider panel preserves
the player badges at their existing anchors. It captures `main_menu.art` with
the setup focus-padding and shadow-offset overrides on the neutral Home
surround. The controls footer remains visible, with the legacy brand and shared
focus cursor/arrow suppressed.

The existing icon-border envelope becomes a stepped paper tile, shipped as
136 by 80 design units, preserving the 125-unit row stride without an enclosing
row card. The tile uses the captured catalog's sheet and fill frame, including
custom replacements, and the shared paper primitive's existing layers and
premultiplied colours. Its pen uses `menu_style.chrome.rule_height` (`2`), its
shadow uses the captured setup shadow offset (`2`), and its face retains the
live unready/ready white/mint tint. Existing choice/ready/unready motion
contracts only this tile and border; source-fitted tool, paint and final
supply-strip layers stay fixed.

A fixed cream canvas uses the existing menu heading colour beneath the preview.
It covers the original icon rectangle plus keyline bleed bounded by the smaller
of the rule width and minimum icon padding (`2` shipped), within existing
padding. The animated readiness surround stays outside this fixed canvas,
preserving protected inner pixels and all artwork/input geometry during motion.

Heading, player labels and weapon names use captured dark ink, with focus ink
for confirmed names. Descriptions retain the authored
`main_menu.weapon_description.colour`, now shipped as `1B1C20`. All text-shadow
alphas are zero, retaining their original offsets and logical bounds, including
the player label's default `(2, 2)`. Fonts, anchors, scales and captured
catalog/name/description/artwork relationships remain unchanged through refresh;
reopening adopts edits. Random palette preview remains neutral and the final
Random choice preserves its existing RNG draws.

Weapon spacing and icon size must be finite and positive. Resource validation
adds heading containment after the existing checks, preserving their diagnostic
priority. Runtime checks use actual text/shadow, badge, maximum tile-envelope,
name and description bounds to require paper containment, ordered rows and
separate columns. The complete contraction envelope must retain positive paper
faces. No new fitting path or runtime asset is introduced. Texture artwork
remains point-filtered and lettering linear-filtered.

### Weapon description wrapping

Descriptions wrap to the required `main_menu.weapon_description.max_width`,
shipped as `920`, which must be finite and positive. The page draws them with
`WrappedTextDropShadow` ([`game/states/wrapped_text_drop_shadow.h`](../game/states/wrapped_text_drop_shadow.h)),
a `UiTextDropShadow` that passes every string through the engine's
`RenderResources::wrap_text` (`Font::wrap`, engine `v0.3.0`) in its own font, at
its width divided by its scale. The wrap is greedy and measured as `measure_text`
measures; it only adds breaks at spaces, keeps every authored `\n`, and never
splits a word. At a break the last space before the overflow becomes the line
break and any other spaces stay, so repeated, leading or trailing spaces can
start or end a line; shipped descriptions are single-spaced and have none. Every shipped
description's widest line (`859` for the Mister) is inside the width, so each
draws exactly as authored and no pixel moved when wrapping was turned on.
Startup refuses a description holding a single word wider than the width,
naming the key and the word (`text_wrap::check_fits`,
[`game/config/text_wrap.h`](../game/config/text_wrap.h)); the paper containment above still bounds the
wrapped block. Wrapping is opt-in per widget: every other menu text keeps its
authored breaks and width-only scale fitting. `scripts/acceptance/text_wrap.cpp`
pins the breaks, and the Weapon paper probe opens the real page with a
description that only fits once wrapped.

## Weapon-selection names and artwork

`main_menu.weapon_select.sheet` selects the weapon-choice atlas and
`main_menu.weapon_select.fill_frame` names the fill used for its stepped tile.
Both identifiers
are required and nonempty. Their shipped values are `weapon_paint` and `pixel`;
they are independent of the shared menu fill.

The required `main_menu.weapon_select.choices` object has seven fixed keys:
`sprayer`, `sniper`, `roller`, `mister`, `bucket`, `umbrella`, and `random`. Every choice must
provide all four string fields below, even when an optional layer is empty:

| Field | Meaning |
|---|---|
| `name` | Display name, normalized and checked for the font that draws it |
| `frame` | Required, nonempty base-art frame in the selected atlas |
| `paint_frame` | Team-coloured overlay frame; `""` disables the overlay |
| `supply_strip` | Supply animation strip whose final frame is shown; `""` disables it |

The shipped mappings preserve the former switch's choices:

| Key | `name` | `frame` | `paint_frame` | `supply_strip` |
|---|---|---|---|---|
| `sprayer` | `Sprayer` | `sprayer` | `sprayer_paint` | `sprayer_supply` |
| `sniper` | `Sniper` | `sniper` | `sniper_paint` | `""` |
| `roller` | `Roller` | `roller` | `roller_paint` | `""` |
| `mister` | `Mister` | `mister` | `mister_paint` | `mister_supply` |
| `bucket` | `Bucket` | `bucket` | `bucket_paint` | `""` |
| `umbrella` | `Umbrella` | `umbrella` | `umbrella_paint` | `""` |
| `random` | `Random` | `random` | `""` | `""` |

Names use the existing UTF-8 punctuation normalization and must be nonblank,
single-line printable text. The content range after normalization is U+0020 to
U+007E, and startup also checks every name against the actual
`main_menu.fonts.weapon_description` atlas. Unsupported glyphs, line breaks and
missing fields fail while the source key is available for the diagnostic.
The measured name width plus the absolute horizontal detail-shadow offset must
fit `main_menu.weapon_description.x_offset`, the finite, positive gap before
the description column. This uses the actual font's measurement rather than an
arbitrary character limit.

Startup resolves the sheet, fill, base frames and each nonempty optional layer.
Base frames must have positive source dimensions. A paint overlay must share
its base frame's canvas size and origin. A supply strip must have a positive
frame count and the same canvas size as its base frame; icons using a supply
strip require zero origin. These checks keep the fitted base artwork and its
team-coloured layers aligned.

The page captures the catalog when opened. An open page retains its names and
artwork together if presentation is reloaded or saved; reopening uses the new
catalog. These strings are edited in JSON and remain outside numeric `tune`.
The fixed keys continue to identify the existing weapon enums, so display-name
edits do not rename save or command identifiers. `random` is a display choice,
not a weapon-tuning record: confirmation still resolves it through the existing
random-primary selection, without changing selection order or RNG draws.

## Stage Select paper and briefing

The required `main_menu.stage_box_size` supplies Stage Select's outer panel,
shipped as `(1840, 920)` and centered in
`(1920, menu_style.chrome.footer_y)`. Dimensions must be finite and positive,
at most 1840 wide and at most `footer_y - 40` high. The page captures
`main_menu.art` with the existing setup padding and shadow overrides on the
neutral Home surround. The legacy brand and shared focus backing are suppressed;
the controls footer remains visible.

The `focus_fill` briefing artwork encloses the authored briefing rectangle and
the actual five briefing rows, status and hint bounds expanded by
`3 * keyline_width + shadow_offset`. This card is recomputed after actual
selection refreshes, so the live hint fit remains covered. Its logical layout,
540-by-665 fitting budget, fonts, anchors and widget bounds stay unchanged.
Runtime checks require complete outer-paper/card containment and separation
from the preview. The heading resource guard follows the existing guards to
preserve diagnostic priority.

The required `main_menu.stage_select.selected_ink`, shipped as `111216`, supplies
the live confirmed stage-name/status colour. Their unconfirmed colour remains
the live `unselected`, now shipped as `1B1C20`. The preview edge retains the live
mint `selected` colour, and the required `main_menu.stage_select.preview_background`,
shipped as `121827EE`, is the backing behind the preview, captured when the page
is built. The briefing label and goal use captured focus ink;
the remaining static paper labels use captured art ink. Paper shadows have zero
alpha, retaining the authored shadow offsets and text extents. The Random
question mark retains its existing light colour and visible shadow on the
unchanged dark preview.

Name/hint fitting, captured text/fonts, eligibility, browse/lock/unlock,
reconnect, the existing final Random draw and latched outgoing view, input,
stripe motion/Reduce effects and music handoff keep their existing behavior.
StagePreview rendering and arena content are unchanged. The existing fill
supplies the new paper without runtime assets or an atlas recipe; textures
remain point-filtered and lettering linear-filtered.

## Remaining text slices (`GAP#8.4`)

**Current scope completed (2026-10-19).** The existing wording is owned by
presentation data in the bounded roles described above. Shared On/Off/Random
values and fixed labels, shared menu device/roster labels, packed missing-pad
lists and Arena briefing mode/roster summaries, Arena numbering and Random
availability, and
preference percentages, duration units/Default notation, resolution values and
End continuation labels, the three plain Results labels, four fixed Session
result messages, the series score line, numbered Results heading and three
competitive winner messages, contribution team separators and solo-coverage
and A/B percentage wrappers are implemented. Existing numeric formatting,
reveal timing and solo/series distinctions are retained.

Deadzones already use the shared percentage template, including the inherited
value; introducing a new inheritance marker is separate work.

Each implemented role adds only the fields and substitutions its callers need;
there is no general formatting language. Required tokens must occur exactly as
the caller expects; reject missing, repeated or unknown tokens with a named
content error. Check actual font glyphs and measured bounds for the composed
output, including long supported text and the caller's numeric limits.

Keep the existing page capture/adoption behavior: a page retains its captured
copy where it does today, and reopening adopts edits. Acceptance covers actual
refreshes and reopening as well as malformed content. Navigation, readiness,
input ownership, RNG, gameplay values, persistence and results stay unchanged.
The shipped copy is retained. The locale axis (`GAP#L11`) lays a translation
over this copy before `Presentation` reads it; [localisation.md](localisation.md)
is its contract. This text extraction does not introduce a general formatter or
change canonical player identities, A/B marks or numeric percentage spelling.

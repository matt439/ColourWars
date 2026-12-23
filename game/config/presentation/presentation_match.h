#pragma once

// The in-match and visual records read from presentation.json: music mix,
// HUD, identity, camera, feedback, figure, respawn, opening and the debug
// overlay, with the team palette the match colours from. Gameplay objects include this file rather than
// presentation.h, so the menu records do not reach them; presentation.h
// includes it.

#include "engine/math/rectanglef.h"
#include "engine/math/vector2f.h"
#include "engine/render/colour.h"
#include "game/objects/weapon_type.h"
#include "game/objects/team_colour.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <vector>

// Music gain ramps use the active application's clock, separate from simulation.
struct MusicMixPresentation
{
	float fade_in = 0.0f;
	float fade_out = 0.0f;
	float pause_gain = 0.0f;
	float duck_time = 0.0f;
	float restore_time = 0.0f;
};

// Countdown drawing dimensions use the match reference pixels; timing is seconds.
struct CountdownArtPresentation
{
	labrador::Colour ink;
	labrador::Colour paper;
	labrador::Colour shade;
	labrador::Colour number;
	labrador::Colour go;
	float keyline_width = 0.0f;
	float shadow_offset = 0.0f;
	float beat_duration = 0.0f;
	float pulse = 0.0f;
};

// Screen-space layout for the start signal and device-specific reminders.
// The countdown's controls reminder and the practice lesson cards. Their
// words are menu_text.controls or the lesson's, measured in this font by
// validate_controls_reminders and validate_stage_text (content_validation.h).
struct ControlsTextPresentation
{
	std::string font;
	labrador::Colour colour = labrador::Colour::white;
	labrador::Colour shadow_colour = labrador::Colour::black;
	labrador::Vector2F shadow_offset = { 0.0f, 0.0f };
	// Down the screen, as a fraction of its height, so the legend clears the
	// countdown at any resolution.
	float y = 0.8f;
};

struct MatchPresentation
{
	labrador::Vector2F reference_size;
	labrador::Vector2F countdown_size;
	float countdown_center_y = 0.0f;
	labrador::Vector2F stage_entry_size;
	float stage_entry_top = 0.0f;
	labrador::Vector2F controls_margin;
	labrador::Vector2F controls_padding;
	float controls_gap = 0.0f;
	// Player-facing arena backdrop caption font (kept separate from debug_overlay.font).
	std::string arena_caption_font;
	ControlsTextPresentation controls_text;
	CountdownArtPresentation countdown_art;
};

// ROAD#26: a steady, in-body plaque for settled gate permission. World units;
// drawing scales the plaque down to preserve the gate's paintable faces.
struct GatePermissionPresentation
{
	labrador::Colour ink;
	labrador::Colour paper;
	labrador::Vector2F size;
	float inset = 0.0f;
	float keyline_width = 0.0f;
};

// ROAD#27: a steady sign below a paint ferry. The upper row shows paint's
// current demand; the lower row reports the last committed motion step.
// A paint lift's sign (ROAD#28) is the same sign scaled to lift_width, since a
// lift is narrower than the sign, and clamped to the lift's clear column at
// Level admission; a ferry's never grows past its body.
struct FerryDirectionPresentation
{
	labrador::Colour ink;
	labrador::Colour paper;
	labrador::Vector2F size;
	float gap = 0.0f;
	float keyline_width = 0.0f;
	float lift_width = 0.0f;
};

struct PaintFillPresentation
{
	labrador::Colour ink;
	labrador::Colour paper;
	float mark_size = 0.0f; // world units
	float sweep_seconds = 0.0f;
};

// World-camera accent sizes in world units, and their timing in seconds.
struct ViewShakePresentation
{
	float hurt_amplitude = 0.0f;
	float elimination_amplitude = 0.0f;
	float landing_amplitude = 0.0f;
	float landing_min_speed = 0.0f;
	float landing_full_speed = 0.0f;
	float duration = 0.0f;
	float cycles = 0.0f;
	float repeat_delay = 0.0f;
};

// World framing uses the full display height; split panes inherit their fraction.
// This is independent of menu and HUD coordinates and of the physical resolution.
struct CameraPresentation
{
	float reference_height = 0.0f;
	// Optional global framing controls. Zero keeps the original height-based
	// scale and follow focus; lead is also bounded by a quarter of the pane.
	float minimum_world_width = 0.0f;
	float horizontal_lead_seconds = 0.0f;
	float horizontal_lead_max_distance = 0.0f;
	ViewShakePresentation shake;
};

// Shared monochrome roster badge. Geometry is cosmetic; device slots never
// choose identity. UI sizes are design units, world sizes are world units.
struct PlayerIdentityPresentation
{
	bool enabled = true;
	labrador::Vector2F world_size;
	// Bottom-centre offset above the player's collision rectangle.
	labrador::Vector2F world_offset;
	// The bot's full roster/difficulty label above its ordinary world badge.
	labrador::Vector2F bot_label_size;
	float bot_label_gap = 0.0f;
	float emphasis_duration = 0.0f;
	float emphasis_scale = 1.0f;
	labrador::Vector2F ui_size;
	float ui_gap = 0.0f;
	labrador::Colour background_colour = labrador::Colour::white;
	labrador::Colour ink_colour = labrador::Colour::black;
	float border = 0.0f;

	// The UI badge just before a label, centred on it vertically. The label
	// keeps its geometry; UiPlayerBadge and the roster-label checks share this.
	labrador::RectangleF ui_badge_before(const labrador::RectangleF& label) const
	{
		return labrador::RectangleF(label.x - ui_size.x - ui_gap,
			label.y + (label.height - ui_size.y) / 2.0f,
			ui_size.x, ui_size.y);
	}
};

// Closing-clock drawing dimensions use HUD reference pixels; timing is seconds.
struct ClosingClockPresentation
{
	labrador::Colour ink;
	labrador::Colour paper;
	labrador::Colour shade;
	labrador::Colour text;
	labrador::Colour accent;
	float keyline_width = 0.0f;
	float shadow_offset = 0.0f;
	float tick_reach = 0.0f;
	float beat_duration = 0.0f;
};

// The PAINT label inverts into an ink tag while the tool is low (POL#38), a
// lightness change that needs no hue. HUD reference pixels; Reduce effects
// holds the tag steady instead of blinking.
struct HudLowPaintPresentation
{
	labrador::Colour tag;
	labrador::Colour text;
	labrador::Vector2F padding;
	float blink_period = 0.0f;
};

// The sub weapon's readiness beside the PAINT label (ROAD#11): a keylined
// square, solid ink when a press would release the sub and paper when it
// would not, plus an ink tick across the PAINT meter at the sub's cost while
// the tank is spent on it. HUD reference pixels.
struct HudSubMarkPresentation
{
	float size = 0.0f;
	float gap = 0.0f;
};

// A hollow marquee centred on the mouse pointer's hotspot (POL#39), so the
// small system cursor can be found over pale, dark or painted scenes. It
// surrounds the aim point without covering it, and never moves aim. Window
// reference pixels at 1080 lines; steady, so Reduce effects keeps it as is.
struct CursorMarkerPresentation
{
	// The window height the sizes are authored at.
	static constexpr float reference_lines = 1080.0f;
	bool enabled = true;
	labrador::Colour ink;
	labrador::Colour paper;
	float size = 0.0f;
	float ink_width = 0.0f;
	float paper_width = 0.0f;
};

// ROAD#18: a chip at the pane edge for each living teammate whose body is
// outside that pane's view, in their team colour with their roster badge and
// a pointer toward them. HUD reference pixels (scaled with the pane as the HUD
// is); fade_in is seconds from leaving the view to full strength, and a
// viewer's Reduce effects shows the chip at full strength at once.
struct TeammateMarkerPresentation
{
	bool enabled = true;
	labrador::Colour ink;
	labrador::Vector2F size;
	float keyline_width = 0.0f;
	float badge_inset = 0.0f;
	float pointer_length = 0.0f;
	float pointer_width = 0.0f;
	float margin = 0.0f;
	float fade_in = 0.0f;
};

// Static paper backing for the live HUD, in HUD reference pixels.
struct HudPaperPresentation
{
	labrador::Colour ink;
	labrador::Colour paper;
	labrador::Colour shade;
	float keyline_width = 0.0f;
	float shadow_offset = 0.0f;
};

// menu_text.hud: the HUD's copy. It is read with the rest of menu_text, so a
// locale reaches it, and Presentation copies it into HudPresentation::labels.
// The identity box's "  /  " separator and line break stay in code.
struct HudLabels
{
	std::wstring team_a;
	std::wstring team_b;
	std::wstring health;
	std::wstring paint;
};

// Gameplay HUD: health, ammo, match timer and player identity. The respawn
// wait has no number: the figure being redrawn at its spawn is the timer.
// Margins, bar dimensions and text positions use viewport fractions. Shadow
// offsets and identity padding use pixel distances scaled with the text.
struct HudPresentation
{
	HudPaperPresentation paper;
	std::string meter_label_font;
	labrador::Colour meter_track_colour;
	float meter_label_gap = 0.0f;
	float reference_height = 1080.0f;
	float right_margin = 0.0f;
	float ammo_top_margin = 0.0f;
	float health_top_margin = 0.0f;
	labrador::Vector2F box_size = { 0.0f, 0.0f };
	float box_fill_border = 0.0f;
	labrador::Colour health_colour = labrador::Colour::green;

	std::string sprite_sheet;
	std::string fill_frame;

	std::string timer_font;
	labrador::Vector2F timer_offset = { 0.0f, 0.0f };
	labrador::Vector2F timer_shadow_offset = { 0.0f, 0.0f };
	labrador::Colour timer_colour = labrador::Colour::gray;
	labrador::Colour timer_shadow_colour = labrador::Colour::black;

	// Reference viewport width for scaling the timer font.
	float timer_reference_width = 1920.0f;
	ClosingClockPresentation closing_clock;
	HudLowPaintPresentation low_paint;
	HudSubMarkPresentation sub_mark;
	CursorMarkerPresentation cursor_marker;
	TeammateMarkerPresentation teammate_marker;

	std::string player_identity_font;
	labrador::Vector2F player_identity_offset = { 0.0f, 0.0f };
	labrador::Vector2F player_identity_shadow_offset = { 0.0f, 0.0f };
	labrador::Colour player_identity_colour = labrador::Colour::white;
	labrador::Colour player_identity_shadow_colour = labrador::Colour::black;
	labrador::Vector2F player_identity_padding = { 0.0f, 0.0f };
	float player_identity_reference_width = 1920.0f;

	// menu_text.hud, copied here so the HUD needs no MenuText.
	HudLabels labels;
};

// overlay.stations: each station's name in world units, its top-left at the
// station's position (a character's top-left) plus offset. The font is taken
// when a level first shows the names; scale, offset and colour on every toggle.
struct StationLabelPresentation
{
	std::string font;
	float scale = 1.0f;
	labrador::Vector2F offset = { 0.0f, 0.0f };
	labrador::Colour colour = labrador::Colour::black;
};

struct DebugOverlayPresentation
{
	std::string font;
	float font_scale = 1.0f;
	float line_spacing = 0.0f;
	labrador::Vector2F position = { 0.0f, 0.0f };
	labrador::Colour colour = labrador::Colour::light_gray;
	labrador::Colour shadow_colour = labrador::Colour::black;
	labrador::Vector2F shadow_offset = { 0.0f, 0.0f };
	float shadow_scale = 1.0f;
	// The values beside the Debug menu's rows.
	labrador::Colour menu_value_colour = labrador::Colour::white;
	StationLabelPresentation station_label;
};

struct MovementBurstPresentation
{
	float duration = 0.0f;
	float spread = 0.0f;
	float lift = 0.0f;
	float particle_size = 0.0f;
};

// Cosmetic world-space movement cues; none of these values affect physics.
struct MovementFeedbackPresentation
{
	bool enabled = true;
	std::string sprite_sheet;
	std::string fill_frame;
	labrador::Colour colour;
	labrador::Colour highlight;
	float pixel_size = 0.0f;
	float landing_min_speed = 0.0f;
	float full_impact_speed = 0.0f;
	float minimum_strength = 0.0f;
	MovementBurstPresentation takeoff;
	MovementBurstPresentation landing;
	MovementBurstPresentation step;
	MovementBurstPresentation skid;
	labrador::Colour keyline;
	float keyline_width = 0.0f;
};

// Local, cosmetic contact accents and the fragments left where a figure pops.
// These never change the player's collision, health, paint or respawn timing.
struct CombatFeedbackPresentation
{
	bool enabled = true;
	std::string sprite_sheet;
	std::string fill_frame;
	labrador::Colour highlight;
	labrador::Colour keyline;
	float hurt_duration = 0.0f;
	float hurt_repeat_delay = 0.0f;
	float hurt_width = 0.0f;
	float hurt_reach = 0.0f;
	float elimination_duration = 0.0f;
	float elimination_spread = 0.0f;
	float elimination_lift = 0.0f;
	float particle_size = 0.0f;
	float keyline_width = 0.0f;
};

// Cosmetic shot/supply responses and the optional local direction/readiness cue.
// Every size is in world units; these never change the firing workflow.
struct WeaponFeedbackPresentation
{
	bool enabled = true;
	std::string sprite_sheet;
	std::string fill_frame;
	labrador::Colour keyline;
	labrador::Colour highlight;
	float muzzle_duration = 0.0f;
	float empty_duration = 0.0f;
	float recovered_duration = 0.0f;
	float keyline_width = 0.0f;
	float status_size = 0.0f;
	float status_offset = 0.0f;
	float aim_marker_distance = 0.0f;
	float aim_marker_size = 0.0f;
	float aim_marker_stroke = 0.0f;
	std::array<labrador::Vector2F, tuned_weapon_count> muzzle_sizes;
	// A keylined tank beside the status slot while the tool is low (POL#38),
	// offset clear of the owner's identity badge. It blinks to
	// `low_paint_dim_alpha`; Reduce effects holds it steady.
	labrador::Vector2F low_paint_size;
	labrador::Vector2F low_paint_offset;
	float low_paint_blink_period = 0.0f;
	float low_paint_dim_alpha = 0.0f;
};

// Detached, short-lived contacts for flying paint stopped by unpainted cover.
// These values author a cosmetic cue, never collision or surface ownership.
struct BlockedShotPresentation
{
	bool enabled = true;
	std::string sprite_sheet;
	std::string fill_frame;
	labrador::Colour highlight;
	labrador::Colour keyline;
	float duration = 0.0f;
	float repeat_delay = 0.0f;
	float width = 0.0f;
	float reach = 0.0f;
	float bead_size = 0.0f;
	float stroke_width = 0.0f;
	float keyline_width = 0.0f;
};

// Tools with a painted lip that can retain a bead while settled.
inline constexpr std::array idle_drip_tools{
    WeaponType::sprayer, WeaponType::sniper, WeaponType::bucket, WeaponType::umbrella };

// Residual tool paint, entirely separate from projectiles and scoring.
struct IdleDripPresentation
{
	bool enabled = true;
	std::string sprite_sheet;
	std::string fill_frame;
	labrador::Colour keyline;
	float interval_min = 0.0f;
	float interval_max = 0.0f;
	float grow_time = 0.0f;
	float stretch_time = 0.0f;
	float lifetime = 0.0f;
	float gravity = 0.0f;
	float size = 0.0f;
	float stretch = 0.0f;
	float nozzle_inset = 0.0f;
	float nozzle_underside = 0.0f;
	float keyline_width = 0.0f;
};

struct FigureGripPresentation
{
	// World-space offsets from the weapon's actual draw pivot before rotation.
	labrador::Vector2F rear;
	labrador::Vector2F front;
};

// Seconds and distances for the held tools' mechanisms. They select authored
// poses without moving the simulation pivot, muzzle, aim or collision shapes.
struct ToolMotionStyle
{
	float shot_recovery = 0.0f;
	float valve_time = 0.0f;
};

struct ToolMotionPresentation
{
	bool enabled = true;
	std::array<ToolMotionStyle, tuned_weapon_count> tools;
	float shot_pose_split = 0.0f;
	float roller_travel_per_turn = 0.0f;
	float roller_lift_time = 0.0f;
	float roller_settle_time = 0.0f;
	float hose_travel_per_sway = 0.0f;
	float hose_settle_time = 0.0f;
	float bucket_travel_per_swing = 0.0f;
	float bucket_settle_time = 0.0f;
	std::string mist_sheet;
	std::string mist_frame;
	float mist_tail_duration = 0.0f;
	float mist_tail_distance = 0.0f;
	labrador::Vector2F mist_tail_size;
	float mist_tail_opacity = 0.0f;
};

// Optional, cosmetic character motion. Distances are authored source texels;
// its foot baseline and the tool's simulation attachments never move.
struct QuietCharacterPresentation
{
	bool enabled = false;
	float settle_time = 0.0f;
	float breath_period = 0.0f;
	float breath_height = 0.0f;
	float shift_period = 0.0f;
	float shift_distance = 0.0f;
	float blink_min_interval = 0.0f;
	float blink_max_interval = 0.0f;
	float blink_duration = 0.0f;
	float lean_distance = 0.0f;
	float lean_acceleration = 0.0f;
	float lean_settle_time = 0.0f;
	std::array<labrador::RectangleF, 2> eyes;
	float eyelid_height = 0.0f;
	labrador::Colour face_colour;
};

// One change a slip makes to the respawn strokes, by index into
// RespawnRedrawPresentation::strokes: a stroke drawn along other points, a
// stroke not drawn at all, or a new stroke drawn straight after one.
struct FigureSlipStroke
{
	enum class Edit { replace, remove, insert_after };
	Edit edit = Edit::replace;
	size_t stroke = 0;
	// insert_after only; a replaced stroke keeps its part.
	std::string part;
	std::vector<labrador::Vector2F> points;
};

// One face or head-outline slip a person can make and keep
// (docs/drawing-mistakes-research.md, section 9, decision 8). Its cells live
// in game/art/painter/slips.json, which build-painter-art.ps1 bakes.
struct FigureSlip
{
	std::string id;
	std::vector<FigureSlipStroke> strokes;
};

// The slips the person drawing a match made: none (the house figure), one, or
// two that are not exclusive, chosen by FigurePerson from the match's hand.
struct FigureSlipsPresentation
{
	// The person's bands are frames <band_frame>.<person>.<strip>.<frame> on
	// the figure's sheet: <person> is one id, or two joined by '+' in list
	// order, and every locomotion strip draws the idle strip's band.
	std::string band_frame;
	// Canvas texels a person's band replaces, the same span facing either way.
	labrador::RectangleF band;
	// The chance a match's person slips at all, then the chance a slipping
	// person makes two slips rather than one.
	float slip_chance = 0.0f;
	float two_slip_chance = 0.0f;
	std::vector<FigureSlip> list;
	// Index pairs into `list`, smaller first, never drawn together.
	std::vector<std::array<size_t, 2>> exclusive;

	bool is_exclusive(size_t first, size_t second) const
	{
		const std::array<size_t, 2> pair{ std::min(first, second), std::max(first, second) };
		return std::find(this->exclusive.begin(), this->exclusive.end(), pair) != this->exclusive.end();
	}
};

// Figure details in the painter's authored canvas. Grips belong to the tool,
// while shoulders follow the posed figure canvas.
struct FigurePresentation
{
	std::string sprite_sheet;
	// Arms drawn over the body, as neutral and team-paint pairs: rest_arms
	// while no tool is held, sleeves (the same shoulders) while one is.
	std::string rest_arms_frame;
	std::string rest_arms_paint_frame;
	std::string sleeves_frame;
	std::string sleeves_paint_frame;
	labrador::Vector2F canvas_size;
	// Canvas texels either side of the hitbox: the brim and hands overhang it.
	float body_inset = 0.0f;
	labrador::Vector2F rear_shoulder;
	labrador::Vector2F front_shoulder;
	float arm_width = 0.0f;
	float elbow_drop = 0.0f;
	float hand_size = 0.0f;
	float hand_edge = 0.0f;
	labrador::Colour arm_colour;
	labrador::Colour hand_colour;
	std::array<FigureGripPresentation, tuned_weapon_count> grips;
	QuietCharacterPresentation quiet;
	FigureSlipsPresentation slips;

	// Canvas texels the hitbox spans.
	float body_width() const { return canvas_size.x - body_inset * 2.0f; }

	// The whole canvas around a figure's hitbox rectangle, overhang included.
	labrador::RectangleF canvas_rectangle(const labrador::RectangleF& body) const
	{
		const float overhang = body_inset * body.width / this->body_width();
		return { body.x - overhang, body.y, body.width + overhang * 2.0f, body.height };
	}
};

// One stroke of a figure as the person drew it: the path of the pen's
// top-left corner, in texels of the right-facing idle frame. The pen draws
// only horizontal and vertical lines, as the original art does.
struct RespawnStroke
{
	std::string part;
	std::vector<labrador::Vector2F> points;
};

// The undo history redrawing a splatted figure at its spawn, fast-forward,
// over the respawn wait (docs/backstory.md, "Respawn"). The wait itself is
// tuning.player.respawn_delay; these only divide it up, and nothing here
// affects the simulation.
struct RespawnRedrawPresentation
{
	std::string sprite_sheet;
	std::string pen_frame;
	labrador::Colour pen_colour;
	// The texels of the frame the strokes trace, stretched over the player.
	labrador::Vector2F canvas_size;
	float pen_width = 0.0f;
	// Fractions of the wait: empty after the pop until draw_from, the outline
	// drawn by draw_from..fill_at, then the filled figure until it respawns.
	float draw_from = 0.0f;
	float fill_at = 1.0f;
	// Seconds the dead player's camera stays where they fell before it cuts
	// to the spawn to watch the redraw.
	float camera_hold = 0.0f;
	std::vector<RespawnStroke> strokes;
};

// Static physical monitor artwork. Rectangles are fractions of the screen;
// pen, corner and shadow widths are fractions of its height.
struct MonitorArtPresentation
{
	labrador::Colour ink;
	labrador::Colour highlight;
	labrador::Colour power_light;
	float pen_width = 0.0f;
	float corner_step = 0.0f;
	float shadow_width = 0.0f;
	labrador::RectangleF vent_area;
	int vent_count = 0;
	labrador::RectangleF power_button;
	labrador::RectangleF power_indicator;
};

// Low-value, anonymous rear silhouette. Widths use the person's seated height.
struct SilhouetteArtPresentation
{
	labrador::Colour ink;
	labrador::Colour rim;
	labrador::Colour shade;
	float pen_width = 0.0f;
	float shade_width = 0.0f;
};

// Coarse-cell pointer; offsets and click reach use its authored height.
struct CursorArtPresentation
{
	labrador::Colour ink;
	labrador::Colour fill;
	labrador::Colour shade;
	labrador::Colour shadow;
	float shadow_offset = 0.0f;
	float click_duration = 0.0f;
	float click_reach = 0.0f;
};

// Coverage cards shown only after the person's reveal click. Measurements are
// fractions of each card's height, so the complete drawing fits its bounds.
struct RevealArtPresentation
{
	labrador::Colour ink;
	labrador::Colour paper;
	labrador::Colour shade;
	float keyline_width = 0.0f;
	float padding = 0.0f;
	float shadow_offset = 0.0f;
	float tick_length = 0.0f;
	float beat_duration = 0.0f;
};

// The monitor the picture is on, the person at it and the cursor they use:
// the opening's look (docs/backstory.md, "Opening"). Rectangles are fractions
// of the screen, sizes fractions of its height, colours are drawn as is.
struct CrtTrialPresentation
{
    float scanline_count = 0.0f;
    float scanline_strength = 0.0f;
    float mask_strength = 0.0f;
    float vignette = 0.0f;
    float brightness = 1.0f;
};

struct OpeningPresentation
{
	std::string sprite_sheet;
	std::string fill_frame;
	// Each match picks one; each is a different person's computer.
	std::vector<labrador::Colour> bezel_shades;
	labrador::Colour bezel_shadow;
	MonitorArtPresentation monitor_art;
	CrtTrialPresentation crt_trial;
	labrador::RectangleF glass;
	labrador::Colour glass_colour;
	// Behind the picture, where it does not fill the glass.
	labrador::Colour program_colour;
	// What the glass shows once the program is closed without saving.
	labrador::Colour desktop_colour;
	// The level kit's swatches along the bottom of the glass, followed by one
	// empty slot. Hues come from atlas texels, shared with the terrain.
	// Its height is a fraction of the glass's.
	float palette_height = 0.0f;
	std::string palette_sheet;
	std::vector<std::string> palette_frames;
	labrador::Colour slot_outline;
	std::vector<labrador::Colour> sticky_notes;
	std::vector<labrador::Colour> stickers;
	labrador::Colour scribble;
	labrador::Colour coffee;
	labrador::Colour crack;
	labrador::Colour silhouette;
	SilhouetteArtPresentation silhouette_art;
	CursorArtPresentation cursor_art;
	RevealArtPresentation reveal_art;
	// From the bottom of the screen to the top of the head, seated.
	float adult_height = 0.0f;
	float child_height = 0.0f;
	float cursor_size = 0.0f;
	// How strongly a preview shows its colour over the picture, 0..1.
	float preview_strength = 0.0f;
	// The figures before they are coloured.
	labrador::Colour figure_grey;
	// The coverage the reveal shows, each half's number in its colour.
	std::string percent_font;
	float percent_height = 0.0f;
	// The figures' acting: what an eye is painted out with, the sweat, and how
	// far a winner hops, a cheat shakes and a loser slumps, as fractions of a
	// figure's height (the shake of its width).
	labrador::Colour face;
	labrador::Colour sweat;
	float hop = 0.0f;
	float shake = 0.0f;
	float slump = 0.0f;
};

// Presentation settings parsed once at startup.
struct NamedTeamColour
{
	std::string name;
	labrador::Colour colour = labrador::Colour::gray;
};

struct TeamPaletteEntry
{
	std::string key;
	std::wstring label;
	TeamColour colours;
	// False keeps a pair out of the Random draw; it stays a fixed Options
	// choice (REV#14).
	bool in_random = true;
};

// Fixed preference keys remain save-compatible. Extra authored entries join
// Random without adding an enum or a fixed Options choice, unless they say
// in_random false; a pair with in_random false must be a fixed Options choice.
struct TeamPalettePresentation
{
	std::vector<NamedTeamColour> colours;
	std::vector<TeamPaletteEntry> pairs;

	const TeamPaletteEntry& fixed_pair(TeamColourPair pair) const;
	// The pair at `draw` wrapped over every pair; the Random draw redraws when
	// it lands on one whose in_random is false (REV#14).
	const TeamPaletteEntry& random_pair(size_t draw) const;
};

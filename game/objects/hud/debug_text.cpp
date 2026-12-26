#include "game/pch.h"
#include "game/objects/hud/debug_text.h"
#include "game/objects/player/player.h"
#include "game/objects/terrain/crude_drawing.h"
#include "engine/render/text_encoding.h"
#include <cmath>
#include <cstdio>

using namespace labrador;

DebugText::DebugText(RenderResources* render_resources,
    const ResolutionManager* resolution_manager,
    const DebugOverlayPresentation* look) :
    resolution_manager_(resolution_manager),
    look_(look),
    font_(render_resources->resolve_sprite_font(look->font))
{

}


std::wstring DebugText::frame_rate_text(double frame_ms)
{
    if (!(frame_ms > 0.0) || !std::isfinite(frame_ms)) { return L"render fps: n/a"; }
    const double fps = 1000.0 / frame_ms;
    if (!std::isfinite(fps)) { return L"render fps: n/a"; }
    char text[64]{};
    const int size = std::snprintf(text, sizeof(text), "render fps: %.1f", fps);
    return size > 0 && size < static_cast<int>(sizeof(text)) ? widen(text) : L"render fps: n/a";
}

void DebugText::draw_debug_info(DrawList& draw_list,
    const Player* player, int num_projectiles, float simulation_dt, double frame_ms) const
{
    const DebugOverlayPresentation& look = *this->look_;

    const PlayerInputData& input = player->input();

    RectangleF rect = player->rectangle();
    Vector2F center = player->center();
    Vector2F vel = player->velocity();
    Camera camera = player->camera();
    Vector2F resolution = this->resolution_manager_->resolution_vec();
    const Viewport& viewport = draw_list.viewport();
    float x_movement = player->input_x_movement();
    Vector2F shoot_direction = player->
        input_shoot_direction();
    float shoot_angle = input.shoot_angle;
    Vector2F left_stick = input.left_analog_stick;
    Vector2F right_stick = input.right_analog_stick;
    bool primary_shooting = player->
        input_primary_shoot();
    bool jump_pressed = player->
		input_jump_pressed();
    bool jump_held = player->
        input_jump_held();
    PlayerState state = player->state();

    constexpr float line_count = 19.0f;
    const float stack_height = line_count * look.line_spacing;
    const float available_height = static_cast<float>(viewport.height) - look.position.y;
    const float fit = (stack_height > 0.0f && available_height > 0.0f &&
        stack_height > available_height) ? (available_height / stack_height) : 1.0f;
    const float font_scale = look.font_scale * fit;
    const float shadow_scale = look.shadow_scale * fit;
    const Vector2F shadow_offset = look.shadow_offset * fit;
    const float line_spacing = look.line_spacing * fit;
    const Colour shadow_colour = CrudeDrawing::premultiplied(look.shadow_colour);
    const Colour text_colour = CrudeDrawing::premultiplied(look.colour);
    Vector2F text_pos = look.position;

    // Draw in pane-local coordinates; the camera is displayed as data, not applied as a transform.
    draw_list.set_filter(TextureFilter::linear);
    auto emit_line = [&](const std::wstring& text)
    {
        draw_list.draw_text(this->font_, text, text_pos + shadow_offset,
            shadow_colour, shadow_scale, 0.0f, Vector2F::zero, 0.0f);
        draw_list.draw_text(this->font_, text, text_pos,
            text_colour, font_scale, 0.0f, Vector2F::zero, 0.0f);
        text_pos.y += line_spacing;
    };

    std::wstring line;
    line.reserve(80);
    line = L"rect: "; line += std::to_wstring(rect.x); line += L", "; line += std::to_wstring(rect.y);
    line += L", "; line += std::to_wstring(rect.width); line += L", "; line += std::to_wstring(rect.height);
    emit_line(line);
    line = L"center: "; line += std::to_wstring(center.x); line += L", "; line += std::to_wstring(center.y);
    emit_line(line);
    line = L"vel: "; line += std::to_wstring(vel.x); line += L", "; line += std::to_wstring(vel.y);
    emit_line(line);
    line = L"camera: "; line += std::to_wstring(camera.translation.x); line += L", ";
    line += std::to_wstring(camera.translation.y); line += L", "; line += std::to_wstring(camera.scale);
    emit_line(line);
    line = L"resolution: "; line += std::to_wstring(resolution.x); line += L", "; line += std::to_wstring(resolution.y);
    emit_line(line);
    line = L"viewport: "; line += std::to_wstring(viewport.x); line += L", "; line += std::to_wstring(viewport.y);
    line += L", "; line += std::to_wstring(viewport.width); line += L", "; line += std::to_wstring(viewport.height);
    emit_line(line);
    line = L"x-input: "; line += std::to_wstring(x_movement); emit_line(line);
    line = L"shoot-direction: "; line += std::to_wstring(shoot_direction.x);
    line += L", "; line += std::to_wstring(shoot_direction.y); emit_line(line);
    line = L"shoot-angle: "; line += std::to_wstring(shoot_angle); emit_line(line);
    line = L"left-stick: "; line += std::to_wstring(left_stick.x);
    line += L", "; line += std::to_wstring(left_stick.y); emit_line(line);
    line = L"right-stick: "; line += std::to_wstring(right_stick.x);
    line += L", "; line += std::to_wstring(right_stick.y); emit_line(line);
    emit_line(primary_shooting ? L"primary-shooting: true" : L"primary-shooting: false");
    line = L"sim dt: "; line += std::to_wstring(simulation_dt); emit_line(line);
    emit_line(this->frame_rate_text(frame_ms));
    line = L"proj_count: "; line += std::to_wstring(num_projectiles); emit_line(line);
    line = L"jump_pressed: "; line += std::to_wstring(jump_pressed); emit_line(line);
    line = L"jump_held: "; line += std::to_wstring(jump_held); emit_line(line);
    line = L"move_state: "; line += widen(player->player_move_state_string()); emit_line(line);
    emit_line(state == PlayerState::alive ? L"state: alive" : L"state: dead");

    draw_list.set_filter(TextureFilter::point);
}

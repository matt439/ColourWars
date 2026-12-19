// Included inside painter_visual.cpp's private namespace directly above
// results_text_checks.h. Independent reference geometry for PR #105's
// ResultsAccentArtwork (header stripe + drips, team swatch chips, plate
// ribbons, and winner banner pill) so Results text/percentage leaf probes
// compare against the intended coloured Results card.

RectangleF results_winner_bounds_reference(RenderResources* resources,
    const Presentation& snapshot, const LevelEndInfo& end_info)
{
    const auto& style = snapshot.menu();
    const auto& look = snapshot.results_menu();
    const auto& results_text = snapshot.menu_text().results;
    std::wstring label;
    if (!end_info.team_a_played || !end_info.team_b_played)
    {
        wchar_t buffer[32]{};
        std::swprintf(buffer, sizeof(buffer) / sizeof(buffer[0]), L"%.1f%%",
            static_cast<double>(end_info.coverage_ratio() * 100.0f));
        label = results_text.solo_coverage_line(buffer);
    }
    else
    {
        const PlayerTeam winner = end_info.winning_team();
        label = winner == PlayerTeam::a ? results_text.competitive_team_a_wins :
            winner == PlayerTeam::b ? results_text.competitive_team_b_wins :
            results_text.competitive_draw;
    }
    colourwars::UiTextDropShadow winner("independent-accent-winner", label, style.item_font,
        Vector2F::zero, resources, look.art.ink, Colour(), Vector2F::zero);
    winner.set_position({ (menu_consts::design_resolution.x - winner.bounds().width) / 2.0f, look.winner_y });
    return winner.bounds();
}

void draw_results_accents_reference(DrawList& list, RenderResources* resources,
    const MenuStyle& style, const MenuPaperArtPresentation& art,
    const RectangleF& card_box, const LevelEndInfo& end_info, bool details_shown,
    const RectangleF& mark_a = {}, const RectangleF& mark_b = {},
    const RectangleF& plate_a = {}, const RectangleF& plate_b = {},
    const RectangleF& winner_bounds = {})
{
    const SpriteSheet* sheet = resources->sprite_sheet(
        resources->resolve_sprite_sheet(style.sprite_sheet));
    const SpriteSheet::frame_handle px = sheet->resolve_sprite_frame(style.fill_frame);
    const auto fill = [&](const RectangleF& rect, const Colour& colour)
    {
        if (!(rect.width > 0.0f && rect.height > 0.0f)) { return; }
        sheet->draw(list, px, rect, CrudeDrawing::premultiplied(colour));
    };
    const float pen = art.keyline_width;
    const float shadow = art.shadow_offset;
    const Colour ink = art.ink;
    const Colour paper = art.paper;
    const Colour col_a = end_info.team_colours.team_a;
    const Colour col_b = end_info.team_colours.team_b;
    const PlayerTeam winner = end_info.winning_team();

    // 1. Header stripe + drips along the top of the card.
    const RectangleF face(card_box.x, card_box.y,
        card_box.width - shadow, card_box.height - shadow);
    const float stripe_x = face.x + pen;
    const float stripe_y = face.y + pen;
    const float stripe_w = face.width - pen * 2.0f;
    const float stripe_h = 20.0f;
    const auto draw_header_band = [&](float x, float w, const Colour& col)
    {
        fill(RectangleF(x, stripe_y, w, stripe_h), col);
        const Colour shine(col.r + (1.0f - col.r) * 0.4f,
            col.g + (1.0f - col.g) * 0.4f, col.b + (1.0f - col.b) * 0.4f, 1.0f);
        fill(RectangleF(x + 8.0f, stripe_y + 3.0f, std::max(0.0f, w - 16.0f), 3.0f), shine);
    };
    if (winner == PlayerTeam::a)
    {
        draw_header_band(stripe_x, stripe_w, col_a);
    }
    else if (winner == PlayerTeam::b)
    {
        draw_header_band(stripe_x, stripe_w, col_b);
    }
    else
    {
        draw_header_band(stripe_x, stripe_w * 0.5f, col_a);
        draw_header_band(stripe_x + stripe_w * 0.5f, stripe_w * 0.5f, col_b);
        fill(RectangleF(stripe_x + stripe_w * 0.5f - pen * 0.5f, stripe_y, pen, stripe_h), ink);
    }
    fill(RectangleF(stripe_x, stripe_y + stripe_h, stripe_w, pen), ink);

    struct HeaderDrip { float frac; float w; float len; bool right_half; };
    constexpr std::array<HeaderDrip, 8> drips{ {
        { 0.04f, 12.0f, 30.0f, false }, { 0.08f, 9.0f, 18.0f, false },
        { 0.14f, 13.0f, 38.0f, false }, { 0.20f, 9.0f, 20.0f, false },
        { 0.80f, 10.0f, 22.0f, true },  { 0.86f, 13.0f, 40.0f, true },
        { 0.92f, 9.0f, 19.0f, true },   { 0.96f, 11.0f, 28.0f, true },
    } };
    for (const HeaderDrip& d : drips)
    {
        const Colour col = winner == PlayerTeam::a ? col_a :
            winner == PlayerTeam::b ? col_b : (d.right_half ? col_b : col_a);
        const float cx = stripe_x + stripe_w * d.frac;
        const float top = stripe_y + stripe_h;
        const float stem_w = std::max(5.0f, d.w - 2.0f);
        const float bulb_h = d.w;
        const float bulb_top = top + d.len - bulb_h;
        fill(RectangleF(cx - stem_w * 0.5f - 2.0f, top, stem_w + 4.0f, d.len - bulb_h + 4.0f), ink);
        fill(RectangleF(cx - d.w * 0.5f - 2.0f, bulb_top + 2.0f, d.w + 4.0f, bulb_h - 2.0f), ink);
        fill(RectangleF(cx - d.w * 0.5f, bulb_top, d.w, bulb_h + 2.0f), ink);
        fill(RectangleF(cx - stem_w * 0.5f, top - 3.0f, stem_w, d.len - bulb_h + 5.0f), col);
        fill(RectangleF(cx - d.w * 0.5f, bulb_top + 2.0f, d.w, bulb_h - 2.0f), col);
        fill(RectangleF(cx - d.w * 0.5f + 2.0f, bulb_top, std::max(2.0f, d.w - 4.0f), bulb_h), col);
    }

    // 2. Team swatch chips framing A and B labels.
    const auto draw_team_chip = [&](const RectangleF& label_bounds, const Colour& col)
    {
        if (!(label_bounds.width > 0.0f && label_bounds.height > 0.0f)) { return; }
        const float side = std::max({ label_bounds.width, label_bounds.height, 44.0f }) + 20.0f;
        const Vector2F center = label_bounds.center();
        const RectangleF outer(center.x - side * 0.5f, center.y - side * 0.5f, side, side);
        fill(RectangleF(outer.x + 4.0f, outer.y + 4.0f, outer.width, outer.height), art.shade);
        fill(outer, ink);
        RectangleF band = outer;
        band.inflate(-pen);
        fill(band, col);
        RectangleF inner = band;
        inner.inflate(-6.0f);
        fill(inner, ink);
        inner.inflate(-2.0f);
        fill(inner, paper);
    };
    if (end_info.team_a_played) { draw_team_chip(mark_a, col_a); }
    if (end_info.team_b_played) { draw_team_chip(mark_b, col_b); }

    if (!details_shown) { return; }

    // 3. Plate ribbons and winner banner pill.
    const auto draw_plate_ribbon = [&](const RectangleF& plate, const Colour& col)
    {
        if (!(plate.width > 0.0f && plate.height > 0.0f)) { return; }
        const float rx = plate.x + pen * 2.5f;
        const float rw = std::max(0.0f, plate.width - shadow - pen * 5.0f);
        const float ry = plate.y + plate.height - shadow - pen - 11.0f;
        fill(RectangleF(rx, ry - 2.0f, rw, 2.0f), ink);
        fill(RectangleF(rx, ry, rw, 6.0f), col);
    };
    if (end_info.team_a_played) { draw_plate_ribbon(plate_a, col_a); }
    if (end_info.team_b_played) { draw_plate_ribbon(plate_b, col_b); }

    if (winner_bounds.width > 0.0f && winner_bounds.height > 0.0f)
    {
        RectangleF pill = winner_bounds;
        pill.inflate(Vector2F(36.0f, 12.0f));
        const Colour solo_col = end_info.team_a_played ? col_a : col_b;
        const Colour left_tab = winner == PlayerTeam::a ? col_a :
            winner == PlayerTeam::b ? col_b :
            (end_info.one_team_only() ? solo_col : col_a);
        const Colour right_tab = winner == PlayerTeam::a ? col_a :
            winner == PlayerTeam::b ? col_b :
            (end_info.one_team_only() ? solo_col : col_b);
        fill(RectangleF(pill.x + 5.0f, pill.y + 5.0f, pill.width, pill.height), art.shade);
        fill(pill, ink);
        RectangleF inside = pill;
        inside.inflate(-pen);
        fill(inside, paper);
        const float tab_w = 14.0f;
        fill(RectangleF(inside.x, inside.y, tab_w, inside.height), left_tab);
        fill(RectangleF(inside.x + tab_w, inside.y, 3.0f, inside.height), ink);
        fill(RectangleF(inside.right() - tab_w, inside.y, tab_w, inside.height), right_tab);
        fill(RectangleF(inside.right() - tab_w - 3.0f, inside.y, 3.0f, inside.height), ink);
    }
}

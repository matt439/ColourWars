#include "game/pch.h"
#include "game/states/main_menu/main_menu.h"
#include "game/match/series_stage_rule.h"
#include "game/objects/terrain/crude_drawing.h"
#include "game/carried/ui_text_drop_shadow.h"
#include "game/states/player_label.h"
#include "game/states/main_menu/loadout_choice.h"

using namespace labrador;

#pragma region MainMenuWeaponSelect

MainMenuWeaponSelect::MainMenuWeaponSelect(MenuContext* context,
	std::optional<Session> between_rounds, bool replay) :
	RosterSetupPage(context, std::move(between_rounds), replay)
{

}

void MainMenuWeaponSelect::update_page(float /*dt*/)
{
	std::vector<ProcessedMenuInput> inputs =
		this->input()->player_inputs(*this->level_settings());
	if (this->wait_for_players(inputs))
	{
		return;
	}
	this->route_host_setup_input(inputs, this->host_row_);
	if (this->host_cursor_)
	{
		this->place_host_cursor(*this->host_cursor_, *this->player_widgets_[this->host_row_]->player);
	}
	const int player_count = this->player_count();
	const int num_inputs = static_cast<int>(inputs.size());
	// Each player may cancel independently, but leaving is a separate press
	// after the page has shown that every player is unconfirmed.
	const bool can_leave = this->all_players_unconfirmed();

	for (int i = 0; i < num_inputs && i < player_count; i++)
	{
		LoadoutChoice& loadout = this->select_states_[i].loadout;
		if (inputs[i].action == MenuInputAction::back)
		{
			if (can_leave)
			{
				this->play_wave(this->cancel_sound_);
				if (this->between_rounds())
				{
					this->return_to_round_menu();
				}
				else if (this->player_count() == 1)
				{
					this->go_to(MainMenuScreen::mode_select);
				}
				else
				{
					this->go_to(MainMenuScreen::team_select);
				}
				return;
			}
			// Ready steps back to the sub, the sub back to the tool.
			const bool was_ready = loadout.step() == LoadoutChoice::Step::ready;
			if (loadout.back())
			{
				if (was_ready)
				{
					this->play_wave(this->unready_sound_, this->look().unready_sound.volume);
				}
				else
				{
					this->play_wave(this->cancel_sound_);
				}
				this->player_widgets_[i]->motion.press();
			}
			// Continue so other players can act in the same frame.
		}
		else if (inputs[i].action == MenuInputAction::proceed)
		{
			if (loadout.proceed())
			{
				this->play_wave(this->confirm_sound_);
				this->player_widgets_[i]->motion.press();
			}
		}
		else if (inputs[i].action == MenuInputAction::shuffle)
		{
			// Weapon Select has no shuffle; the same button changes the handicap.
			if (loadout.step() != LoadoutChoice::Step::ready)
			{
				this->play_wave(this->direction_sound_);
				this->cycle_handicap(i);
			}
		}
		else if (loadout.step() != LoadoutChoice::Step::ready &&
			(inputs[i].direction == labrador::Direction::left ||
				inputs[i].direction == labrador::Direction::right))
		{
			this->play_wave(this->direction_sound_);
			if (loadout.cycle(inputs[i].direction))
			{
				// The icon is reused for every tool, so its enum is the
				// selection identity; the sub line moves with it too.
				this->player_widgets_[i]->motion.selection_changed();
			}
		}
	}
	if (this->all_players_confirmed())
	{
		this->set_level_settings();
		this->go_to(MainMenuRoute::re_pick(MainMenuScreen::stage_select, this->between_rounds(),
			this->between_rounds() ? series_stage_picker(*this->level_settings(), *this->between_rounds()) :
				PlayerTeam::none,
			this->round_replay()));
		return;
	}
	this->update_weapon_select_visuals();
}
void MainMenuWeaponSelect::set_level_settings() const
{
	for (int i = 0; i < this->player_count(); i++)
	{
		const LoadoutChoice& loadout = this->select_states_[i].loadout;
		const WeaponType tool = loadout.tool();
		this->level_settings()->set_player_weapon(i,
			tool == WeaponType::random_primary ? random_weapon() : tool);
		// Only a Random sub draws, as only a Random tool does: a concrete
		// loadout commits without moving the seeded sequence.
		this->level_settings()->set_player_sub(i,
			loadout.sub_choice() == LoadoutChoice::random_sub ?
				loadout.resolved_sub(static_cast<unsigned int>(rand())) : loadout.resolved_sub(0));
		this->level_settings()->
			set_player_handicap(i, this->select_states_[i].handicap);
	}
}
WeaponType MainMenuWeaponSelect::random_weapon()
{
	int random = rand() % static_cast<int>(WeaponType::max_prim_wep);
	return static_cast<WeaponType>(random);
}
void MainMenuWeaponSelect::cycle_handicap(int player_index)
{
	SelectState& row = this->select_states_[static_cast<size_t>(player_index)];
	// The row's line shows it from the next visual update.
	row.handicap = (row.handicap + 1) % handicaps::count;
}
std::wstring MainMenuWeaponSelect::handicap_and_sub_line(const SelectState& row) const
{
	return this->text().subs.label(row.loadout.sub_choice(),
		row.loadout.step() == LoadoutChoice::Step::sub, this->text().handicap_label(row.handicap));
}
bool MainMenuWeaponSelect::all_players_confirmed() const
{
	for (int i = 0; i < this->player_count(); i++)
	{
		if (this->select_states_[i].loadout.step() != LoadoutChoice::Step::ready)
		{
			return false;
		}
	}
	return true;
}
bool MainMenuWeaponSelect::all_players_unconfirmed() const
{
	for (int i = 0; i < this->player_count(); i++)
	{
		if (this->select_states_[i].loadout.step() != LoadoutChoice::Step::tool)
		{
			return false;
		}
	}
	return true;
}
void MainMenuWeaponSelect::update_weapon_select_visuals()
{
	this->unconfirm_all_widgets();
	// The frames, name and description follow only the row's weapon, so they
	// are rewritten when it changes. A new row starts at none, which no row
	// can select, so its first write always happens. Colours follow readiness
	// and the live presentation, so they are still set every tick.
	this->displayed_weapons_.resize(static_cast<size_t>(this->player_count()),
		WeaponType::none);
	this->displayed_subs_.resize(static_cast<size_t>(this->player_count()));

	bool geometry_changed = false;
	for (int i = 0; i < this->player_count(); i++)
	{
		const SelectState& row = this->select_states_[i];
		const LoadoutChoice& loadout = row.loadout;
		const WeaponType type = loadout.tool();
		WeaponType& displayed = this->displayed_weapons_[static_cast<size_t>(i)];
		// The Boost and sub line, description and status follow the step
		// and sub. The description shows the sub during that step (ROAD#11).
		DisplayedSub& shown_sub = this->displayed_subs_[static_cast<size_t>(i)];
		const DisplayedSub sub{ loadout.sub_choice(), loadout.step(), row.handicap };
		if (displayed != type)
		{
			const WeaponChoicePresentation& choice =
				this->weapon_select_art_.choice(type);
			this->player_widgets_[i]->weapon_icon->set_sprite_frame(
				choice.frame, choice.paint_frame, choice.supply_strip);
			this->player_widgets_[i]->weapon_name->set_text(choice.name);
			displayed = type;
			shown_sub = DisplayedSub{};
			geometry_changed = true;
		}
		if (shown_sub != sub)
		{
			Widgets& widgets = *this->player_widgets_[i];
			const bool choosing_sub = sub.step == LoadoutChoice::Step::sub;
			widgets.handicap->set_text(this->handicap_and_sub_line(row));
			widgets.weapon_description->set_text(choosing_sub ?
				this->text().subs.descriptions.at(sub.choice) : this->weapon_description(type));
			const std::wstring& status = choosing_sub ? this->setup_text_.choose_sub :
				sub.step == LoadoutChoice::Step::ready ? this->setup_text_.ready : this->setup_text_.choose_tool;
			widgets.status->set_text(status);
			widgets.status->set_position(menu_geometry::weapon_status_position(
				widgets.weapon_description->bounds(), widgets.weapon_name->bounds().y));
			shown_sub = sub;
			geometry_changed = true;
		}

		if (loadout.step() == LoadoutChoice::Step::ready)
		{
			this->player_widgets_[i]->weapon_icon->
				set_colour(this->look().weapon_select.selected);
			this->player_widgets_[i]->weapon_name->
				set_colour(this->paper_art_.focus_ink);
		}
	}
	if (geometry_changed)
	{
		this->check_paper_geometry();
	}
}
void MainMenuWeaponSelect::unconfirm_all_widgets()
{
	for (int i = 0; i < this->player_count(); i++)
	{
		this->player_widgets_[i]->weapon_icon->set_colour(
			this->look().weapon_select.unselected);
		this->player_widgets_[i]->weapon_name->set_colour(
			this->paper_art_.ink);
	}
}
void MainMenuWeaponSelect::init()
{
	this->weapon_select_art_ = this->look().weapon_select_art;
	this->weapon_descriptions_ = this->look().weapon_descriptions;
	this->setup_text_ = this->text().setup;
	const MainMenuPresentation& look = this->look();
	const MenuStyle& style = this->menu_style();
	this->paper_art_ = menu_geometry::setup_art(look);
	this->icon_art_ = this->paper_art_;
	this->icon_art_.keyline_width = style.rule_height;
	const Colour clear_shadow(0.0f, 0.0f, 0.0f, 0.0f);

	this->set_player_prompts(this->level_settings()->bot_count() > 0 ? MenuPrompt::bot_weapon : MenuPrompt::weapon);

	this->set_widget_spacing(this->look().weapon_select.spacing);
	// A random palette is not chosen until the level is built. Keep that
	// preview neutral instead of consuming a different random draw here.
	const TeamColourPair palette = this->save()->team_palette();
	const TeamColour preview_colours = palette == TeamColourPair::random
		? TeamColour(Colour::white, Colour::white)
		: TeamColourTools::team_colours(palette, this->presentation().team_palette());

	this->texture_container_ = std::make_unique<UiContainer>(
		"texture_container");

	this->text_container_ = std::make_unique<UiContainer>(
		"text_container");

	this->background_ = std::make_unique<UiTexture>(
		"background",
		style.sprite_sheet,
		style.fill_frame,
		menu_geometry::design_area(),
		this->render_resources(),
		CrudeDrawing::premultiplied(look.home_background_colour));
	this->paper_ = std::make_unique<MenuPaperArtwork>(
		menu_geometry::footer_paper(look.weapon_box_size, style.footer_y),
		this->render_resources(), &style, &this->paper_art_, &this->focus_);

	this->texture_container_->add_child(this->background_.get());
	this->texture_container_->add_child(this->paper_.get());

	this->heading_ = std::make_unique<colourwars::UiTextDropShadow>(
		"heading",
		this->text().heading(MenuHeading::weapons),
		this->menu_style().heading_font,
		this->calculate_widget_position(0, 0),
		this->render_resources(),
		this->paper_art_.ink,
		clear_shadow,
		this->menu_style().heading_shadow_offset);

	this->text_container_->add_child(this->heading_.get());

	const RectangleF inside = menu_geometry::paper_interior(this->paper_->rectangle(), this->paper_art_);
	float previous_bottom = this->heading_->bounds().bottom();
	for (int i = 0; i < this->player_count(); i++)
	{
		SelectState state;
		state.loadout = LoadoutChoice(this->level_settings()->player_weapon(i),
			this->level_settings()->player_sub(i));
		state.handicap = this->level_settings()->player_handicap(i);
		const WeaponChoicePresentation& choice =
			this->weapon_select_art_.choice(state.loadout.tool());
		this->select_states_.push_back(state);

		auto widgets = std::make_unique<Widgets>(this->menu_style().motion);

		std::string name = "player_" + std::to_string(i + 1);
		const std::wstring plain_label = player_label(*this->level_settings(), i, this->text());
		const std::wstring worn_label = worn_player_label(*this->level_settings(), i, this->text(),
			*this->settings_session());

		widgets->player = std::make_unique<colourwars::UiTextDropShadow>(
			name,
			worn_label,
			this->menu_style().detail_font,
			this->calculate_widget_position(0, i + 2),
			this->render_resources(),
			this->paper_art_.ink,
			clear_shadow);
		widgets->handicap = std::make_unique<colourwars::UiTextDropShadow>(
			name + "_handicap",
			this->handicap_and_sub_line(state),
			this->look().weapon_description_font,
			Vector2F(this->calculate_widget_position(0, i + 2).x, widgets->player->bounds().bottom()),
			this->render_resources(),
			this->paper_art_.ink,
			clear_shadow);
		widgets->badge = std::make_unique<UiPlayerBadge>(name + "_badge",
			UiPlayerBadge::before(widgets->player->bounds(), this->presentation().player_identity()),
			i, &this->presentation().player_identity(), this->render_resources());

		widgets->weapon_icon = std::make_unique<MenuIcon>(
			name + "_wep_icon",
			choice.frame,
			RectangleF(this->calculate_widget_position(2, i + 2), this->look().weapon_select.size),
			this->render_resources(),
			this->look().weapon_select.unselected, &this->menu_style(),
			this->weapon_select_art_.sheet, this->weapon_select_art_.fill_frame,
			&widgets->motion, &this->settings_session()->play_settings(), &this->icon_art_);
		widgets->weapon_icon->set_sprite_frame(
			choice.frame, choice.paint_frame, choice.supply_strip);
		widgets->weapon_icon->set_paint_colour(preview_colours.team_colour(
			this->level_settings()->player_team(i)));
		widgets->motion.observe(widgets->weapon_icon.get());

		widgets->weapon_name = std::make_unique<colourwars::UiTextDropShadow>(
			name + "_wep_name",
			choice.name,
			this->look().weapon_description_font,
			widgets->weapon_icon->rectangle().position() +
				Vector2F(0.0f, this->look().weapon_select.size.y +
					this->menu_style().icon_padding.y + this->menu_style().rule_height),
			this->render_resources(),
			this->paper_art_.ink,
			clear_shadow,
			this->menu_style().detail_shadow_offset);

		widgets->weapon_description = std::make_unique<WrappedTextDropShadow>(
			name + "_wep_desc",
			this->weapon_description(state.loadout.tool()),
			this->look().weapon_description_font,
			widgets->weapon_icon->rectangle().position() +
				Vector2F(this->look().weapon_description_x_offset, 0.0f),
			this->render_resources(),
			this->look().weapon_description_max_width,
			this->look().weapon_description_colour,
			clear_shadow,
			this->look().weapon_description_shadow_offset);

		widgets->status = std::make_unique<UiText>(name + "_status", this->setup_text_.choose_tool,
			look.weapon_description_font, menu_geometry::weapon_status_position(
				widgets->weapon_description->bounds(), widgets->weapon_name->bounds().y),
			this->render_resources(), this->paper_art_.ink);

		// A worn profile's name shows only while the label, handicap line and
		// badge clear the weapon tile, stay inside the paper and fit this row's
		// vertical slot; otherwise fall back to the plain label (REV#35).
		const RectangleF tile = widgets->weapon_icon->artwork_bounds();
		const auto row_bounds = [&]() -> RectangleF
		{
			RectangleF row = RectangleF::union_of(widgets->player->bounds(), widgets->badge->bounds());
			row = RectangleF::union_of(row, widgets->handicap->bounds());
			row = RectangleF::union_of(row, tile);
			row = RectangleF::union_of(row, widgets->weapon_name->bounds());
			row = RectangleF::union_of(row, widgets->weapon_description->bounds());
			row = RectangleF::union_of(row, widgets->status->bounds());
			return row;
		};
		RectangleF row = row_bounds();
		const float next_row_top = (i + 1 < this->player_count())
			? std::min(this->calculate_widget_position(0, i + 3).y,
				this->calculate_widget_position(2, i + 3).y -
					this->menu_style().icon_padding.y - this->menu_style().rule_height)
			: inside.bottom();
		if (worn_label != plain_label &&
			(widgets->player->bounds().right() > tile.x ||
				widgets->handicap->bounds().right() > tile.x ||
				!menu_geometry::fits(widgets->player->bounds(), inside) ||
				!menu_geometry::fits(widgets->handicap->bounds(), inside) ||
				!menu_geometry::fits(widgets->badge->bounds(), inside) ||
				row.y < previous_bottom ||
				row.bottom() > next_row_top))
		{
			widgets->player->set_text(plain_label);
			widgets->handicap->set_position(Vector2F(
				this->calculate_widget_position(0, i + 2).x, widgets->player->bounds().bottom()));
			widgets->badge = std::make_unique<UiPlayerBadge>(name + "_badge",
				UiPlayerBadge::before(widgets->player->bounds(), this->presentation().player_identity()),
				i, &this->presentation().player_identity(), this->render_resources());
			row = row_bounds();
		}
		previous_bottom = row.bottom();

		this->texture_container_->add_child(widgets->weapon_icon.get());
		this->texture_container_->add_child(widgets->badge.get());
		this->text_container_->add_child(widgets->weapon_name.get());
		this->text_container_->add_child(widgets->player.get());
		this->text_container_->add_child(widgets->handicap.get());
		this->text_container_->add_child(widgets->weapon_description.get());
		this->text_container_->add_child(widgets->status.get());

		this->register_selection_motion(&widgets->motion);
		this->player_widgets_.push_back(std::move(widgets));
	}
	if (this->level_settings()->bot_count() > 0)
	{
		this->host_cursor_ = this->make_host_cursor();
		this->place_host_cursor(*this->host_cursor_, *this->player_widgets_[this->host_row_]->player);
		this->texture_container_->add_child(this->host_cursor_.get());
	}
	this->update_weapon_select_visuals();
}
const std::wstring& MainMenuWeaponSelect::weapon_description(WeaponType type) const
{
	const size_t index = static_cast<size_t>(type);
	return this->weapon_descriptions_.at(index);
}

void MainMenuWeaponSelect::check_paper_geometry() const
{
	const RectangleF panel = this->paper_->rectangle();
	const RectangleF inside = menu_geometry::paper_interior(panel, this->paper_art_);
	const auto check = [&](const RectangleF& bounds, const char* role)
	{
		if (!menu_geometry::fits(bounds, inside))
		{
			throw std::runtime_error(std::string("main_menu.weapon_box_size: Weapon Select ") + role +
				" must fit the paper including its retained text, badge and tile bounds.");
		}
	};
	check(this->heading_->bounds(), "heading");
	float previous_bottom = this->heading_->bounds().bottom();
	for (const auto& widgets : this->player_widgets_)
	{
		const RectangleF tile = widgets->weapon_icon->artwork_bounds();
		check(widgets->player->bounds(), "player label");
		check(widgets->handicap->bounds(), "handicap");
		check(widgets->badge->bounds(), "player badge");
		check(tile, "weapon tile");
		check(widgets->weapon_name->bounds(), "weapon name");
		check(widgets->weapon_description->bounds(), "weapon description");
		check(widgets->status->bounds(), "loadout status");

		const float inset_limit = std::max(0.0f,
			std::min(this->menu_style().icon_padding.x, this->menu_style().icon_padding.y));
		if (std::min(tile.width, tile.height) - inset_limit * 2.0f <=
			this->icon_art_.keyline_width * 6.0f + this->icon_art_.shadow_offset)
		{
			throw std::runtime_error("main_menu.weapon_select.size: Weapon Select tiles must leave positive paper faces within their motion envelope.");
		}
		RectangleF row = RectangleF::union_of(widgets->player->bounds(), widgets->badge->bounds());
		row = RectangleF::union_of(row, widgets->handicap->bounds());
		row = RectangleF::union_of(row, tile);
		row = RectangleF::union_of(row, widgets->weapon_name->bounds());
		row = RectangleF::union_of(row, widgets->weapon_description->bounds());
		row = RectangleF::union_of(row, widgets->status->bounds());
		if (row.y < previous_bottom)
		{
			throw std::runtime_error("main_menu.weapon_select.spacing: Weapon Select rows must follow the heading without overlap.");
		}
		if (widgets->player->bounds().right() > tile.x || widgets->handicap->bounds().right() > tile.x ||
			widgets->weapon_name->bounds().right() > widgets->weapon_description->bounds().x)
		{
			throw std::runtime_error("main_menu.weapon_select.spacing: Weapon Select labels, tiles and descriptions must retain separate columns.");
		}
		previous_bottom = row.bottom();
	}
}

#pragma endregion MainMenuWeaponSelect

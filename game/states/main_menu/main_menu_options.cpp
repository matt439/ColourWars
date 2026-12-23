#include "game/pch.h"
#include "game/states/settings/controls_settings_menu.h"
#include "game/states/settings/graphics_settings_menu.h"
#include "game/states/settings/display_confirmation.h"
#include "game/states/main_menu/main_menu.h"
#include "game/states/menu_cycle.h"
#include "game/directory_consts.h"
#include "game/input/input_slots.h"
#include "game/objects/terrain/crude_drawing.h"
#include "engine/core/file_path.h"
#include "engine/render/renderer.h"

#include <shellapi.h>
#include <filesystem>
#include <stdexcept>

using namespace labrador;

#pragma region MainMenuOptions

MainMenuOptions::MainMenuOptions(MenuContext* context, std::optional<int> pausing_slot) :
	MainMenuPage(context), pausing_slot_(pausing_slot),
	options_art_(menu_geometry::setup_art(context->data()->presentation()->main_menu()))
{
	if (pausing_slot && (*pausing_slot < 0 || *pausing_slot >= input_slots::count ||
		this->level_settings()->player_index_for_slot(*pausing_slot) < 0))
	{
		throw std::invalid_argument("Paused Options requires a device in the match roster.");
	}
}

void MainMenuOptions::update_page(float /*dt*/)
{
	std::vector<ProcessedMenuInput> inputs = this->menu_inputs();
	if (this->pausing_slot_)
	{
		inputs = { menu_input_for_owner(inputs, *this->pausing_slot_, *this->level_settings()) };
	}
	for (const ProcessedMenuInput& input : inputs)
	{
		if (input.action == MenuInputAction::back)
		{
			this->close();
			return;
		}
		if (input.action == MenuInputAction::proceed)
		{
			if (this->activate_focus() == Activation::ran)
			{
				return;
			}
			continue;
		}
		this->move_or_adjust(input.direction);
	}
}

void MainMenuOptions::close()
{
	this->play_wave(this->cancel_sound_);
	this->input()->reset_actions();
	this->reset_menu_motion();
	if (this->pausing_slot_)
	{
		this->context()->pop();
	}
	else
	{
		this->go_to(MainMenuRoute::home(MainMenuHome::InitialFocus::options));
	}
}

bool MainMenuOptions::debug_start_match(const MatchSetup& plan)
{
	return !this->pausing_slot_ && MainMenuPage::debug_start_match(plan);
}

bool MainMenuOptions::debug_dismiss(bool leaving_match)
{
	if (!this->pausing_slot_) { return MenuPage::debug_dismiss(leaving_match); }
	this->close();
	return true;
}

void MainMenuOptions::move_or_adjust(Direction direction)
{
	if (direction == Direction::up || direction == Direction::down)
	{
		if (this->focus_.move(0, direction)) { this->play_wave(this->direction_sound_); }
		return;
	}
	if (direction != Direction::left && direction != Direction::right) { return; }

	const UiWidget* focused = this->focus_.focused(0);
	if (this->save_folder_)
	{
		const UiWidget* next = nullptr;
		if (focused == this->graphics_.get() && direction == Direction::right)
		{
			next = this->save_folder_.get();
		}
		else if (focused == this->save_folder_.get() && direction == Direction::left)
		{
			next = this->graphics_.get();
		}
		if (next != nullptr && this->focus_.set_focused(0, next))
		{
			this->play_wave(this->direction_sound_);
			return;
		}
	}

	// A row disabled while focused must refuse adjustments as well as activation.
	const auto* row = dynamic_cast<const OptionRow*>(focused);
	if (row == nullptr || !this->focus_.enabled(row))
	{
		return;
	}

	const std::wstring before(row->value());
	row->adjust(direction);
	if (row->value() != before)
	{
		this->play_wave(this->direction_sound_);
		this->press_focus();
		this->set_status(this->text().status.options_pending, this->look().art.focus_ink);
	}
}

void MainMenuOptions::open_save_folder()
{
	const auto folder = path_from_utf8(directory_consts::save_file_path()).parent_path();
	const auto* application = this->data()->application();
	std::error_code error;
	SHELLEXECUTEINFOW request{};
	request.cbSize = static_cast<DWORD>(sizeof(request));
	request.fMask = SEE_MASK_FLAG_NO_UI;
	request.hwnd = static_cast<HWND>(application->window());
	request.lpVerb = L"explore";
	request.lpFile = folder.c_str();
	request.nShow = SW_SHOWNORMAL;
	const auto& failure = this->text().status.options_open_save_folder_failed;
	if (!std::filesystem::is_directory(folder, error) || !ShellExecuteExW(&request))
	{
		this->set_status(failure, this->look().options_warning_colour);
		return;
	}
	if (this->status_->text() == failure) { this->set_status(L"", this->look().art.focus_ink); }
	this->play_wave(this->confirm_sound_);
	if (application->fullscreen())
	{
		// The topmost fullscreen window would cover Explorer.
		ShowWindowAsync(request.hwnd, SW_MINIMIZE);
	}
}

void MainMenuOptions::set_status(const std::wstring& text, const Colour& colour)
{
	this->status_->set_text(text);
	this->status_->set_colour(colour);
	this->status_->set_scale(1.0f);
	const float right = menu_geometry::paper_text_right(this->paper_->rectangle(), this->options_art_);
	this->status_->set_scale(menu_geometry::fit_scale(this->status_->bounds().width,
		right - this->look().options_status_position.x));
}

void MainMenuOptions::apply_settings()
{
	this->play_wave(this->confirm_sound_);

	const bool fs = this->full_screen_selection_;
	if (this->resolution_selection_ != this->save()->resolution() ||
		fs != this->save()->fullscreen() || fs != this->data()->application()->fullscreen())
	{
		this->input()->reset_actions();
		this->context()->push<DisplayTrialResult>(
			std::make_unique<MainMenuDisplayConfirmation>(this->menu_context(),
				DisplaySettingsChoice{ this->resolution_selection_, fs, this->team_palette_selection_,
					this->vsync_selection_ },
				this->pausing_slot_),
			[this](const DisplayTrialResult& result) { this->finish_display_trial(result); });
		return;
	}

	// Palette-only, vsync-only and unchanged Apply do not resize a manually
	// sized window.
	const bool saved = this->save()->set_display_settings_and_save(
		this->resolution_selection_, fs, this->team_palette_selection_, this->vsync_selection_);
	this->apply_saved_vsync();
	this->refresh_resolution_row();
	this->set_status(saved ? this->text().status.options_saved :
		this->text().status.options_save_failed,
		saved ? this->look().art.focus_ink : this->look().options_warning_colour);
}

void MainMenuOptions::finish_display_trial(DisplayTrialResult result)
{
	this->input()->reset_actions();
	this->reset_menu_motion();
	this->apply_saved_vsync();
	this->refresh_resolution_row();
	const MenuStatusText& status = this->text().status;
	const std::wstring* message = &status.options_reverted;
	bool warning = false;
	switch (result)
	{
	case DisplayTrialResult::kept: message = &status.options_saved; break;
	case DisplayTrialResult::save_failed: message = &status.options_save_failed; warning = true; break;
	case DisplayTrialResult::apply_failed: message = &status.options_display_failed; warning = true; break;
	case DisplayTrialResult::rollback_failed: message = &status.options_rollback_failed; warning = true; break;
	case DisplayTrialResult::reverted: break;
	}
	this->set_status(*message, warning ? this->look().options_warning_colour : this->look().art.focus_ink);
}

void MainMenuOptions::restore_defaults()
{
	// Reset this page's pending choices. Apply owns all active/save mutations;
	// controls and per-pad preferences remain outside this page's transaction.
	const SaveData defaults{};
	this->resolution_selection_ = defaults.resolution;
	this->full_screen_selection_ = defaults.fullscreen;
	this->vsync_selection_ = defaults.vsync;
	this->team_palette_selection_ = defaults.team_palette;
	this->update_full_screen_selection_text();
	this->update_vsync_selection_text();
	this->update_team_palette_selection_text();
	this->refresh_resolution_row();
	this->play_wave(this->confirm_sound_);
	this->set_status(this->text().status.options_pending, this->look().art.focus_ink);
}

void MainMenuOptions::init()
{
	const MainMenuPresentation& look = this->look();
	const MenuStyle& style = this->menu_style();
	// The page's rows use the Options font; everything else keeps the menu's.
	MenuStyle row_style = style;
	row_style.item_font = look.options_font;
	this->set_widget_position(look.options_position);
	this->set_widget_spacing(look.options_spacing);
	this->set_prompts(MenuPrompt::options);

	// Disabling a row greys its label; the displayed value keeps its own colour.
	this->focus_.set_style({ look.art.focus_ink, look.art.ink, look.art.disabled_ink });
	const RectangleF paper_bounds = menu_geometry::footer_paper(look.options_box_size, style.footer_y);
	const Vector2F value_limit(
		menu_geometry::paper_text_right(paper_bounds, this->options_art_) - look.options_value_x,
		look.options_spacing.y - this->options_art_.focus_padding.y * 2.0f);
	const auto value_position = [&](int row)
	{
		return Vector2F(look.options_value_x, this->calculate_widget_position(0, row).y);
	};

	// Load the saved windowed preset, not the current fullscreen dimensions.
	this->resolution_selection_ = this->save()->resolution();
	this->full_screen_selection_ = this->save()->fullscreen();
	this->vsync_selection_ = this->save()->vsync();
	this->team_palette_selection_ = this->save()->team_palette();

	this->background_ = std::make_unique<UiTexture>(
		"background",
		style.sprite_sheet,
		style.fill_frame,
		menu_geometry::design_area(),
		this->render_resources(),
		CrudeDrawing::premultiplied(look.home_background_colour));

	this->heading_ = std::make_unique<UiText>(
		"heading",
		this->text().heading(MenuHeading::options),
		this->menu_style().heading_font,
		look.options_heading_position,
		this->render_resources(),
		look.art.ink);
	if (this->pausing_slot_)
	{
		this->palette_timing_ = std::make_unique<UiText>("palette_timing",
			this->text().options_palette_timing, style.detail_font,
			Vector2F(look.options_value_x, look.options_heading_position.y),
			this->render_resources(), look.art.ink);
	}

	this->resolution_font_name_ = row_style.item_font;
	this->resolution_font_ = this->render_resources()->resolve_sprite_font(this->resolution_font_name_);
	this->resolution_row_ = std::make_unique<OptionRow>(
		"resolution",
		this->text().item(MenuItem::resolution),
		this->calculate_widget_position(0, settings_rows::options_resolution),
		value_position(settings_rows::options_resolution),
		row_style,
		look.art.ink,
		this->render_resources(),
		[this](Direction direction) { this->cycle_resolution(direction); },
		&this->options_art_, value_limit);

	this->update_resolution_selection_text();

	this->full_screen_row_ = std::make_unique<OptionRow>(
		"full_screen",
		this->text().item(MenuItem::fullscreen),
		this->calculate_widget_position(0, settings_rows::options_fullscreen),
		value_position(settings_rows::options_fullscreen),
		row_style,
		look.art.ink,
		this->render_resources(),
		[this](Direction /*direction*/)
		{
			// Two states, so either direction is the same toggle.
			this->full_screen_selection_ = !this->full_screen_selection_;
			this->update_full_screen_selection_text();
		}, &this->options_art_, value_limit);

	this->update_full_screen_selection_text();

	this->vsync_row_ = std::make_unique<OptionRow>(
		"vsync",
		this->text().item(MenuItem::vsync),
		this->calculate_widget_position(0, settings_rows::options_vsync),
		value_position(settings_rows::options_vsync),
		row_style,
		look.art.ink,
		this->render_resources(),
		[this](Direction /*direction*/)
		{
			this->vsync_selection_ = !this->vsync_selection_;
			this->update_vsync_selection_text();
		}, &this->options_art_, value_limit);
	this->update_vsync_selection_text();

	this->team_palette_row_ = std::make_unique<OptionRow>(
		"team_palette",
		this->text().item(MenuItem::team_palette),
		this->calculate_widget_position(0, settings_rows::options_team_palette),
		value_position(settings_rows::options_team_palette),
		row_style,
		look.art.ink,
		this->render_resources(),
		[this](Direction direction) { this->cycle_team_palette(direction); },
		&this->options_art_, value_limit);
	this->update_team_palette_selection_text();

	this->controls_ = std::make_unique<UiText>("controls", this->text().item(MenuItem::controls_audio),
		row_style.item_font, this->calculate_widget_position(0, settings_rows::options_controls),
		this->render_resources(), look.art.ink);
	this->graphics_ = std::make_unique<UiText>("graphics", this->text().item(MenuItem::graphics),
		row_style.item_font, this->calculate_widget_position(0, settings_rows::options_graphics),
		this->render_resources(), look.art.ink);
	if (!this->pausing_slot_)
	{
		this->save_folder_ = std::make_unique<UiText>("open_save_folder", this->text().item(MenuItem::open_save_folder),
			row_style.item_font, value_position(settings_rows::options_graphics), this->render_resources(), look.art.ink);
	}
	this->restore_defaults_ = std::make_unique<UiText>("restore_defaults",
		this->text().item(MenuItem::restore_defaults), row_style.item_font,
		this->calculate_widget_position(0, settings_rows::options_restore_defaults), this->render_resources(), look.art.ink);

	this->apply_ = std::make_unique<UiText>(
		"apply",
		this->text().item(MenuItem::apply),
		row_style.item_font,
		this->calculate_widget_position(0, settings_rows::options_apply),
		this->render_resources(),
		look.art.ink);

	this->back_ = std::make_unique<UiText>(
		"back",
		this->text().item(MenuItem::back),
		row_style.item_font,
		this->calculate_widget_position(0, settings_rows::options_back),
		this->render_resources(),
		look.art.ink);

	this->status_ = std::make_unique<UiText>(
		"status", L"", this->presentation().prompt_bar().font,
		look.options_status_position, this->render_resources(), look.art.focus_ink);

	this->paper_ = std::make_unique<MenuPaperArtwork>(paper_bounds,
		this->render_resources(), &style, &look.art, &this->focus_, nullptr,
		&this->focus_motion_, &this->settings_session()->play_settings(), &this->options_art_);

	this->texture_container_ = std::make_unique<UiContainer>(
		"texture_container");
	this->texture_container_->add_child(this->background_.get());
	this->texture_container_->add_child(this->paper_.get());

	this->text_container_ = std::make_unique<UiContainer>(
		"text_container");
	this->text_container_->add_child(this->heading_.get());
	if (this->palette_timing_) { this->text_container_->add_child(this->palette_timing_.get()); }
	this->text_container_->add_child(this->resolution_row_.get());
	this->text_container_->add_child(this->full_screen_row_.get());
	this->text_container_->add_child(this->vsync_row_.get());
	this->text_container_->add_child(this->team_palette_row_.get());
	this->text_container_->add_child(this->controls_.get());
	this->text_container_->add_child(this->graphics_.get());
	if (this->save_folder_) { this->text_container_->add_child(this->save_folder_.get()); }
	this->text_container_->add_child(this->restore_defaults_.get());
	this->text_container_->add_child(this->apply_.get());
	this->text_container_->add_child(this->back_.get());
	this->text_container_->add_child(this->status_.get());

	// Value rows respond to left/right; confirming them has no action.
	this->focus_.add(this->resolution_row_.get());
	this->focus_.add(this->full_screen_row_.get());
	this->focus_.add(this->vsync_row_.get());
	this->focus_.add(this->team_palette_row_.get());
	this->focus_.add(this->controls_.get(), [this]
		{
			this->play_wave(this->confirm_sound_);
			this->input()->reset_actions();
			this->context()->push(std::make_unique<ControlsSettingsMenu>(
				this->menu_context(), this->pausing_slot_.value_or(-1)));
		});
    this->focus_.add(this->graphics_.get(), [this]
    {
        this->play_wave(this->confirm_sound_);
        this->input()->reset_actions();
        this->context()->push(std::make_unique<GraphicsSettingsMenu>(this->menu_context(), this->pausing_slot_.value_or(-1)));
    });
	if (this->save_folder_)
	{
		this->focus_.add(this->save_folder_.get(), [this] { this->open_save_folder(); });
	}
	this->focus_.add(this->restore_defaults_.get(), [this] { this->restore_defaults(); });
	this->focus_.add(this->apply_.get(), [this] { this->apply_settings(); });
	this->focus_.add(this->back_.get(), [this] { this->close(); });

	// Refresh after registration so fullscreen disables the row before first draw.
	this->refresh_resolution_row();

}

void MainMenuOptions::cycle_resolution(
	labrador::Direction direction)
{
	this->resolution_selection_ = static_cast<ScreenResolution>(wrap_step(
		static_cast<int>(this->resolution_selection_), static_cast<int>(ScreenResolution::max) + 1, direction));
	this->update_resolution_selection_text();
}

void MainMenuOptions::update_resolution_selection_text()
{
	ResolutionManager preset;
	preset.set_resolution(this->resolution_selection_);
	const Vector2I size = preset.resolution_ivec();
	this->set_resolution_value(size.x, size.y);
}

void MainMenuOptions::set_resolution_value(int width, int height)
{
	const std::wstring value = this->text().setting_resolution(width, height);
	const size_t missing = this->render_resources()->first_unrenderable(this->resolution_font_, value);
	if (missing != std::wstring::npos)
	{
		throw std::runtime_error("menu_text.values.resolution cannot draw character at index " +
			std::to_string(missing) + " with the captured resolution font '" + this->resolution_font_name_ + "'.");
	}
	this->resolution_row_->set_value(value);
}

// While fullscreen, show the live client dimensions and disable the row.
// Keep resolution_selection_ as the windowed preset to restore on exit.
void MainMenuOptions::refresh_resolution_row()
{
	const bool fullscreen = this->save()->fullscreen();

	if (fullscreen)
	{
		const Vector2I size = this->resolution_manager()->resolution_ivec();
		this->set_resolution_value(size.x, size.y);
	}
	else
	{
		this->update_resolution_selection_text();
	}

	this->focus_.set_enabled(this->resolution_row_.get(), !fullscreen);

	// FocusGroup retains disabled focus. Move it to Fullscreen so opening
	// Options in fullscreen starts on an available row.
	if (fullscreen &&
		this->focus_.focused(0) == this->resolution_row_.get())
	{
		this->focus_.set_focused(0, this->full_screen_row_.get());
	}
}

void MainMenuOptions::update_full_screen_selection_text() const
{
	bool fs = this->full_screen_selection_;
	std::wstring fs_text = L"";
	if (fs)
	{
		fs_text = this->text().values.on;
	}
	else
	{
		fs_text = this->text().values.off;
	}
	this->full_screen_row_->set_value(fs_text);
}

void MainMenuOptions::update_vsync_selection_text() const
{
	this->vsync_row_->set_value(this->vsync_selection_ ? this->text().values.on : this->text().values.off);
}

void MainMenuOptions::apply_saved_vsync() const
{
	labrador::Renderer* display = this->data()->application()->renderer();
	if (display != nullptr)
	{
		display->set_vsync(this->save()->vsync());
	}
}

void MainMenuOptions::cycle_team_palette(labrador::Direction direction)
{
	// Random is -1, so the choices are counted from it.
	const int first = static_cast<int>(TeamColourPair::random);
	const int end = static_cast<int>(TeamColourPair::count);
	this->team_palette_selection_ = static_cast<TeamColourPair>(first + wrap_step(
		static_cast<int>(this->team_palette_selection_) - first, end - first, direction));
	this->update_team_palette_selection_text();
}

void MainMenuOptions::update_team_palette_selection_text()
{
	// State which colour belongs to which team before starting a match.
	const std::wstring label = this->team_palette_selection_ == TeamColourPair::random
		? this->text().values.random
		: this->presentation().team_palette().fixed_pair(this->team_palette_selection_).label;
	this->team_palette_row_->set_value(label);
}

#pragma endregion MainMenuOptions

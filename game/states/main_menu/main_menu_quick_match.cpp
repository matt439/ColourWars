#include "game/pch.h"
#include "game/states/main_menu/main_menu.h"
#include "game/states/match/match_start.h"
#include "game/objects/terrain/crude_drawing.h"
#include "game/objects/level/stage.h"
#include <cstdlib>
using namespace labrador;

void MainMenuQuickMatch::accept(bool customise)
{
    this->play_wave(this->confirm_sound_);
    this->menu_context()->rescan_stages();
    MatchSetup proposed;
    proposed.set_best_of(3);
    proposed.set_series_stage_rule(SeriesStageRule::rotate);
    proposed.set_duration(std::nullopt);
    proposed.set_player_count(4);
    proposed.set_player_bot(1, BotDifficulty::normal);
    proposed.set_player_bot(2, BotDifficulty::normal);
    proposed.set_player_bot(3, BotDifficulty::normal);
    proposed.begin_input_claims(this->activating_slot_);
    proposed.set_player_team(0, PlayerTeam::a);
    proposed.set_player_team(1, PlayerTeam::a);
    proposed.set_player_team(2, PlayerTeam::b);
    proposed.set_player_team(3, PlayerTeam::b);
    proposed.set_player_weapon(0, WeaponType::sprayer);
    proposed.set_player_sub(0, SubType::grenade);
    proposed.set_player_weapon(1, WeaponType::bucket);
    proposed.set_player_sub(1, SubType::wall);
    proposed.set_player_weapon(2, WeaponType::sprayer);
    proposed.set_player_sub(2, SubType::grenade);
    proposed.set_player_weapon(3, WeaponType::roller);
    proposed.set_player_sub(3, SubType::sprinkler);
    proposed.set_screen_layout(ScreenLayout::one_player);
    // Match the full Count -> Join route: an already-worn profile carries
    // its Boost straight into the quick match.
    const int worn = this->settings_session()->worn_profile(this->activating_slot_);
    if(worn >= 0) proposed.set_player_handicap(0,
        this->save()->profiles().list[static_cast<size_t>(worn)].boost);
    const StageList* stages = this->data()->stages();
    if(stages != nullptr && !stages->empty())
    {
        const size_t picked = random_stage_indices(*stages).empty() ? 0u :
            random_stage_index(*stages, static_cast<size_t>(std::rand()),
                this->level_settings()->stage());
        proposed.set_stage(stages->at(picked).name);
    }
    *this->level_settings() = proposed;
    if(customise)
    {
        this->go_to(MainMenuScreen::mode_select);
        return;
    }
    this->menu_context()->finish_with_music([context = this->context()]
    {
        context->pop(MatchStart::menu);
    });
}

void MainMenuQuickMatch::return_home()
{
    this->play_wave(this->cancel_sound_);
    this->go_to(MainMenuRoute::home(MainMenuHome::InitialFocus::quick_match));
}

void MainMenuQuickMatch::update_page(float)
{
    if (!this->context()->active()) { return; }
    const auto inputs = this->menu_inputs();
    for(size_t i=0;i<inputs.size();++i)
    {
        const auto& input=inputs[i];
        if (input.action == MenuInputAction::back)
        {
            this->return_home();
            return;
        }
        if(input.action==MenuInputAction::proceed)
        {
            this->activating_slot_=static_cast<int>(i);
            if(this->activate_focus()==Activation::ran) return;
        }
        else if (input.action == MenuInputAction::pause)
        {
            this->activating_slot_ = static_cast<int>(i);
            this->accept(false);
            return;
        }
        else if(this->focus_.move(0,input.direction))
        {
            this->play_wave(this->direction_sound_);
        }
    }
}

void MainMenuQuickMatch::init()
{
    const auto& style=this->menu_style(); const auto& look=this->look(); const auto& text=this->text();
    this->set_prompts(MenuPrompt::select_back);
    this->focus_.set_style({look.art.focus_ink,look.art.ink});
    this->background_=std::make_unique<UiTexture>("background",style.sprite_sheet,style.fill_frame,
        menu_geometry::design_area(),this->render_resources(),CrudeDrawing::premultiplied(look.home_background_colour));
    this->heading_=std::make_unique<UiText>("heading",text.quick_title,style.heading_font,
        look.quick_heading_position,this->render_resources(),look.art.ink);
    const std::wstring body = text.quick_body_text(this->data()->tuning()->match().duration);
    this->body_=std::make_unique<UiText>("body",body,style.detail_font,
        look.quick_body_position,this->render_resources(),look.art.ink);
    this->start_=std::make_unique<UiText>("start",text.quick_start,style.item_font,look.quick_start_position,this->render_resources(),look.art.ink);
    this->customise_=std::make_unique<UiText>("customise",text.quick_customise,style.item_font,look.quick_customise_position,this->render_resources(),look.art.ink);
    this->back_=std::make_unique<UiText>("back",text.item(MenuItem::back),style.item_font,look.quick_back_position,this->render_resources(),look.art.ink);
    this->paper_=std::make_unique<MenuPaperArtwork>(menu_geometry::footer_paper(look.credits_box_size,style.footer_y),
        this->render_resources(),&style,&look.art,&this->focus_,nullptr,&this->focus_motion_,&this->settings_session()->play_settings());
    const float body_scale=menu_geometry::fit_scale(this->body_->bounds().size(),
        menu_geometry::quick_match_body_area(this->paper_->rectangle(), look));
    if(!std::isfinite(body_scale) || body_scale<menu_geometry::quick_match_min_scale)
        throw std::runtime_error("main_menu.quick_match: expanded duration/body must fit at least 85% of detail font");
    this->body_->set_scale(body_scale);
    this->texture_container_=std::make_unique<UiContainer>("texture_container");
    this->texture_container_->add_child(this->background_.get()); this->texture_container_->add_child(this->paper_.get());
    this->text_container_=std::make_unique<UiContainer>("text_container");
    for(auto* item:{this->heading_.get(),this->body_.get(),this->start_.get(),this->customise_.get(),this->back_.get()}) this->text_container_->add_child(item);
    this->focus_.add(this->start_.get(),[this]{this->accept(false);});
    this->focus_.add(this->customise_.get(),[this]{this->accept(true);});
    this->focus_.add(this->back_.get(), [this] { this->return_home(); });
}

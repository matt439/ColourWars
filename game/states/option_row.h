#pragma once

#include "engine/ui/navigation.h"
#include "engine/ui/widget.h"
#include "game/config/presentation/presentation_menu.h"

#include <functional>
#include <memory>
#include <string>
#include <string_view>

// One focusable settings row, owning its label, value, and adjustment action.
class OptionRow final : public labrador::UiContainer
{
public:
	// The caller supplies only left or right.
	using Adjust = std::function<void(labrador::Direction)>;

	// Paper pages opt into plain ink and measured column limits; other pages
	// retain their existing shadow treatment. A zero limit leaves that axis free.
	OptionRow(const std::string& name,
		const std::wstring& label,
		const labrador::Vector2F& label_position,
		const labrador::Vector2F& value_position,
		const MenuStyle& style,
		const labrador::Colour& value_colour,
		labrador::RenderResources* render_resources,
		Adjust on_adjust,
		const MenuPaperArtPresentation* paper_art = nullptr,
		const labrador::Vector2F& value_limit = labrador::Vector2F::zero);

	void set_value(const std::wstring& value);
	std::wstring_view value() const;
	void adjust(labrador::Direction direction) const;

	// Focus colours only the label; the value retains its own colour.
	void set_colour(const labrador::Colour& colour) override;

private:
	std::unique_ptr<labrador::UiWidget> label_ = nullptr;
	std::unique_ptr<labrador::UiWidget> value_ = nullptr;
	// Borrowed from value_; both text treatments expose the same text setters.
	labrador::Text* value_text_ = nullptr;
	labrador::Vector2F value_limit_ = labrador::Vector2F::zero;
	Adjust on_adjust_;
};

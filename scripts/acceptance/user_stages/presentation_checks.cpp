#include "game/pch.h"
#include "scripts/acceptance/user_stages/fixtures.h"

namespace user_stages_acceptance
{
	void check_diagnostics(const Fixture& fixture)
	{
		using stage_scan_diagnostics::display_text;
		using stage_scan_diagnostics::pages;
		require(display_text("broken.json: missing spawn_locations") == L"broken.json: missing spawn_locations",
			"Printable refusal copy changed");
		require(display_text("caf\xC3\xA9.json: \xF0\x9F\x8E\xA8") == L"caf\\u00E9.json: \\uD83C\\uDFA8",
			"A non-ASCII filename or supplementary character was replaced instead of escaped");
		require(display_text(std::string("\xC3(", 2)) == L"\\xC3(" &&
			display_text(std::string("a\0b\n", 4)) == L"a\\u0000b\\u000A",
			"Malformed UTF-8 or diagnostic controls lost their byte/unit explanation");
		std::vector<Glyph> glyphs;
		for (char32_t character = U' '; character <= U'~'; ++character)
		{
			glyphs.push_back({ character, labrador::RectangleI(0, 0, 10, 8), 0.0f, 0.0f, 0.0f });
		}
		const Font fixed(TextureHandle{}, std::move(glyphs), 10.0f);
		const Font proportional(TextureHandle{}, std::vector<Glyph>{
			{ U'a', labrador::RectangleI(0, 0, 1, 8), 0.0f, 0.0f, 0.0f },
			{ U' ', labrador::RectangleI(0, 0, 1, 8), 0.0f, 0.0f, 0.0f },
			{ U'b', labrador::RectangleI(0, 0, 3, 8), 0.0f, 0.0f, 0.5f },
			{ U'X', labrador::RectangleI(0, 0, 5, 8), 0.0f, 0.0f, 0.0f } }, 10.0f);
		require(pages(proportional, "a bbX", 10.0f, 10.0f) ==
			std::vector<std::wstring>{ L"a ", L"bb", L"X" },
			"A wide final proportional glyph left an overwide suffix after word wrapping");
		require(pages(fixed, "abcdefgh", 20.0f, 20.0f) ==
			std::vector<std::wstring>{ L"ab\ncd", L"ef\ngh" }, "Exact diagnostic width/height edges did not paginate inclusively");
		require(pages(fixed, "", 20.0f, 20.0f) == std::vector<std::wstring>{ L"" },
			"An empty diagnostic did not provide a safe empty page");
		for (const auto area : { labrador::Vector2F(0.0f, 20.0f), labrador::Vector2F(20.0f, -1.0f),
			labrador::Vector2F(9.0f, 20.0f), labrador::Vector2F(20.0f, 9.0f) })
		{
			bool rejected = false;
			try { pages(fixed, "W", area.x, area.y); }
			catch (const std::invalid_argument&) { rejected = true; }
			require(rejected, "An unusable diagnostic area was accepted");
		}
		const std::string long_message = "user stage refused: " + std::string(2001, 'W') +
			".json: a long unbroken key and caf\xC3\xA9.json need all of their content";
		for (const char* name : { "lato_black_24", "lato_black_36", "courier_prime_bold_16" })
		{
			const Font& font = *fixture.world->render.font(fixture.world->render.resolve_sprite_font(name));
			const auto laid_out = pages(font, long_message, 400.0f, 120.0f);
			require(laid_out.size() > 1, "Long refusal fixture did not exercise paging");
			std::wstring restored;
			for (const std::wstring& page : laid_out)
			{
				const auto size = font.measure(page);
				require(size.x <= 400.0f && size.y <= 120.0f, "A diagnostic page escaped its actual font bounds");
				for (const wchar_t character : page) { if (character != L'\n') { restored.push_back(character); } }
			}
			require(restored == display_text(long_message), "Wrapping/paging lost refusal filename or reason text");
		}
		const auto& look = fixture.presentation->main_menu().stage_scan;
		const auto& copy = fixture.presentation->menu_text().stage_scan;
		const Font& source_font = *fixture.world->render.font(fixture.world->render.resolve_sprite_font(look.font));
		std::vector<Glyph> tall_glyphs;
		for (char32_t character = U' '; character <= U'~'; ++character)
		{
			Glyph glyph = *source_font.find(character);
			if (character == U'X' || character == U'9') { glyph.subrect.height = 100; }
			tall_glyphs.push_back(glyph);
		}
		const Font tall(TextureHandle{}, std::move(tall_glyphs), source_font.line_spacing());
		const auto layout = stage_scan_diagnostics::layout(look, fixture.presentation->main_menu().art,
			fixture.presentation->menu().footer_y, tall, copy);
		require(layout.unicode_hint.height >= tall.measure(copy.unicode_hint).y * look.text_scale &&
			layout.progress.height >= tall.measure(copy.progress(9, 9, 9, 9)).y * look.text_scale &&
			layout.unicode_hint.bottom() < layout.body.y && layout.body.bottom() < layout.progress.y,
			"A font's tall hint/counter glyph escaped its row into adjacent diagnostic text");
		std::cout << "PASS refusal display: exact ASCII, UTF-16/invalid-byte escapes, inclusive independent font edges, "
			"actual proportional/monospace long-token pages and lossless reconstruction\n";
	}

	void check_hint(const Presentation& presentation)
	{
		const MenuStageText& text = presentation.menu_text().stage;
		require(!text.user_hint.empty() && text.user_hint != text.browse_hint,
			"Stage Select needs its own user-stage hint in menu_text.stage.user_hint");
		std::cout << "PASS menu_text.stage.user_hint marks a user stage in Stage Select\n";
	}

	void check_diagnostic_presentation(const Fixture& fixture, const std::filesystem::path& content,
		const std::filesystem::path& scratch)
	{
		const auto base = read_document(content / "presentation.json");
		const auto check = [&](const char* name, auto edit, const std::string& refusal)
		{
			const auto path = scratch / (std::string("diagnostic-") + name + ".json");
			write_level(base, path, edit);
			bool rejected = false;
			std::string message;
			try
			{
				const Presentation candidate(path_to_utf8(path).c_str());
				candidate.validate_resources(fixture.world->render, fixture.world->audio);
			}
			catch (const std::exception& error)
			{
				rejected = true;
				message = error.what();
			}
			if (refusal.empty())
			{
				require(!rejected, std::string(name) + ": " + message);
			}
			else
			{
				require(rejected, std::string(name) + " unexpectedly passed");
				require(message.find(refusal) != std::string::npos, std::string(name) + ": " + message);
			}
		};
		check("legacy-defaults", [](auto& d) {
			d["main_menu"].RemoveMember("stage_scan"); d["menu_text"].RemoveMember("stage_scan"); }, "");
		check("missing-counter-token", [](auto& d) {
			d["menu_text"]["stage_scan"]["counter"].SetString("File {file} of {files} {page}"); }, "stage_scan");
		check("duplicate-summary-token", [](auto& d) {
			d["menu_text"]["stage_scan"]["status"].SetString("{count} {count}"); }, "stage_scan");
		// Copy errors name the copy's section; font, layout and fit errors,
		// before and after the copy checks, name the page's look.
		check("blank-heading", [](auto& d) {
			d["menu_text"]["stage_scan"]["heading"].SetString(" "); }, "menu_text.stage_scan");
		check("unknown-font", [](auto& d) {
			d["main_menu"]["stage_scan"]["font"].SetString("absent_diagnostic_font"); }, "main_menu.stage_scan");
		check("thin-paper", [](auto& d) {
			d["main_menu"]["stage_scan"]["box_size"]["x"].SetFloat(50.0f); }, "main_menu.stage_scan");
		check("huge-text", [](auto& d) {
			d["main_menu"]["stage_scan"]["text_scale"].SetFloat(500.0f); }, "main_menu.stage_scan");
		check("overlapping-status", [](auto& d) {
			d["main_menu"]["stage_scan"]["status"]["position"]["y"].SetFloat(40.0f); }, "main_menu.stage_scan");
		check("outside-legend", [](auto& d) {
			d["main_menu"]["stage_scan"]["prompt_position"]["x"].SetFloat(1900.0f); }, "main_menu.stage_scan");
		check("long-legend", [](auto& d) {
			const std::string long_legend(500, 'W');
			d["menu_text"]["stage_scan"]["details_prompt"].SetString(long_legend.c_str(), d.GetAllocator());
		}, "main_menu.stage_scan");
		const auto& copy = fixture.presentation->menu_text().stage_scan;
		require(copy.summary(0) == copy.no_refusals && copy.summary(37).find(L"37") != std::wstring::npos &&
			copy.progress(12, 345, 6, 78) == L"Issue 12 of 345   Page 6 of 78", "Diagnostic counters changed their domains");
		for (const auto indices : { std::array<size_t, 4>{ 0, 1, 1, 1 }, { 2, 1, 1, 1 }, { 1, 1, 0, 1 }, { 1, 1, 2, 1 } })
		{
			bool refused = false;
			try { copy.progress(indices[0], indices[1], indices[2], indices[3]); }
			catch (const std::invalid_argument&) { refused = true; }
			require(refused, "An out-of-domain diagnostic counter was accepted");
		}
		std::cout << "PASS diagnostic presentation: legacy defaults, exact counters, bad copy/font/layout refusals before navigation\n";
	}
}

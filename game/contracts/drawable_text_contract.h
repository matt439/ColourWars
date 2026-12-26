#pragma once

// Which authored text the game's fonts can draw. The shipped fonts carry the
// ninety-five characters U+0020 to U+007E; the line breaks are layout, not
// glyphs; and the typographic punctuation below is replaced with its ASCII
// spelling before any glyph is looked up. The game's drawable_text reads this
// for every authored string, and the level editor reads it for a stage's
// display name, so the editor refuses exactly the names the game refuses.
// Standard library only, like the rest of game/contracts/.
#include <array>
#include <string_view>

namespace drawable_text_contract
{
    inline constexpr char32_t first_drawable = U' ';
    inline constexpr char32_t last_drawable = U'~';

    // The renderer consumes CR/LF as layout controls; tabs still require glyphs.
    constexpr bool is_layout_control(char32_t character)
    {
        return character == U'\n' || character == U'\r';
    }

    struct Transliteration
    {
        char32_t code_point;
        std::string_view ascii;
    };

    // Typographic punctuation and spaces, and the ASCII each becomes. Authored
    // letters and accents are not transliterated. The code points are escapes
    // so visually similar punctuation and the invisible spaces stay distinct.
    inline constexpr std::array<Transliteration, 16> transliterations = { {
        { U'\u2018', "'" },   // left single quotation mark
        { U'\u2019', "'" },   // right single quotation mark, i.e. the apostrophe
        { U'\u02BC', "'" },   // modifier letter apostrophe
        { U'\u2032', "'" },   // prime
        { U'\u201C', "\"" },  // left double quotation mark
        { U'\u201D', "\"" },  // right double quotation mark
        { U'\u2033', "\"" },  // double prime
        { U'\u2010', "-" },   // hyphen
        { U'\u2011', "-" },   // non-breaking hyphen
        { U'\u2013', "-" },   // en dash
        { U'\u2014', "-" },   // em dash
        { U'\u2212', "-" },   // minus sign
        { U'\u2026', "..." }, // horizontal ellipsis
        { U'\u00A0', " " },   // no-break space
        { U'\u2007', " " },   // figure space
        { U'\u202F', " " } } }; // narrow no-break space

    // The ASCII a character becomes, empty when it is kept as written.
    constexpr std::string_view transliteration(char32_t character)
    {
        for (const Transliteration& entry : transliterations)
        {
            if (entry.code_point == character) { return entry.ascii; }
        }
        return {};
    }

    // Whether a UTF-8 display name is nonblank after transliteration and has no
    // CR/LF line breaks. Does not check font glyph coverage (callers check that).
    constexpr bool is_single_line_nonblank(std::string_view value)
    {
        bool saw_non_space = false;
        while (!value.empty())
        {
            const unsigned char byte = static_cast<unsigned char>(value.front());
            if (byte == '\r' || byte == '\n') { return false; }
            if (byte == ' ') { value.remove_prefix(1); continue; }
            if (byte < 0x80)
            {
                saw_non_space = true;
                value.remove_prefix(1);
                continue;
            }
            // Decode valid UTF-8 for the contract's space transliterations (U+00A0, U+2007, U+202F).
            // Validate continuation bytes and reject overlong 0xC0/0xC1 lead bytes so
            // malformed bytes never swallow a following CR/LF or decode to ASCII control/space.
            const auto is_cont = [](char c)
            {
                return (static_cast<unsigned char>(c) & 0xC0) == 0x80;
            };
            char32_t cp = 0;
            std::size_t len = 1;
            if ((byte & 0xE0) == 0xC0 && byte >= 0xC2 && value.size() >= 2 && is_cont(value[1]))
            {
                cp = ((byte & 0x1F) << 6) | (static_cast<unsigned char>(value[1]) & 0x3F);
                len = 2;
            }
            else if ((byte & 0xF0) == 0xE0 && value.size() >= 3 && is_cont(value[1]) && is_cont(value[2]))
            {
                const char32_t decoded = ((byte & 0x0F) << 12) | ((static_cast<unsigned char>(value[1]) & 0x3F) << 6) |
                    (static_cast<unsigned char>(value[2]) & 0x3F);
                if (decoded >= 0x800) { cp = decoded; len = 3; }
            }
            else if ((byte & 0xF8) == 0xF0 && byte <= 0xF4 && value.size() >= 4 &&
                is_cont(value[1]) && is_cont(value[2]) && is_cont(value[3]))
            {
                const char32_t decoded = ((byte & 0x07) << 18) | ((static_cast<unsigned char>(value[1]) & 0x3F) << 12) |
                    ((static_cast<unsigned char>(value[2]) & 0x3F) << 6) |
                    (static_cast<unsigned char>(value[3]) & 0x3F);
                if (decoded >= 0x10000 && decoded <= 0x10FFFF) { cp = decoded; len = 4; }
            }
            const std::string_view ascii = transliteration(cp);
            if (ascii.empty() || ascii.find_first_not_of(' ') != std::string_view::npos)
            {
                saw_non_space = true;
            }
            value.remove_prefix(len);
        }
        return saw_non_space;
    }
}

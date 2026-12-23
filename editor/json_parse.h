#pragma once

#include <rapidjson/document.h>
#include <rapidjson/error/en.h>

#include <stdexcept>
#include <string>
#include <string_view>

namespace colourwars_editor
{
    // Shared strict RapidJSON parser for editor tools: strips a leading UTF-8
    // BOM, parses iteratively with UTF-8 validation, and rejects embedded raw
    // NUL bytes (which RapidJSON otherwise treats as EOF).
    template <typename ErrorType = std::runtime_error>
    inline rapidjson::Document parse_json_strict(std::string_view text,
        const std::string& error_prefix)
    {
        if (text.starts_with("\xEF\xBB\xBF")) { text.remove_prefix(3); }
        rapidjson::Document document;
        document.Parse<rapidjson::kParseIterativeFlag | rapidjson::kParseValidateEncodingFlag>(
            text.data(), text.size());
        if (document.HasParseError())
        {
            throw ErrorType(error_prefix + " at byte " + std::to_string(document.GetErrorOffset()) +
                ": " + rapidjson::GetParseError_En(document.GetParseError()));
        }
        const std::size_t nul = text.find('\0');
        if (nul != std::string_view::npos)
        {
            throw ErrorType(error_prefix + " at byte " + std::to_string(nul) +
                ": Unescaped NUL byte.");
        }
        return document;
    }
}

#pragma once

#include <windows.h>

#include <climits>
#include <cstring>
#include <cwchar>
#include <stdexcept>
#include <string>
#include <utility>

namespace colourwars_editor
{
    // The Win32 conversions count in int; a longer string is refused, not truncated.
    inline int win32_length(size_t size)
    {
        if (size > static_cast<size_t>(INT_MAX)) throw std::length_error("Text is too long to convert.");
        return static_cast<int>(size);
    }

    inline std::wstring wide(const std::string& value)
    {
        if (value.empty()) return {};
        const int length = win32_length(value.size());
        const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
            value.data(), length, nullptr, 0);
        if (!count) throw std::runtime_error("Text is not valid UTF-8.");
        std::wstring result(static_cast<size_t>(count), L'\0');
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
            length, result.data(), count);
        return result;
    }

    // Diagnostic-only conversion for catch blocks and error UI: never throws,
    // accepting UTF-8 first, then CP_ACP (MSVC filesystem_error/system_error),
    // then ASCII-safe replacement.
    inline std::wstring wide_diagnostic(const char* value) noexcept
    {
        try
        {
            const char* raw = value != nullptr && value[0] != '\0' ? value : "Unexpected error.";
            const size_t raw_length = std::strlen(raw);
            if (raw_length > static_cast<size_t>(INT_MAX))
            {
                return L"Unexpected error (diagnostic text too long).";
            }
            const int length = static_cast<int>(raw_length);
            for (const std::pair<UINT, DWORD>& attempt : {
                std::pair<UINT, DWORD>{ CP_UTF8, MB_ERR_INVALID_CHARS },
                std::pair<UINT, DWORD>{ CP_ACP, 0 } })
            {
                const int count = MultiByteToWideChar(attempt.first, attempt.second,
                    raw, length, nullptr, 0);
                if (count > 0)
                {
                    std::wstring result(static_cast<size_t>(count), L'\0');
                    const int written = MultiByteToWideChar(attempt.first, attempt.second,
                        raw, length, result.data(), count);
                    if (written > 0)
                    {
                        result.resize(static_cast<size_t>(written));
                        return result;
                    }
                }
            }
            std::wstring fallback;
            fallback.reserve(raw_length);
            for (size_t index = 0; index < raw_length; ++index)
            {
                const unsigned char ch = static_cast<unsigned char>(raw[index]);
                fallback.push_back(ch >= 0x20 && ch <= 0x7E ? static_cast<wchar_t>(ch) : L'?');
            }
            return fallback;
        }
        catch (...)
        {
            return {};
        }
    }

    inline void show_error_dialog(HWND owner, const char* message) noexcept
    {
        const std::wstring text = wide_diagnostic(message);
        if (!text.empty())
        {
            MessageBoxW(owner, text.c_str(), L"ColourWars Level Editor", MB_OK | MB_ICONERROR);
            return;
        }
        const char* raw = message != nullptr && message[0] != '\0' ? message : "Unexpected error.";
        MessageBoxA(owner, raw, "ColourWars Level Editor", MB_OK | MB_ICONERROR);
    }

    inline std::string narrow(const std::wstring& value)
    {
        if (value.empty()) return {};
        const int length = win32_length(value.size());
        const int count = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
            value.data(), length, nullptr, 0, nullptr, nullptr);
        if (!count) throw std::runtime_error("Text contains an invalid Unicode character.");
        std::string result(static_cast<size_t>(count), '\0');
        WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
            length, result.data(), count, nullptr, nullptr);
        return result;
    }

    inline std::wstring window_text(HWND window)
    {
        std::wstring result(static_cast<size_t>(GetWindowTextLengthW(window)) + 1, L'\0');
        GetWindowTextW(window, result.data(), static_cast<int>(result.size()));
        result.resize(wcslen(result.c_str()));
        return result;
    }

    inline std::wstring visible_label(const std::string& text)
    {
        const std::wstring converted = wide(text);
        if (converted.find(L'\0') == std::wstring::npos) { return converted; }
        std::wstring escaped;
        escaped.reserve(converted.size() + 8);
        for (const wchar_t ch : converted)
        {
            if (ch == L'\0') { escaped += L"\\u0000"; }
            else { escaped += ch; }
        }
        return escaped;
    }
}

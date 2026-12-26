#pragma once

#include <cstdlib>
#include <memory>
#include <string>
#include <string_view>

// The value of an environment variable, empty when it is unset or empty.
// _dupenv_s rather than getenv, which MSVC deprecates as unsafe.
inline std::string environment_variable(const char* name)
{
	char* raw = nullptr;
	size_t length = 0;
	if (_dupenv_s(&raw, &length, name) != 0 || raw == nullptr) { return {}; }
	const std::unique_ptr<char, decltype(&std::free)> value(raw, &std::free);
	return std::string(value.get());
}

// Converts an active-code-page (CP_ACP) diagnostic string (e.g. from
// std::error_code::message() on MSVC) to UTF-8 so it can be safely combined
// with path_to_utf8() strings. Leaves pure ASCII untouched.
inline std::string ansi_to_utf8(std::string_view text)
{
#ifdef _WIN32
	if (text.empty()) { return {}; }
	bool non_ascii = false;
	for (char c : text)
	{
		if (static_cast<unsigned char>(c) >= 0x80) { non_ascii = true; break; }
	}
	if (!non_ascii) { return std::string(text); }
	const int wide_len = MultiByteToWideChar(CP_ACP, 0, text.data(),
		static_cast<int>(text.size()), nullptr, 0);
	if (wide_len <= 0) { return std::string(text); }
	std::wstring wide(static_cast<std::size_t>(wide_len), L'\0');
	MultiByteToWideChar(CP_ACP, 0, text.data(),
		static_cast<int>(text.size()), wide.data(), wide_len);
	const int utf8_len = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wide_len,
		nullptr, 0, nullptr, nullptr);
	if (utf8_len <= 0) { return std::string(text); }
	std::string utf8(static_cast<std::size_t>(utf8_len), '\0');
	WideCharToMultiByte(CP_UTF8, 0, wide.data(), wide_len,
		utf8.data(), utf8_len, nullptr, nullptr);
	return utf8;
#else
	return std::string(text);
#endif
}

// Normalizes an exception message that may already be valid UTF-8 (from game
// code) or CP_ACP (from std::filesystem/std::system_error on MSVC) into UTF-8
// without double-encoding valid UTF-8 bytes.
inline std::string diagnostic_to_utf8(std::string_view text)
{
#ifdef _WIN32
	if (text.empty()) { return {}; }
	if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
		static_cast<int>(text.size()), nullptr, 0) > 0)
	{
		return std::string(text);
	}
	return ansi_to_utf8(text);
#else
	return std::string(text);
#endif
}

// Decodes diagnostic text as UTF-8 when valid, falling back to CP_ACP for
// mixed/legacy Win32 error messages so dialogs avoid U+FFFD replacement chars.
inline std::wstring wide_diagnostic(std::string_view text)
{
#ifdef _WIN32
	if (text.empty()) { return {}; }
	const int utf8_len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
		text.data(), static_cast<int>(text.size()), nullptr, 0);
	if (utf8_len > 0)
	{
		std::wstring wide(static_cast<std::size_t>(utf8_len), L'\0');
		MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
			text.data(), static_cast<int>(text.size()), wide.data(), utf8_len);
		return wide;
	}
	const int ansi_len = MultiByteToWideChar(CP_ACP, 0,
		text.data(), static_cast<int>(text.size()), nullptr, 0);
	if (ansi_len > 0)
	{
		std::wstring wide(static_cast<std::size_t>(ansi_len), L'\0');
		MultiByteToWideChar(CP_ACP, 0,
			text.data(), static_cast<int>(text.size()), wide.data(), ansi_len);
		return wide;
	}
#endif
	std::wstring fallback;
	fallback.reserve(text.size());
	for (char c : text)
	{
		fallback.push_back(static_cast<unsigned char>(c) < 0x80 ? static_cast<wchar_t>(c) : L'?');
	}
	return fallback;
}

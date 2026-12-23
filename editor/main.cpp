#include "editor/editor.h"
#include "editor/win32_text.h"

#include <windows.h>
#include <shellapi.h>

#include <exception>
#include <filesystem>

#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

using colourwars_editor::Editor;
using colourwars_editor::show_error_dialog;

int WINAPI wWinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE, _In_ PWSTR, _In_ int show)
{
    try
    {
        int count = 0; wchar_t** arguments = CommandLineToArgvW(GetCommandLineW(), &count);
        const std::filesystem::path path = arguments && count > 1 ? std::filesystem::path(arguments[1]) : std::filesystem::path{};
        if (arguments) LocalFree(arguments);
        Editor editor(instance);
        return editor.run(show, path);
    }
    catch (const std::exception& error)
    {
        show_error_dialog(nullptr, error.what());
        return 1;
    }
    catch (...)
    {
        show_error_dialog(nullptr, "Unexpected error.");
        return 1;
    }
}

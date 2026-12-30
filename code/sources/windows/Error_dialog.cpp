#include <Platform/Error_dialog.hpp>
#include <windows/Utf16.hpp>
namespace Platform
{
    void Show_error_dialog(const std::string& _title, const std::string& _message)
    {
        std::wstring title = detail::To_utf16(_title).value();
        std::wstring message = detail::To_utf16(_message).value();
        MessageBoxW(nullptr, message, title, MB_OK | MB_ICONERROR | MB_SETFOREGROUND);
    }
    }
}

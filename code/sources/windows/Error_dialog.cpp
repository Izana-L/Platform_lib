#include <string>
#include <Platform/Error_dialog.hpp>
#include <Platform/Log.hpp>
#include "windows/Utf16.hpp"
#include "windows/Windows_config.hpp"

namespace Platform
{
	void Show_error_dialog(const std::string& _title, const std::string& _message)
	{
		Log::Error(_title + ": " + _message);

		const std::wstring title = detail::To_utf16(_title).value_or(L"Error");
		const std::wstring message = detail::To_utf16(_message).value_or(L"Unknown error");
		MessageBoxW(nullptr, message.c_str(), title.c_str(), MB_OK | MB_ICONERROR | MB_SETFOREGROUND);
	}
}

#include <cstdio>
#include "common/Console.hpp"
#include "windows/Utf16.hpp"
#include "windows/Windows_config.hpp"

namespace Platform::detail
{
	void Write_to_console(const std::string_view _text)
	{
		// La consola no muestra UTF-8 hasta que se le pide. Basta con hacerlo una vez.
		[[maybe_unused]] static const BOOL console_is_utf8 = SetConsoleOutputCP(CP_UTF8);
		std::fwrite(_text.data(), 1, _text.size(), stderr);

		const auto wide_text = To_utf16(_text);
		OutputDebugStringW(wide_text ? wide_text->c_str() : L"[Log] Mensaje con UTF-8 no v\u00E1lido\n");
	}
}

#include <cstddef>
#include <utility>
#include "windows/Utf16.hpp"
#include "windows/Windows_config.hpp"

namespace
{
	std::unexpected<std::error_code> Last_error()
	{
		return std::unexpected(std::error_code(static_cast<int>(GetLastError()), std::system_category()));
	}

	std::unexpected<std::error_code> Too_long()
	{
		return std::unexpected(std::make_error_code(std::errc::value_too_large));
	}
}

namespace Platform::detail
{
	// En las dos: la primera llamada mide y la segunda convierte. El texto vacío va aparte
	// porque Windows da por error una longitud 0, y las longitudes de su API son int.

	std::expected<std::wstring, std::error_code> To_utf16(const std::string_view _text)
	{
		if (_text.empty())
			return std::wstring();
		if (!std::in_range<int>(_text.size()))
			return Too_long();

		const int size = static_cast<int>(_text.size());
		const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, _text.data(), size, nullptr, 0);
		if (length == 0)
			return Last_error();

		std::wstring result(static_cast<std::size_t>(length), L'\0');
		if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, _text.data(), size, result.data(), length) == 0)
			return Last_error();
		return result;
	}

	std::expected<std::string, std::error_code> To_utf8(const std::wstring_view _text)
	{
		if (_text.empty())
			return std::string();
		if (!std::in_range<int>(_text.size()))
			return Too_long();

		const int size = static_cast<int>(_text.size());
		const int length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, _text.data(), size, nullptr, 0, nullptr, nullptr);
		if (length == 0)
			return Last_error();

		std::string result(static_cast<std::size_t>(length), '\0');
		if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, _text.data(), size, result.data(), length, nullptr, nullptr) == 0)
			return Last_error();
		return result;
	}
}

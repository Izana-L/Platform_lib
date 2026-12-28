#pragma once

// Header PRIVADO: solo lo incluyen los .cpp de code/sources/windows y sus tests. UTF-16 no
// sale de esa carpeta: el resto de la biblioteca y la API usan UTF-8.

#include <expected>
#include <string>
#include <string_view>
#include <system_error>

namespace Platform::detail
{
	// Un texto que no es válido es un error: no se prueba con otra codificación ni se
	// sustituyen caracteres.
	[[nodiscard]] std::expected<std::wstring, std::error_code> To_utf16(std::string_view _text);
	[[nodiscard]] std::expected<std::string, std::error_code> To_utf8(std::wstring_view _text);
}

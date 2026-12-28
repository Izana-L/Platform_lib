#pragma once

// Header PRIVADO. Lo implementa cada sistema en su carpeta (linux/Console.cpp y windows/Console.cpp).

#include <string_view>

namespace Platform::detail
{
	// Escribe un texto UTF-8 tal cual en la consola (stderr) y, en Windows, también en la
	// salida del depurador. El salto de línea lo pone quien llama.
	void Write_to_console(std::string_view _text);
}

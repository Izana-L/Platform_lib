#pragma once

#include <cstdint>
#include <functional>
#include <string_view>

// Registro de mensajes, en UTF-8. Se puede usar desde cualquier hilo: los mensajes salen
// de uno en uno. La biblioteca no escribe mensajes por ningún otro camino.
namespace Platform::Log
{
	enum class Level : std::uint8_t
	{
		Debug,
		Info,
		Warning,
		Error
	};

	// Recibe cada mensaje, sin salto de línea al final. El texto solo vale durante la llamada.
	// No puede llamar a ninguna función de Log: el programa se bloquearía.
	using Sink = std::function<void(Level _level, std::string_view _message)>;

	void Write(Level _level, std::string_view _message);

	void Debug(std::string_view _message);
	void Info(std::string_view _message);
	void Warning(std::string_view _message);
	void Error(std::string_view _message);

	// Cambia el destino. Uno vacío vuelve al de por defecto: la consola (stderr) y, en
	// Windows, también la salida del depurador.
	void Set_sink(Sink _sink);
}

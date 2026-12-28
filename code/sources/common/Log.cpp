#include <mutex>
#include <string>
#include <utility>
#include <Platform/Log.hpp>
#include "common/Console.hpp"

namespace
{
	using Platform::Log::Level;
	using Platform::Log::Sink;

	struct Log_state
	{
		std::mutex mutex;
		Sink sink; // Vacío: el destino por defecto.
	};

	// Dentro de una función para que Log funcione también en los constructores de otras
	// variables globales, sin depender del orden en que se inicialicen.
	Log_state& State()
	{
		static Log_state state;
		return state;
	}

	std::string_view Level_name(const Level _level) noexcept
	{
		switch (_level)
		{
			case Level::Debug: return "Debug";
			case Level::Info: return "Info";
			case Level::Warning: return "Warning";
			case Level::Error: return "Error";
		}
		return "?";
	}

	void Write_to_default_sink(const Level _level, const std::string_view _message)
	{
		std::string line;
		line.append("[").append(Level_name(_level)).append("] ").append(_message).append("\n");
		Platform::detail::Write_to_console(line);
	}
}

namespace Platform::Log
{
	void Write(const Level _level, const std::string_view _message)
	{
		Log_state& state = State();
		const std::scoped_lock lock(state.mutex);
		if (state.sink)
			state.sink(_level, _message);
		else
			Write_to_default_sink(_level, _message);
	}

	void Debug(const std::string_view _message) { Write(Level::Debug, _message); }
	void Info(const std::string_view _message) { Write(Level::Info, _message); }
	void Warning(const std::string_view _message) { Write(Level::Warning, _message); }
	void Error(const std::string_view _message) { Write(Level::Error, _message); }

	void Set_sink(Sink _sink)
	{
		// Con swap, el destino anterior se destruye al salir _sink, ya sin el mutex cogido.
		Log_state& state = State();
		const std::scoped_lock lock(state.mutex);
		state.sink.swap(_sink);
	}
}

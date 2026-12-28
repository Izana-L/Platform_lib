#include <doctest/doctest.h>
#include <Platform/Log.hpp>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace Log = Platform::Log;

namespace
{
	using Messages = std::vector<std::pair<Log::Level, std::string>>;

	// Guarda los mensajes mientras vive y al destruirse vuelve al destino por defecto.
	class Log_capture
	{
	public:
		Log_capture()
		{
			Log::Set_sink([this](const Log::Level _level, const std::string_view _message)
			{
				messages.emplace_back(_level, _message);
			});
		}
		~Log_capture() { Log::Set_sink({}); }

		Log_capture(const Log_capture&) = delete;
		Log_capture& operator=(const Log_capture&) = delete;

		// Sin mutex a propósito: que no haga falta es justo lo que promete Log.
		Messages messages;
	};
}

TEST_CASE("Log: cada función escribe con su nivel, en orden y sin tocar el texto")
{
	const Log_capture capture;
	Log::Debug("uno");
	Log::Info("ñ 日本 😀");
	Log::Warning("");
	Log::Error("cuatro\n");
	Log::Write(Log::Level::Info, "cinco");

	const Messages expected = { { Log::Level::Debug, "uno" },
	                            { Log::Level::Info, "ñ 日本 😀" },
	                            { Log::Level::Warning, "" },
	                            { Log::Level::Error, "cuatro\n" },
	                            { Log::Level::Info, "cinco" } };
	CHECK(capture.messages == expected);
}

TEST_CASE("Log: un destino vacío vuelve al de por defecto")
{
	int received = 0;
	Log::Set_sink([&received](Log::Level, std::string_view) { ++received; });
	Log::Info("al destino propio");
	Log::Set_sink({});
	Log::Info("a la consola");
	CHECK(received == 1);
}

TEST_CASE("Log: desde varios hilos no se pierde ni se mezcla ningún mensaje")
{
	constexpr int thread_count = 8;
	constexpr int messages_per_thread = 1000;

	const Log_capture capture;
	{
		std::vector<std::jthread> threads;
		for (int thread = 0; thread < thread_count; ++thread)
		{
			threads.emplace_back([thread]
			{
				for (int message = 0; message < messages_per_thread; ++message)
					Log::Info(std::to_string(thread));
			});
		}
	}

	std::vector<int> count(thread_count, 0);
	for (const auto& [level, message] : capture.messages)
		++count.at(static_cast<std::size_t>(std::stoi(message)));
	CHECK(count == std::vector<int>(thread_count, messages_per_thread));
}

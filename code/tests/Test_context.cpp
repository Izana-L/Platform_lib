#include <doctest/doctest.h>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
#include <Platform/Context.hpp>
#include <Platform/Log.hpp>
#include "glfw/Glfw_config.hpp"

using namespace Platform;

static_assert(!std::is_copy_constructible_v<Context> && !std::is_copy_assignable_v<Context>);
static_assert(!std::is_move_constructible_v<Context> && !std::is_move_assignable_v<Context>);

namespace
{
	using Messages = std::vector<std::pair<Log::Level, std::string>>;

	const Context_options headless{ .backend = Display_backend::Headless };

	// Guarda los mensajes de Log mientras vive y al destruirse vuelve al destino por defecto.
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

		Messages messages;
	};

	// Un sistema de ventanas que no existe donde se ejecuta la prueba.
	Display_backend Unsupported_backend()
	{
		const bool is_windows = glfwPlatformSupported(GLFW_PLATFORM_WIN32) == GLFW_TRUE;
		return is_windows ? Display_backend::X11 : Display_backend::Windows;
	}
}

TEST_CASE("Context: Headless arranca sin pantalla")
{
	const Context context(headless);
	CHECK(glfwGetPlatform() == GLFW_PLATFORM_NULL);
}

TEST_CASE("Context: crear un segundo lanza una excepción y no estropea el primero")
{
	const Context context(headless);
	CHECK_THROWS_AS(Context{ headless }, std::logic_error);
	CHECK(glfwGetPlatform() == GLFW_PLATFORM_NULL);

	// El intento fallido no puede hacer olvidar que el primero sigue vivo.
	CHECK_THROWS_AS(Context{ headless }, std::logic_error);
}

TEST_CASE("Context: al destruirlo se apaga y se puede crear otro")
{
	{
		const Context context(headless);
	}
	{
		const Log_capture capture; // GLFW se queja si le preguntan estando apagado.
		CHECK(glfwGetPlatform() == 0);
	}
	CHECK_NOTHROW(Context{ headless });
}

TEST_CASE("Context: si no puede arrancar, lanza una excepción con el motivo y lo escribe en Log")
{
	const std::string reason = "The requested platform is not supported"; // El texto de GLFW.
	const Context_options unsupported{ .backend = Unsupported_backend() };

	const Log_capture capture;
	std::string error_message;
	try
	{
		const Context context(unsupported);
	}
	catch (const std::runtime_error& error)
	{
		error_message = error.what();
	}
	CHECK(error_message.find(reason) != std::string::npos);

	REQUIRE(capture.messages.size() == 1);
	CHECK(capture.messages[0].first == Log::Level::Error);
	CHECK(capture.messages[0].second.find(reason) != std::string::npos);
}

TEST_CASE("Context: después de un arranque fallido se puede crear otro")
{
	const Log_capture capture;
	CHECK_THROWS_AS(Context({ .backend = Unsupported_backend() }), std::runtime_error);
	CHECK_NOTHROW(Context{ headless });
}

TEST_CASE("Context: lo que el sistema no ofrece va a Log como Debug, y los demás errores como Error")
{
	const Context context(headless);
	const Log_capture capture;

	// Sin pantalla no hay forma de provocar los dos: se llama a mano a la función que Context
	// le ha dado a GLFW. glfwSetErrorCallback devuelve la anterior.
	const GLFWerrorfun on_error = glfwSetErrorCallback(nullptr);
	REQUIRE(on_error != nullptr);
	glfwSetErrorCallback(on_error);
	on_error(GLFW_FEATURE_UNAVAILABLE, "no se puede mover la ventana");
	on_error(GLFW_PLATFORM_ERROR, "se ha roto algo");

	REQUIRE(capture.messages.size() == 2);
	CHECK(capture.messages[0].first == Log::Level::Debug);
	CHECK(capture.messages[0].second.find("no se puede mover la ventana") != std::string::npos);
	CHECK(capture.messages[1].first == Log::Level::Error);
	CHECK(capture.messages[1].second.find("se ha roto algo") != std::string::npos);
}

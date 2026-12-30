#include <doctest/doctest.h>
#include <chrono>
#include <string>
#include <string_view>
#include <vector>
#include <Platform/Clock.hpp>
#include <Platform/Context.hpp>
#include <Platform/Event.hpp>
#include <Platform/Log.hpp>
#include <Platform/Window.hpp>

using namespace Platform;
using namespace std::chrono_literals;

// Todas usan Headless, donde esperar no duerme: GLFW vuelve al momento. Que Wait_events() duerma
// y despierte cuando toca se prueba a mano con el sandbox.
namespace
{
	const Context_options headless{ .backend = Display_backend::Headless };
	const Window_options size_800x600{ .size = { .width = 800.0, .height = 600.0 } };

	// El tamaño que lleva el evento, o -1 x -1 si no es un cambio de tamaño.
	Pixel_size Size_of(const Event& _event)
	{
		const auto* const resized = _event.Get_if<Window_resized>();
		return resized ? resized->size : Pixel_size{ -1, -1 };
	}
}

TEST_CASE("Pump_events: sin ventana ni eventos devuelve una lista vacía")
{
	Context context(headless);
	CHECK(context.Pump_events().empty());
}

TEST_CASE("Pump_events: dos cambios de tamaño entre dos llamadas dan un solo evento con el último")
{
	Context context(headless);
	Window window(context, size_800x600);
	REQUIRE(window.Set_size({ .width = 640.0, .height = 480.0 }));
	REQUIRE(window.Set_size({ .width = 1280.0, .height = 720.0 }));

	const auto events = context.Pump_events();
	REQUIRE(events.size() == 1);
	CHECK(Size_of(events[0]) == Pixel_size{ 1280, 720 });
}

TEST_CASE("Pump_events: cada evento sale una sola vez")
{
	Context context(headless);
	Window window(context, size_800x600);
	REQUIRE(window.Set_size({ .width = 640.0, .height = 480.0 }));

	CHECK(context.Pump_events().size() == 1);

	// Dos veces: por dentro hay dos listas que se turnan, y lo ya leído podría volver a la segunda.
	CHECK(context.Pump_events().empty());
	CHECK(context.Pump_events().empty());
}

TEST_CASE("Pump_events: cambiar el tamaño al recorrer la lista no la altera, y sale en la siguiente")
{
	Context context(headless);
	Window window(context, size_800x600);
	REQUIRE(window.Set_size({ .width = 640.0, .height = 480.0 }));

	const auto events = context.Pump_events();
	REQUIRE(events.size() == 1);
	int visited = 0;
	for (const Event& event : events)
	{
		REQUIRE(window.Set_size({ .width = 1280.0, .height = 720.0 }));
		CHECK(Size_of(event) == Pixel_size{ 640, 480 });
		++visited;
	}
	CHECK(visited == 1);

	const auto next = context.Pump_events();
	REQUIRE(next.size() == 1);
	CHECK(Size_of(next[0]) == Pixel_size{ 1280, 720 });
}

TEST_CASE("Pump_events: los eventos salen en el orden en que ocurren")
{
	Context context(headless);
	Window window(context, size_800x600);
	window.Show(); // En Headless le da el foco.
	REQUIRE(window.Set_size({ .width = 640.0, .height = 480.0 }));

	const auto events = context.Pump_events();
	REQUIRE(events.size() == 2);
	REQUIRE(events[0].Is<Window_focus_changed>());
	CHECK(events[0].Get_if<Window_focus_changed>()->focused);
	CHECK(Size_of(events[1]) == Pixel_size{ 640, 480 });
}

TEST_CASE("Pump_events: cada evento lleva el instante de Clock en que se recogió")
{
	Context context(headless);
	Window window(context, size_800x600);

	const auto before = Clock::Now();
	REQUIRE(window.Set_size({ .width = 640.0, .height = 480.0 }));
	const auto events = context.Pump_events();
	const auto after = Clock::Now();

	REQUIRE(events.size() == 1);
	CHECK(events[0].time >= before);
	CHECK(events[0].time <= after);
}

TEST_CASE("Wait_events: con y sin tiempo, da los eventos igual que Pump_events")
{
	Context context(headless);
	Window window(context, size_800x600);

	REQUIRE(window.Set_size({ .width = 640.0, .height = 480.0 }));
	const auto with_timeout = context.Wait_events(1ms);
	REQUIRE(with_timeout.size() == 1);
	CHECK(Size_of(with_timeout[0]) == Pixel_size{ 640, 480 });
	CHECK(context.Wait_events(1ms).empty());

	REQUIRE(window.Set_size({ .width = 1280.0, .height = 720.0 }));
	const auto without_timeout = context.Wait_events();
	REQUIRE(without_timeout.size() == 1);
	CHECK(Size_of(without_timeout[0]) == Pixel_size{ 1280, 720 });
	CHECK(context.Wait_events().empty());
}

TEST_CASE("Wait_events: un tiempo negativo cuenta como cero y no es un error")
{
	// Pasa al restar dos instantes cuando el plazo ya ha vencido. GLFW no lo admite.
	Context context(headless);
	std::vector<std::string> messages;
	Log::Set_sink([&messages](Log::Level, const std::string_view _message) { messages.emplace_back(_message); });
	const bool is_empty = context.Wait_events(-5ms).empty();
	Log::Set_sink({});

	CHECK(is_empty);
	CHECK(messages.empty());
}

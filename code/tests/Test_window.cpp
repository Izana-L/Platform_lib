#include <doctest/doctest.h>
#include <chrono>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <Platform/Clock.hpp>
#include <Platform/Context.hpp>
#include <Platform/Event.hpp>
#include <Platform/Log.hpp>
#include <Platform/Window.hpp>
#include "glfw/Glfw_config.hpp"

using namespace Platform;

static_assert(!std::is_copy_constructible_v<Window> && !std::is_copy_assignable_v<Window>);
static_assert(!std::is_move_constructible_v<Window> && !std::is_move_assignable_v<Window>);

// Todas usan Headless, donde la escala siempre es 1. Con otra escala, cerrar con la X o
// minimizar, se prueba a mano con el sandbox.
namespace
{
	const Context_options headless{ .backend = Display_backend::Headless };
	const Window_options size_800x600{ .size = { .width = 800.0, .height = 600.0 } };

	constexpr double infinity = std::numeric_limits<double>::infinity();
	constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();

	// El ancho y el alto fallan por separado, para que haya que comprobar los dos.
	constexpr Logical_size invalid_sizes[] = {
		{ .width = 0.0, .height = 480.0 },          { .width = 640.0, .height = 0.0 },
		{ .width = -640.0, .height = 480.0 },       { .width = 640.0, .height = -480.0 },
		{ .width = 1e10, .height = 480.0 },         { .width = 640.0, .height = 1e10 },
		{ .width = infinity, .height = 480.0 },     { .width = 640.0, .height = infinity },
		{ .width = not_a_number, .height = 480.0 }, { .width = 640.0, .height = not_a_number },
	};
}

TEST_CASE("Window: se abre con el tamaño pedido")
{
	Context context(headless);
	const Window window(context, size_800x600);

	CHECK(window.Get_pixel_size() == Pixel_size{ 800, 600 });
	CHECK(window.Get_scale() == 1.0);
	CHECK(window.Get_logical_size().width == 800.0);
	CHECK(window.Get_logical_size().height == 600.0);
}

TEST_CASE("Window: con un tamaño que no es válido lanza una excepción")
{
	Context context(headless);
	for (const Logical_size& size : invalid_sizes)
	{
		CAPTURE(size.width);
		CAPTURE(size.height);
		CHECK_THROWS_AS(Window(context, { .size = size }), std::invalid_argument);
	}

	// El Context sigue sirviendo.
	CHECK_NOTHROW(Window(context, size_800x600));
}

TEST_CASE("Window: al destruirla se puede abrir otra con el mismo Context")
{
	Context context(headless);
	{
		const Window window(context, size_800x600);
	}
	const Window window(context, { .size = { .width = 640.0, .height = 480.0 } });
	CHECK(window.Get_pixel_size() == Pixel_size{ 640, 480 });
}

TEST_CASE("Window: hay dónde dibujar antes de Show(), para preparar el primer frame")
{
	Context context(headless);
	Window window(context, size_800x600);
	CHECK(window.Has_drawable_area());

	window.Show();
	CHECK(window.Has_drawable_area());
}

TEST_CASE("Window: Set_size cambia el tamaño")
{
	Context context(headless);
	Window window(context, size_800x600);

	CHECK(window.Set_size({ .width = 640.0, .height = 480.0 }));
	CHECK(window.Get_pixel_size() == Pixel_size{ 640, 480 });
}

TEST_CASE("Window: Set_size redondea al píxel más cercano")
{
	// Al multiplicar por la escala pueden salir cuentas como 639,9999: no se pierde un píxel.
	Context context(headless);
	Window window(context, size_800x600);

	CHECK(window.Set_size({ .width = 639.9999, .height = 480.0001 }));
	CHECK(window.Get_pixel_size() == Pixel_size{ 640, 480 });
}

TEST_CASE("Window: Set_size con un tamaño que no es válido devuelve false y no cambia nada")
{
	Context context(headless);
	Window window(context, size_800x600);

	for (const Logical_size& size : invalid_sizes)
	{
		CAPTURE(size.width);
		CAPTURE(size.height);
		CHECK_FALSE(window.Set_size(size));
		CHECK(window.Get_pixel_size() == Pixel_size{ 800, 600 });
	}
}

TEST_CASE("Window: Set_title no falla por un error anterior que no es suyo")
{
	Context context(headless);
	Window window(context, size_800x600);
	CHECK(window.Set_title("ñ 日本 😀"));

	Log::Set_sink([](Log::Level, std::string_view) {}); // El error es a propósito: que no salga.
	glfwWindowHint(-1, 0);
	Log::Set_sink({});
	CHECK(window.Set_title("Otro título"));
}

// PENDIENTE: borra el #if 0 y su #endif cuando Context tenga Pump_events() y Wait_events().
// Aquí están las dos pruebas automáticas que pide el «Hecho cuando» de F1.
#if 0
namespace
{
	// El tamaño que lleva el evento, o -1 x -1 si no es un cambio de tamaño.
	Pixel_size Size_of(const Event& _event)
	{
		const auto* const resized = _event.Get_if<Window_resized>();
		return resized ? resized->size : Pixel_size{ -1, -1 };
	}
}

TEST_CASE("Window: dos cambios de tamaño entre dos Pump_events() dan un solo evento con el último")
{
	Context context(headless);
	Window window(context, size_800x600);
	CHECK(context.Pump_events().empty());

	window.Set_size({ .width = 640.0, .height = 480.0 });
	window.Set_size({ .width = 1280.0, .height = 720.0 });

	const auto events = context.Pump_events();
	REQUIRE(events.size() == 1);
	CHECK(Size_of(events[0]) == Pixel_size{ 1280, 720 });

	CHECK(context.Pump_events().empty());
}

TEST_CASE("Window: cambiar el tamaño al recorrer la lista no la altera, y sale en la siguiente")
{
	Context context(headless);
	Window window(context, size_800x600);
	window.Set_size({ .width = 640.0, .height = 480.0 });

	const auto events = context.Pump_events();
	REQUIRE(events.size() == 1);
	int visited = 0;
	for (const Event& event : events)
	{
		window.Set_size({ .width = 1280.0, .height = 720.0 });
		CHECK(Size_of(event) == Pixel_size{ 640, 480 });
		++visited;
	}
	CHECK(visited == 1);

	const auto next = context.Pump_events();
	REQUIRE(next.size() == 1);
	CHECK(Size_of(next[0]) == Pixel_size{ 1280, 720 });
}

TEST_CASE("Window: Wait_events() da los eventos igual que Pump_events()")
{
	Context context(headless);
	Window window(context, size_800x600);
	window.Set_size({ .width = 640.0, .height = 480.0 });

	const auto events = context.Wait_events(std::chrono::milliseconds(1));
	REQUIRE(events.size() == 1);
	CHECK(Size_of(events[0]) == Pixel_size{ 640, 480 });

	CHECK(context.Wait_events(std::chrono::milliseconds(1)).empty());
}

TEST_CASE("Window: Show() avisa de que la ventana tiene el foco")
{
	Context context(headless);
	Window window(context, size_800x600);
	window.Show();

	const auto events = context.Pump_events();
	REQUIRE(events.size() == 1);
	REQUIRE(events[0].Is<Window_focus_changed>());
	CHECK(events[0].Get_if<Window_focus_changed>()->focused);
}

TEST_CASE("Window: cada evento lleva el instante de Clock en que se recogió")
{
	Context context(headless);
	Window window(context, size_800x600);

	const auto before = Clock::Now();
	window.Set_size({ .width = 640.0, .height = 480.0 });
	const auto events = context.Pump_events();
	const auto after = Clock::Now();

	REQUIRE(events.size() == 1);
	CHECK(events[0].time >= before);
	CHECK(events[0].time <= after);
}
#endif

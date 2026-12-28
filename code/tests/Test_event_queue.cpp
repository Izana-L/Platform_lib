#include <doctest/doctest.h>
#include <chrono>
#include <cstdint>
#include <common/Event_queue.hpp>

using namespace Platform;
using Platform::detail::Event_queue;

namespace
{
	// Un instante cualquiera, distinto para cada número.
	std::chrono::steady_clock::time_point At(const int _milliseconds)
	{
		return std::chrono::steady_clock::time_point(std::chrono::milliseconds(_milliseconds));
	}

	Event Resized(const std::int32_t _width, const std::int32_t _height, const int _milliseconds = 0)
	{
		return { .time = At(_milliseconds), .data = Window_resized{ .size = { _width, _height } } };
	}

	Event Focus(const bool _focused)
	{
		return { .time = At(0), .data = Window_focus_changed{ .focused = _focused } };
	}

	Event Close()
	{
		return { .time = At(0), .data = Close_requested{} };
	}

	// El tamaño que lleva el evento, o -1 x -1 si no es un cambio de tamaño.
	Pixel_size Size_of(const Event& _event)
	{
		const auto* const resized = _event.Get_if<Window_resized>();
		return resized ? resized->size : Pixel_size{ -1, -1 };
	}
}

TEST_CASE("Event_queue: sin eventos devuelve una lista vacía")
{
	Event_queue queue;
	CHECK(queue.Swap().empty());
}

TEST_CASE("Event_queue: los eventos salen en orden, con sus datos y una sola vez")
{
	Event_queue queue;
	queue.Push(Focus(true));
	queue.Push(Resized(640, 480, 7));
	queue.Push(Close());

	const auto events = queue.Swap();
	REQUIRE(events.size() == 3);
	REQUIRE(events[0].Is<Window_focus_changed>());
	CHECK(events[0].Get_if<Window_focus_changed>()->focused);
	CHECK(Size_of(events[1]) == Pixel_size{ 640, 480 });
	CHECK(events[1].time == At(7));
	CHECK(events[2].Is<Close_requested>());

	// Dos veces: las listas se turnan, y los ya leídos podrían volver a la segunda.
	CHECK(queue.Swap().empty());
	CHECK(queue.Swap().empty());
}

TEST_CASE("Event_queue: varios cambios de tamaño seguidos quedan en el último, con su instante")
{
	Event_queue queue;
	queue.Push(Resized(640, 480, 1));
	queue.Push(Resized(800, 600, 2));
	queue.Push(Resized(1280, 720, 3));

	const auto events = queue.Swap();
	REQUIRE(events.size() == 1);
	CHECK(Size_of(events[0]) == Pixel_size{ 1280, 720 });
	CHECK(events[0].time == At(3));
}

TEST_CASE("Event_queue: con otro evento en medio, los cambios de tamaño no se juntan")
{
	Event_queue queue;
	queue.Push(Resized(640, 480));
	queue.Push(Close());
	queue.Push(Resized(800, 600));

	const auto events = queue.Swap();
	REQUIRE(events.size() == 3);
	CHECK(Size_of(events[0]) == Pixel_size{ 640, 480 });
	CHECK(events[1].Is<Close_requested>());
	CHECK(Size_of(events[2]) == Pixel_size{ 800, 600 });
}

TEST_CASE("Event_queue: los demás eventos seguidos no se juntan")
{
	Event_queue queue;
	queue.Push(Focus(false));
	queue.Push(Focus(true));

	const auto events = queue.Swap();
	REQUIRE(events.size() == 2);
	CHECK_FALSE(events[0].Get_if<Window_focus_changed>()->focused);
	CHECK(events[1].Get_if<Window_focus_changed>()->focused);
}

TEST_CASE("Event_queue: lo que llega al recorrer la lista no la altera y sale en la siguiente")
{
	Event_queue queue;
	queue.Push(Close());
	queue.Push(Resized(640, 480));

	const auto events = queue.Swap();
	REQUIRE(events.size() == 2);

	// Suficientes para que un vector tenga que crecer, y el primero del mismo tipo que el
	// último de la lista, que es con el que se juntaría si fuera la misma.
	int visited = 0;
	for (const Event& event : events)
	{
		queue.Push(Resized(800, 600));
		for (int count = 0; count < 100; ++count)
			queue.Push(Close());
		CHECK(event.Is<Close_requested>() == (visited == 0));
		++visited;
	}
	CHECK(visited == 2);
	CHECK(Size_of(events[1]) == Pixel_size{ 640, 480 });

	const auto next = queue.Swap();
	REQUIRE(next.size() == 202);
	CHECK(Size_of(next[0]) == Pixel_size{ 800, 600 });
}

TEST_CASE("Event_queue: Has_pending dice si hay algo esperando al próximo Swap")
{
	Event_queue queue;
	CHECK_FALSE(queue.Has_pending());

	queue.Push(Close());
	CHECK(queue.Has_pending());

	const auto events = queue.Swap();
	CHECK(events.size() == 1);
	CHECK_FALSE(queue.Has_pending());
}

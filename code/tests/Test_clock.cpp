#include <doctest/doctest.h>
#include <algorithm>
#include <chrono>
#include <thread>
#include <Platform/Clock.hpp>

namespace Clock = Platform::Clock;

TEST_CASE("Clock: da la misma hora que steady_clock")
{
	const auto before = std::chrono::steady_clock::now();
	const auto now = Clock::Now();
	const auto after = std::chrono::steady_clock::now();
	CHECK(now >= before);
	CHECK(now <= after);
}

TEST_CASE("Clock: nunca va hacia atrás")
{
	bool goes_back = false;
	auto previous = Clock::Now();
	for (int count = 0; count < 100'000; ++count)
	{
		const auto now = Clock::Now();
		goes_back = goes_back || now < previous;
		previous = now;
	}
	CHECK_FALSE(goes_back);
}

TEST_CASE("Clock: distingue instantes separados por menos de 1 ms")
{
	// El menor de muchos saltos: el sistema puede parar el hilo en medio de alguno.
	auto smallest_step = std::chrono::steady_clock::duration::max();
	auto previous = Clock::Now();
	for (int count = 0; count < 100'000; ++count)
	{
		const auto now = Clock::Now();
		if (now != previous)
			smallest_step = std::min(smallest_step, now - previous);
		previous = now;
	}
	CHECK(smallest_step < std::chrono::milliseconds(1));
}

TEST_CASE("Clock: todos los hilos ven el mismo reloj")
{
	std::chrono::steady_clock::time_point in_thread;

	const auto before = Clock::Now();
	std::jthread([&in_thread] { in_thread = Clock::Now(); }).join();
	const auto after = Clock::Now();

	CHECK(in_thread >= before);
	CHECK(in_thread <= after);
}

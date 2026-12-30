#include <doctest/doctest.h>
#include <algorithm>
#include <Platform/Event.hpp>

using namespace Platform;

TEST_CASE_TEMPLATE("Event: solo se reconoce como el tipo que lleva dentro", Type,
                   Window_resized, Window_scale_changed, Window_focus_changed, Close_requested)
{
	const Event event{ .data = Type{} };
	CHECK(event.Is<Type>());
	CHECK(event.Get_if<Type>() != nullptr);

	const bool is_type[] = { event.Is<Window_resized>(), event.Is<Window_scale_changed>(),
	                         event.Is<Window_focus_changed>(), event.Is<Close_requested>() };
	CHECK(std::ranges::count(is_type, true) == 1);

	const bool has_data[] = { event.Get_if<Window_resized>() != nullptr,
	                          event.Get_if<Window_scale_changed>() != nullptr,
	                          event.Get_if<Window_focus_changed>() != nullptr,
	                          event.Get_if<Close_requested>() != nullptr };
	CHECK(std::ranges::count(has_data, true) == 1);
}

TEST_CASE("Event: Get_if da los datos con los que se creó")
{
	const Event resized{ .data = Window_resized{ .size = { .width = 640, .height = 480 } } };
	REQUIRE(resized.Is<Window_resized>());
	CHECK(resized.Get_if<Window_resized>()->size.width == 640);
	CHECK(resized.Get_if<Window_resized>()->size.height == 480);

	const Event scaled{ .data = Window_scale_changed{ .scale = 1.5 } };
	REQUIRE(scaled.Is<Window_scale_changed>());
	CHECK(scaled.Get_if<Window_scale_changed>()->scale == 1.5);

	const Event focused{ .data = Window_focus_changed{ .focused = true } };
	REQUIRE(focused.Is<Window_focus_changed>());
	CHECK(focused.Get_if<Window_focus_changed>()->focused);
}

#include <doctest/doctest.h>
#include <string>
#include <string_view>
#include "windows/Utf16.hpp"

using Platform::detail::To_utf16;
using Platform::detail::To_utf8;

TEST_CASE("UTF-16: ñ, 日本 y un emoji van y vuelven igual")
{
	const std::string text = "ñ 日本 😀";
	const auto wide = To_utf16(text);
	REQUIRE(wide.has_value());
	CHECK(*wide == L"\u00F1 \u65E5\u672C \U0001F600");

	const auto back = To_utf8(*wide);
	REQUIRE(back.has_value());
	CHECK(*back == text);
}

TEST_CASE("UTF-16: un texto vacío no es un error")
{
	CHECK(To_utf16("") == std::wstring());
	CHECK(To_utf8(L"") == std::string());
}

TEST_CASE("UTF-16: un cero en medio no corta el texto")
{
	const std::string_view text("a\0b", 3);
	const auto wide = To_utf16(text);
	REQUIRE(wide.has_value());
	CHECK(wide->size() == 3);
	CHECK(To_utf8(*wide) == std::string(text));
}

TEST_CASE("UTF-16: un texto que no es válido es un error")
{
	CHECK_FALSE(To_utf16("\xF1").has_value());         // La ñ de Windows-1252
	CHECK_FALSE(To_utf16("abc\xE6\x97").has_value());  // 日 a medias

	const wchar_t half_emoji[] = { L'a', static_cast<wchar_t>(0xD83D), L'b' };
	CHECK_FALSE(To_utf8(std::wstring_view(half_emoji, 3)).has_value());
}

#include <cstdio>
#include "common/Console.hpp"

namespace Platform::detail
{
	void Write_to_console(const std::string_view _text)
	{
		std::fwrite(_text.data(), 1, _text.size(), stderr);
	}
}

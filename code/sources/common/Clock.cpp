#include <Platform/Clock.hpp>
#include <chrono>

namespace Platform::Clock
{
    std::chrono::steady_clock::time_point Now() noexcept
    {
        return std::chrono::steady_clock::now();
    }

}

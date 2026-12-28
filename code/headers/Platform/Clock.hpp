#pragma once
#include <chrono>

namespace Platform::Clock
{
    [[nodiscard]] std::chrono::steady_clock::time_point Now() noexcept;
}

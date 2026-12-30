#pragma once
#include <cstdint>
namespace Platform
{
    struct Pixel_size
    {
       std::int32_t width = 0;
       std::int32_t height = 0;
       bool operator==(const Pixel_size&) const = default;
    };
    struct Logical_size
    {
       double width = 0.0;
       double height = 0.0;
       bool operator==(const Logical_size&) const = default;
    };
}

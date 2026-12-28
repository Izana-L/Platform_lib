#pragma once
#include <Platform/Window_types.hpp>
#include <variant>
#include <chrono>
namespace Platform
{
    struct Window_resized
    {
       Pixel_size size;
    };
    struct Window_scale_changed
    {
        double scale = 1.0;
    };
    struct Window_focus_changed
    {
        bool focused = false;
    };
    struct Close_requested
    {

    };

    struct Event
    {
        std::chrono::steady_clock::time_point time{};
        std::variant<Window_resized, Window_scale_changed, Window_focus_changed, Close_requested> data;

        template <typename Type>
        [[nodiscard]] bool Is() const noexcept
        {
            return std::holds_alternative<Type>(data);
        }
        template <typename Type>
        [[nodiscard]] const Type* Get_if<Type>() const noexcept
        {
            return std::get_if<Type>(&data);
        }

    };
}

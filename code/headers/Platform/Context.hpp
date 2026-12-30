#pragma once

#include <cstdint>
#include <string>
#include <memory>
#include <span>
#include <chrono>
#include <Platform/Event.hpp>
namespace Platform::detail
{
    struct Vulkan_access;
}
namespace Platform
{

    enum class Display_backend : std::uint8_t
    {
        Automatic,
        Windows,
        X11,
        Wayland,
        Headless
    };
    struct Context_options
    {
        std::string app_id{};
        Display_backend backend = Display_backend::Automatic;
    };
    class Context
    {
    public:
        explicit Context(const Context_options& _options = {});
        Context(const Context&) = delete;
        ~Context();

       [[nodiscard]] std::span<const Event> Pump_events();
       [[nodiscard]] std::span<const Event> Wait_events();
       [[nodiscard]] std::span<const Event> Wait_events(std::chrono::duration<double> _timeout);
       [[nodiscard]] Display_backend Get_display_backend() const;
    private:
        friend struct detail::Vulkan_access;
        friend class Window;
        struct Impl;
        std::unique_ptr<Impl> impl;
    };
}

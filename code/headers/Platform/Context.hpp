#pragma once

#include <cstdint>
#include <string>
#include <memory>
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

    private:
        friend class Window;
        struct Impl;
        std::unique_ptr<Impl> impl;
    };
}

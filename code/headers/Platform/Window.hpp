#pragma once

#include <memory>
#include <string>
#include <Platform/Window_types.hpp>
namespace Platform::detail
{
    struct Vulkan_access;
}
namespace Platform
{
    class Context;

    struct Window_options
    {
        std::string title{};
        Logical_size size{ .width = 1280.0, .height = 720.0 };
        bool resizable = true;
        bool decorated = true;
    };


    class Window
    {
    public:

        explicit Window(Context& _context, const Window_options& _options = {});
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;
        ~Window();

        void Show();
        bool Set_title(const std::string& _title);
        bool Set_size(Logical_size _size);

        [[nodiscard]] Pixel_size Get_pixel_size() const;
        [[nodiscard]] Logical_size Get_logical_size() const;
        [[nodiscard]] double Get_scale() const;
        [[nodiscard]] bool Has_drawable_area() const;

    private:
        friend struct detail::Vulkan_access;
        struct Impl;
        std::unique_ptr<Impl> impl;
    };
}

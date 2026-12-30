#include <Platform/Window.hpp>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <Platform/Clock.hpp>
#include <Platform/Event.hpp>
#include "common/Event_queue.hpp"
#include "glfw/Context_impl.hpp"
#include "glfw/Glfw_config.hpp"
#include "glfw/Window_impl.hpp"

namespace
{
    using Platform::Event;
    using Platform::detail::Event_queue;

    bool Is_wayland() noexcept
    {
        return glfwGetPlatform() == GLFW_PLATFORM_WAYLAND;
    }


    std::optional<int> To_glfw_length(const double _length) noexcept
    {
        constexpr double max_length = std::numeric_limits<std::int16_t>::max();
        const double rounded = std::round(_length);
        if (rounded >= 1.0 && rounded <= max_length)
            return static_cast<int>(rounded);
        return std::nullopt;
    }

    void Push_event(GLFWwindow* const _handle, const decltype(Event::data)& _data)
    {
        auto* const queue = static_cast<Event_queue*>(glfwGetWindowUserPointer(_handle));
        queue->Push({ .time = Platform::Clock::Now(), .data = _data });
    }

    void On_close(GLFWwindow* const _handle)
    {
        Push_event(_handle, Platform::Close_requested{});
    }

    void On_framebuffer_size(GLFWwindow* const _handle, const int _width, const int _height)
    {
        Push_event(_handle, Platform::Window_resized{ .size = { .width = _width, .height = _height } });
    }

    void On_content_scale(GLFWwindow* const _handle, const float _scale_x, float)
    {
        Push_event(_handle, Platform::Window_scale_changed{ .scale = static_cast<double>(_scale_x) });
    }

    void On_focus(GLFWwindow* const _handle, const int _focused)
    {
        Push_event(_handle, Platform::Window_focus_changed{ .focused = _focused == GLFW_TRUE });
    }
}

namespace Platform
{
    Window::Window(Context& _context, const Window_options& _options)
        : impl(std::make_unique<Impl>())
    {
        _context.impl->Check_thread();
        const auto width = To_glfw_length(_options.size.width);
        const auto height = To_glfw_length(_options.size.height);
        if (!width || !height)
            throw std::invalid_argument("Invalid window size: width and height must be between 1 and 32767");

        glfwDefaultWindowHints();
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API); // Sin OpenGL: dibuja Vulkan.
        glfwWindowHint(GLFW_RESIZABLE, _options.resizable);
        glfwWindowHint(GLFW_DECORATED, _options.decorated);


        glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);


        glfwWindowHint(GLFW_VISIBLE, Is_wayland());

        const std::string& app_id = _context.impl->app_id;
        glfwWindowHintString(GLFW_WAYLAND_APP_ID, app_id.c_str());
        glfwWindowHintString(GLFW_X11_CLASS_NAME, app_id.c_str());
        glfwWindowHintString(GLFW_X11_INSTANCE_NAME, app_id.c_str());

        glfwGetError(nullptr); // Descarta un error anterior, para no culparlo de este fallo.
        impl->handle = glfwCreateWindow(*width, *height, _options.title.c_str(), nullptr, nullptr);
        if (impl->handle == nullptr)
        {
            const char* description = nullptr;
            glfwGetError(&description);
            if (description == nullptr)
                description = "unknown error";
            throw std::runtime_error(std::string("Failed to create window: ") + description);
        }

        glfwSetWindowUserPointer(impl->handle, &_context.impl->event_queue);
        glfwSetWindowCloseCallback(impl->handle, On_close);
        glfwSetFramebufferSizeCallback(impl->handle, On_framebuffer_size);
        glfwSetWindowContentScaleCallback(impl->handle, On_content_scale);
        glfwSetWindowFocusCallback(impl->handle, On_focus);
    }

    Window::~Window()
    {
        glfwDestroyWindow(impl->Get_handle());
    }

    void Window::Show()
    {
        glfwShowWindow(impl->Get_handle());
    }

    bool Window::Set_title(const std::string& _title)
    {
        glfwGetError(nullptr);
        glfwSetWindowTitle(impl->Get_handle(), _title.c_str());
        return glfwGetError(nullptr) == GLFW_NO_ERROR;
    }

    bool Window::Set_size(const Logical_size _size)
    {
        // En Windows y X11 GLFW mide en píxeles; en Wayland, en unidades lógicas.
        const double factor = Is_wayland() ? 1.0 : Get_scale();
        const auto width = To_glfw_length(_size.width * factor);
        const auto height = To_glfw_length(_size.height * factor);
        if (!width || !height)
            return false;

        glfwSetWindowSize(impl->Get_handle(), *width, *height);
        return true;
    }

    Pixel_size Window::Get_pixel_size() const
    {
        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(impl->Get_handle(), &width, &height);
        return { .width = width, .height = height };
    }

    Logical_size Window::Get_logical_size() const
    {
        const Pixel_size pixels = Get_pixel_size();
        const double scale = Get_scale();
        return { .width = pixels.width / scale, .height = pixels.height / scale };
    }

    double Window::Get_scale() const
    {
        // GLFW da una por eje, pero son iguales.
        float scale = 1.0f;
        glfwGetWindowContentScale(impl->Get_handle(), &scale, nullptr);
        return static_cast<double>(scale);
    }

    bool Window::Has_drawable_area() const
    {
        if (glfwGetWindowAttrib(impl->Get_handle(), GLFW_ICONIFIED) == GLFW_TRUE)
            return false;
        const Pixel_size size = Get_pixel_size();
        return size.width > 0 && size.height > 0;
    }
}

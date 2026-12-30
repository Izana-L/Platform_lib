#include "Platform/Log.hpp"
#include <Platform/Context.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <algorithm>
#include "glfw/Context_impl.hpp"
#include <glfw/Glfw_config.hpp>
namespace
{
    bool context_exists = false;
    void On_glfw_error(int _code, const char* _description)
    {
        std::string message = std::string("GLFW: ") + _description;
        if (_code == GLFW_FEATURE_UNAVAILABLE)
            Platform::Log::Debug(message);
        else
            Platform::Log::Error(message);
    }
    int To_glfw_platform(const Platform::Display_backend _backend) noexcept
    {
    	switch (_backend)
    	{
    		case Platform::Display_backend::Automatic: return GLFW_ANY_PLATFORM;
    		case Platform::Display_backend::Windows: return GLFW_PLATFORM_WIN32;
    		case Platform::Display_backend::X11: return GLFW_PLATFORM_X11;
    		case Platform::Display_backend::Wayland: return GLFW_PLATFORM_WAYLAND;
    		case Platform::Display_backend::Headless: return GLFW_PLATFORM_NULL;
    	}
    	return GLFW_ANY_PLATFORM;
    }
    Platform::Display_backend To_Display_backend(const int _Platform) noexcept
    {
    	switch (_Platform)
    	{
    		case GLFW_ANY_PLATFORM: return Platform::Display_backend::Automatic;
    		case GLFW_PLATFORM_WIN32: return Platform::Display_backend::Windows;
    		case GLFW_PLATFORM_X11: return Platform::Display_backend::X11;
    		case GLFW_PLATFORM_WAYLAND: return Platform::Display_backend::Wayland;
    		case GLFW_PLATFORM_NULL: return Platform::Display_backend::Headless;
    	}
    	return Platform::Display_backend::Automatic;
    }
}
namespace Platform
{
    Context::Context(const Context_options& _options)
    {
        if (context_exists) throw std::logic_error("Only one Context can exist at a time");
        impl = std::make_unique<Impl>();
        impl->app_id = _options.app_id;
        glfwSetErrorCallback(On_glfw_error);
        glfwInitHint(GLFW_PLATFORM,To_glfw_platform(_options.backend));
        if (glfwInit() != GLFW_TRUE)
        {
        	const char* description = nullptr;
        	glfwGetError(&description);
        	if (description == nullptr)
        		description = "unknown error";
        	throw std::runtime_error(std::string("Failed to initialize GLFW: ") + description);
        }
        context_exists = true;
    }
    Context::~Context()
    {
        impl->Check_thread();
        glfwTerminate();
        context_exists = false;
    }
    std::span<const Event> Context::Pump_events()
    {
        impl->Check_thread();
        glfwPollEvents();
        return impl->event_queue.Swap();
    }
    std::span<const Event> Context::Wait_events()
    {
        impl->Check_thread();
        if (impl->event_queue.Has_pending())
            glfwPollEvents();
        else
            glfwWaitEvents();
        return impl->event_queue.Swap();
    }
    std::span<const Event> Context::Wait_events(std::chrono::duration<double> _timeout)
    {
        impl->Check_thread();
        if (impl->event_queue.Has_pending())
            glfwPollEvents();
        else
            glfwWaitEventsTimeout(std::max(0.0, _timeout.count()));
        return impl->event_queue.Swap();
    }
    Display_backend Context::Get_display_backend() const
    {
        impl->Check_thread();
        return To_Display_backend(glfwGetPlatform());
    }
}

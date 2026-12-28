#include "Platform/Log.hpp"
#include <Platform/Context.hpp>
#include <memory>
#include <stdexcept>
#include <string>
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
}
namespace Platform
{
    Context::Context(const Context_options& _options)
    {
        if (context_exists) throw std::logic_error("There is a Context a lived, delete the old Context");
        impl = std::make_unique<Impl>();
        impl->app_id = _options.app_id;
        glfwSetErrorCallback(On_glfw_error);
        glfwInitHint(GLFW_PLATFORM,To_glfw_platform(_options.backend));
        if (glfwInit() != GLFW_TRUE)
        {
        	const char* description = nullptr;
        	glfwGetError(&description);
        	if (description == nullptr)
        		description = "unknown problem";
        	throw std::runtime_error(std::string("GLFW  try to inicializate but : ") + description);
        }
        context_exists = true;
    }
    Context::~Context()
    {
        glfwTerminate();
        context_exists = false;
    }
}

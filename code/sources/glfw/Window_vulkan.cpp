

#include <vulkan/vulkan.h>
#include <Platform/Window_vulkan.hpp>
#include <glfw/Glfw_config.hpp>
#include <glfw/Window_impl.hpp>
#include <glfw/Context_impl.hpp>


namespace Platform::detail
{
    struct Vulkan_access
    {
        static const Context::Impl& Get_impl(const Context& _context)
        {
            return *_context.impl;
        }
        static const Window::Impl& Get_impl(const Window& _window)
        {
            return *_window.impl;
        }
    };
}
namespace Platform
{
    std::span<const char* const> Get_vulkan_extensions(const Context& _context)
    {
        detail::Vulkan_access::Get_impl(_context).Check_thread();
        std::uint32_t count = 0;
        const char** const names = glfwGetRequiredInstanceExtensions(&count);
        return { names, count };
    }

    bool Can_present(const Context& _context, VkInstance _instance, VkPhysicalDevice _gpu,
                                   std::uint32_t _queue_family)
    {
        detail::Vulkan_access::Get_impl(_context).Check_thread();
        return glfwGetPhysicalDevicePresentationSupport(_instance, _gpu, _queue_family) == GLFW_TRUE;
    }
    std::expected<VkSurfaceKHR, std::int32_t> Create_vulkan_surface(const Window& _window, VkInstance _instance)
    {
        GLFWwindow* window_handle = detail::Vulkan_access::Get_impl(_window).Get_handle();
        VkSurfaceKHR vulkan_surface = VK_NULL_HANDLE;
        VkResult vulkan_result = glfwCreateWindowSurface(_instance, window_handle, nullptr, &vulkan_surface);
        if (vulkan_result != VK_SUCCESS)
        {
            return std::unexpected(static_cast<std::int32_t>(vulkan_result));
        }
        return vulkan_surface;
    }
}

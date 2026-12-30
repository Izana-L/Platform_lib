#pragma once

#include <cstdint>
#include <expected>
#include <span>


typedef struct VkInstance_T*       VkInstance;
typedef struct VkPhysicalDevice_T* VkPhysicalDevice;
typedef struct VkSurfaceKHR_T*     VkSurfaceKHR;

namespace Platform
{

    class Context;
    class Window;

    [[nodiscard]] std::span<const char* const> Get_vulkan_extensions(const Context& _context);

    [[nodiscard]] bool Can_present(const Context& _context, VkInstance _instance, VkPhysicalDevice _gpu,
                                   std::uint32_t _queue_family);
    [[nodiscard]] std::expected<VkSurfaceKHR, std::int32_t> Create_vulkan_surface(const Window& _window, VkInstance _instance);

}

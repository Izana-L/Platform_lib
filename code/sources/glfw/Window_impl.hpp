#pragma once

#include <cassert>
#include <thread>
#include <Platform/Window.hpp>
#include "glfw/Glfw_config.hpp"

namespace Platform
{
    struct Window::Impl
    {
        GLFWwindow* handle = nullptr;
        std::thread::id owner_thread = std::this_thread::get_id();

        [[nodiscard]] GLFWwindow* Get_handle() const noexcept
        {
            assert(std::this_thread::get_id() == owner_thread && "Window must only be used from the thread that created it");
            return handle;
        }
    };
}

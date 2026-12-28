#pragma once


#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

static_assert(GLFW_VERSION_MAJOR == 3 && GLFW_VERSION_MINOR >= 4, "Glfw_config.hpp: GLFW 3.4 or later is required, use the one in lib/glfw");

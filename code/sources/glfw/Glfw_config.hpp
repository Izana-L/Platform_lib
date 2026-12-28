#pragma once

// Header PRIVADO: el único punto de entrada a GLFW. Lo incluyen los .cpp de
// code/sources/glfw y los tests. Nunca un header de code/headers.

// Sin esto, glfw3.h incluye la cabecera de OpenGL del sistema.
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

// La 3.4 es la primera que permite elegir entre Wayland, X11 y sin pantalla (GLFW_PLATFORM).
static_assert(GLFW_VERSION_MAJOR == 3 && GLFW_VERSION_MINOR >= 4, "Glfw_config.hpp: GLFW 3.4 or later is required, use the one in lib/glfw");

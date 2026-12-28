// Test de aislamiento de GLFW, windows.h y Vulkan.
// No se ejecuta: basta con que compile. Su target solo enlaza Platform, igual que un
// proyecto que use Platform de librería, y comprueba que a ese proyecto no le llegan:
//
//   1. El target Platform no le pasa las rutas de GLFW ni de Vulkan: si un header público
//      los incluye, aquí no se encuentran y no compila.
//   2. Si están instalados en el sistema sí se encuentran, y entonces lo detecta el #if.
//      Lo mismo con windows.h, que en Windows siempre está.
//
// El test Platform_umbrella_complete asegura que Platform.hpp los incluye todos.

#include <Platform/Platform.hpp>

#if defined(_WINDOWS_) || defined(GLFW_VERSION_MAJOR) || defined(VK_HEADER_VERSION)
#error "Un header publico de Platform incluye windows.h, GLFW o Vulkan."
#endif

#include <doctest/doctest.h>
#include <vulkan/vulkan.h>
#include "glfw/Glfw_config.hpp"

// Comprueba que las bibliotecas de lib/ se han compilado y son las que tocan.

TEST_CASE("GLFW: la biblioteca enlazada es la de las cabeceras")
{
	int major = 0;
	int minor = 0;
	int revision = 0;
	glfwGetVersion(&major, &minor, &revision);
	CHECK(major == GLFW_VERSION_MAJOR);
	CHECK(minor == GLFW_VERSION_MINOR);
	CHECK(revision == GLFW_VERSION_REVISION);
}

TEST_CASE("GLFW: arranca sin pantalla")
{
	glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_NULL);
	REQUIRE(glfwInit() == GLFW_TRUE);
	CHECK(glfwGetPlatform() == GLFW_PLATFORM_NULL);
	glfwTerminate();
}

TEST_CASE("Vulkan: las cabeceras son las de lib/")
{
	CHECK(VK_HEADER_VERSION_COMPLETE == VK_MAKE_API_VERSION(0, 1, 4, 370));
}

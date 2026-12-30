#include <doctest/doctest.h>
#include <cstdint>
#include <span>
#include <string_view>
#include <vulkan/vulkan.h>
#include <Platform/Context.hpp>
#include <Platform/Log.hpp>
#include <Platform/Window.hpp>
#include <Platform/Window_vulkan.hpp>
#include "glfw/Glfw_config.hpp"

using namespace Platform;

// Necesitan un driver de Vulkan: sin él fallan, no se saltan. Donde no hay tarjeta gráfica, como en
// el CI, sirve el de Mesa por software (paquete mesa-vulkan-drivers). Están en linux/ porque los
// drivers de Windows no suelen traer VK_EXT_headless_surface, la superficie sin pantalla.
namespace
{
	const Context_options headless{ .backend = Display_backend::Headless };

	// Ni la biblioteca ni las pruebas enlazan Vulkan: cada función se pide por su nombre.
	template <typename Function>
	Function Load(const VkInstance _instance, const char* const _name)
	{
		const auto function = reinterpret_cast<Function>(glfwGetInstanceProcAddress(_instance, _name));
		REQUIRE_MESSAGE(function != nullptr, _name);
		return function;
	}

	// Una instancia con las extensiones que se le pidan. Se destruye sola.
	class Test_instance
	{
	public:
		explicit Test_instance(const std::span<const char* const> _extensions)
		{
			const VkInstanceCreateInfo info{
				.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
				.pNext = nullptr,
				.flags = 0,
				.pApplicationInfo = nullptr,
				.enabledLayerCount = 0,
				.ppEnabledLayerNames = nullptr,
				.enabledExtensionCount = static_cast<std::uint32_t>(_extensions.size()),
				.ppEnabledExtensionNames = _extensions.data(),
			};
			const auto create = Load<PFN_vkCreateInstance>(nullptr, "vkCreateInstance");
			REQUIRE(create(&info, nullptr, &handle) == VK_SUCCESS);
		}
		~Test_instance() { Load<PFN_vkDestroyInstance>(handle, "vkDestroyInstance")(handle, nullptr); }

		Test_instance(const Test_instance&) = delete;
		Test_instance& operator=(const Test_instance&) = delete;

		VkInstance handle = VK_NULL_HANDLE;
	};
}

TEST_CASE("Create_vulkan_surface: con las extensiones de Get_vulkan_extensions crea la superficie")
{
	Context context(headless);
	const Window window(context);

	const auto extensions = Get_vulkan_extensions(context);
	REQUIRE_FALSE(extensions.empty()); // Vacío: no hay Vulkan o ningún driver.
	const Test_instance instance(extensions);

	const auto surface = Create_vulkan_surface(window, instance.handle);
	REQUIRE(surface.has_value());
	CHECK(*surface != VK_NULL_HANDLE);
	Load<PFN_vkDestroySurfaceKHR>(instance.handle, "vkDestroySurfaceKHR")(instance.handle, *surface, nullptr);
}

TEST_CASE("Create_vulkan_surface: si la instancia no tiene las extensiones, el error es el VkResult")
{
	Context context(headless);
	const Window window(context);
	const Test_instance instance({});

	Log::Set_sink([](Log::Level, std::string_view) {}); // El error es a propósito: que no salga.
	const auto surface = Create_vulkan_surface(window, instance.handle);
	Log::Set_sink({});

	REQUIRE_FALSE(surface.has_value());
	CHECK(surface.error() == VK_ERROR_EXTENSION_NOT_PRESENT);
}

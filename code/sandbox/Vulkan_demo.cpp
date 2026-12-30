#include "Vulkan_demo.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <format>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <vector>
#include <volk.h> // Trae las cabeceras de Vulkan, y sus funciones se cargan al ejecutar.
#include <Platform/Event.hpp>
#include <Platform/Log.hpp>
#include <Platform/Window.hpp>
#include <Platform/Window_vulkan.hpp>

namespace
{
	constexpr const char* validation_layer = "VK_LAYER_KHRONOS_validation";
	constexpr VkClearColorValue background{ .float32 = { 0.05f, 0.25f, 0.45f, 1.0f } };

	void Check(const VkResult _result, const std::string_view _what)
	{
		if (_result != VK_SUCCESS)
			throw std::runtime_error(std::format("{} ha fallado (VkResult {})", _what, static_cast<int>(_result)));
	}

	// Las listas de Vulkan se piden en dos llamadas: la primera da la cantidad y la segunda, los datos.
	// Si la lista crece entre las dos, Vulkan responde VK_INCOMPLETE y se vuelve a empezar.
	template <typename Type, typename Function, typename... Arguments>
	std::vector<Type> Get_list(const Function _function, const Arguments... _arguments)
	{
		std::vector<Type> list;
		std::uint32_t count = 0;
		VkResult result = VK_INCOMPLETE;
		while (result == VK_INCOMPLETE)
		{
			Check(_function(_arguments..., &count, nullptr), "Pedir una lista a Vulkan");
			list.resize(count);
			result = _function(_arguments..., &count, list.data());
		}
		Check(result, "Pedir una lista a Vulkan");
		list.resize(count);
		return list;
	}

	// Los avisos de las capas de validación, a Log.
	VKAPI_ATTR VkBool32 VKAPI_CALL On_vulkan_message(const VkDebugUtilsMessageSeverityFlagBitsEXT _severity,
	                                                 VkDebugUtilsMessageTypeFlagsEXT,
	                                                 const VkDebugUtilsMessengerCallbackDataEXT* const _data, void*)
	{
		const auto level = _severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT ? Platform::Log::Level::Error
		                                                                              : Platform::Log::Level::Warning;
		Platform::Log::Write(level, std::format("Vulkan: {}", _data->pMessage));
		return VK_FALSE; // VK_TRUE haría fallar la llamada que ha provocado el aviso.
	}

	// Cuanto más alto, mejor.
	int Rank(const VkPhysicalDeviceType _type) noexcept
	{
		switch (_type)
		{
			case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: return 4;
			case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: return 3;
			case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU: return 2;
			default: return 1; // Por software o desconocida.
		}
	}

	class Renderer
	{
	public:
		Renderer(const Platform::Context& _context, const Platform::Window& _window)
			: context(_context), window(_window)
		{
			// Si un constructor lanza una excepción, C++ no llama al destructor: hay que limpiar aquí.
			try
			{
				Create_instance();
				Create_surface(); // Antes que la GPU: hay que elegir una que pueda presentar en ella.
				Choose_gpu();
				Create_device();
				Create_frame_objects();
			}
			catch (...)
			{
				Destroy();
				throw;
			}
		}
		~Renderer() { Destroy(); }

		Renderer(const Renderer&) = delete;
		Renderer& operator=(const Renderer&) = delete;

		// Solo lo anota. El swapchain se rehace justo antes de dibujar.
		void Request_new_swapchain() noexcept { needs_new_swapchain = true; }

		// Solo se puede llamar si la ventana tiene dónde dibujar.
		void Draw();

	private:
		// Lo que hay por cada imagen del swapchain.
		struct Swapchain_image
		{
			VkImage image = VK_NULL_HANDLE; // Es del swapchain: no se destruye.
			VkImageView view = VK_NULL_HANDLE;
			// «Ya está dibujada». Va una por imagen porque la presentación la usa sin decir cuándo acaba:
			// solo se sabe que está libre cuando el swapchain vuelve a dar la misma imagen.
			VkSemaphore drawn = VK_NULL_HANDLE;
		};

		void Create_instance();
		void Create_surface();
		void Choose_gpu();
		void Create_device();
		void Create_frame_objects();
		[[nodiscard]] bool Recreate_swapchain();

		[[nodiscard]] std::optional<std::uint32_t> Find_queue_family(VkPhysicalDevice _gpu) const;
		[[nodiscard]] VkSurfaceFormatKHR Choose_format() const;
		[[nodiscard]] VkPresentModeKHR Choose_present_mode() const;
		[[nodiscard]] VkExtent2D Choose_extent(const VkSurfaceCapabilitiesKHR& _capabilities) const;

		void Record_commands(const Swapchain_image& _target) const;
		void Change_layout(VkImage _image, VkImageLayout _from, VkImageLayout _to) const;

		void Destroy_swapchain() noexcept;
		void Destroy() noexcept;

		const Platform::Context& context;
		const Platform::Window& window;

		VkInstance instance = VK_NULL_HANDLE;
		VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
		VkSurfaceKHR surface = VK_NULL_HANDLE;

		VkPhysicalDevice gpu = VK_NULL_HANDLE; // No se destruye.
		std::uint32_t queue_family = 0;
		VkDevice device = VK_NULL_HANDLE;
		VkQueue queue = VK_NULL_HANDLE; // No se destruye: es del dispositivo.

		VkSwapchainKHR swapchain = VK_NULL_HANDLE;
		VkExtent2D swapchain_extent{};
		std::vector<Swapchain_image> swapchain_images;
		bool needs_new_swapchain = true;

		// Un solo juego, porque cada frame espera a que la GPU acabe el anterior.
		VkCommandPool command_pool = VK_NULL_HANDLE;
		VkCommandBuffer commands = VK_NULL_HANDLE; // Se destruye con command_pool.
		VkSemaphore image_available = VK_NULL_HANDLE;
		VkFence frame_finished = VK_NULL_HANDLE;
	};

	// ---- Instancia, capas de validación y mensajes ----

	void Renderer::Create_instance()
	{
		const auto window_extensions = Platform::Get_vulkan_extensions(context);
		if (window_extensions.empty())
			throw std::runtime_error("No hay Vulkan, o no puede presentar en este sistema de ventanas");
		std::vector<const char*> extensions(window_extensions.begin(), window_extensions.end());

		Check(volkInitialize(), "volkInitialize");

		const auto layers = Get_list<VkLayerProperties>(vkEnumerateInstanceLayerProperties);
		const bool has_validation = std::ranges::any_of(layers, [](const VkLayerProperties& _layer)
		{
			return std::string_view(_layer.layerName) == validation_layer;
		});
		if (has_validation)
		{
			Platform::Log::Info("Capas de validación: activadas");
			extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME); // La trae la propia capa.
		}
		else
			Platform::Log::Warning("Capas de validación: no están instaladas. Los errores de Vulkan no se verán");

		const VkDebugUtilsMessengerCreateInfoEXT messenger_info{
			.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
			.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT
			                 | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
			.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT
			             | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT
			             | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
			.pfnUserCallback = On_vulkan_message,
		};
		const VkApplicationInfo application{
			.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
			.pApplicationName = "Platform_Sandbox",
			.apiVersion = VK_API_VERSION_1_3,
		};
		const VkInstanceCreateInfo info{
			.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
			// El messenger no cubre la creación ni la destrucción de la instancia. Esto sí.
			.pNext = has_validation ? &messenger_info : nullptr,
			.pApplicationInfo = &application,
			.enabledLayerCount = has_validation ? 1u : 0u,
			.ppEnabledLayerNames = &validation_layer,
			.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size()),
			.ppEnabledExtensionNames = extensions.data(),
		};
		Check(vkCreateInstance(&info, nullptr, &instance), "vkCreateInstance");
		volkLoadInstance(instance);

		if (has_validation)
			Check(vkCreateDebugUtilsMessengerEXT(instance, &messenger_info, nullptr, &messenger),
			      "vkCreateDebugUtilsMessengerEXT");
	}

	// ---- Superficie, GPU, dispositivo y cola ----

	void Renderer::Create_surface()
	{
		const auto result = Platform::Create_vulkan_surface(window, instance);
		if (!result)
			throw std::runtime_error(std::format("Create_vulkan_surface ha fallado (VkResult {})", result.error()));
		surface = *result;
	}

	void Renderer::Choose_gpu()
	{
		int best_rank = 0;
		VkPhysicalDeviceProperties best{};
		for (const VkPhysicalDevice candidate : Get_list<VkPhysicalDevice>(vkEnumeratePhysicalDevices, instance))
		{
			VkPhysicalDeviceProperties properties{};
			vkGetPhysicalDeviceProperties(candidate, &properties);
			if (properties.apiVersion < VK_API_VERSION_1_3)
				continue;

			const auto extensions = Get_list<VkExtensionProperties>(vkEnumerateDeviceExtensionProperties, candidate, nullptr);
			const bool has_swapchain = std::ranges::any_of(extensions, [](const VkExtensionProperties& _extension)
			{
				return std::string_view(_extension.extensionName) == VK_KHR_SWAPCHAIN_EXTENSION_NAME;
			});
			const auto family = Find_queue_family(candidate);
			const int rank = Rank(properties.deviceType);
			if (has_swapchain && family && rank > best_rank)
			{
				gpu = candidate;
				queue_family = *family;
				best_rank = rank;
				best = properties;
			}
		}
		if (gpu == VK_NULL_HANDLE)
			throw std::runtime_error("Ninguna GPU sirve: hace falta Vulkan 1.3, VK_KHR_swapchain y poder presentar en la ventana");

		Platform::Log::Info(std::format("GPU: {} (Vulkan {}.{})", std::string_view(best.deviceName),
		                                VK_API_VERSION_MAJOR(best.apiVersion), VK_API_VERSION_MINOR(best.apiVersion)));
	}

	// Una familia que sepa las dos cosas, dibujar y presentar. Así basta con una cola.
	std::optional<std::uint32_t> Renderer::Find_queue_family(const VkPhysicalDevice _gpu) const
	{
		std::uint32_t count = 0;
		vkGetPhysicalDeviceQueueFamilyProperties(_gpu, &count, nullptr);
		std::vector<VkQueueFamilyProperties> families(count);
		vkGetPhysicalDeviceQueueFamilyProperties(_gpu, &count, families.data());

		for (std::uint32_t index = 0; index < count; ++index)
		{
			if ((families[index].queueFlags & VK_QUEUE_GRAPHICS_BIT) == 0)
				continue;
			// Can_present responde por el sistema de ventanas en general. Vulkan exige además preguntar
			// por esta superficie en concreto.
			if (!Platform::Can_present(context, instance, _gpu, index))
				continue;
			VkBool32 supported = VK_FALSE;
			Check(vkGetPhysicalDeviceSurfaceSupportKHR(_gpu, index, surface, &supported),
			      "vkGetPhysicalDeviceSurfaceSupportKHR");
			if (supported == VK_TRUE)
				return index;
		}
		return std::nullopt;
	}

	void Renderer::Create_device()
	{
		constexpr float priority = 1.0f;
		const VkDeviceQueueCreateInfo queue_info{
			.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
			.queueFamilyIndex = queue_family,
			.queueCount = 1,
			.pQueuePriorities = &priority,
		};
		// Las dos formas cortas de Vulkan 1.3. Toda GPU con 1.3 las tiene, pero hay que activarlas.
		VkPhysicalDeviceVulkan13Features features{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
			.synchronization2 = VK_TRUE,
			.dynamicRendering = VK_TRUE,
		};
		constexpr const char* swapchain_extension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
		const VkDeviceCreateInfo info{
			.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
			.pNext = &features,
			.queueCreateInfoCount = 1,
			.pQueueCreateInfos = &queue_info,
			.enabledExtensionCount = 1,
			.ppEnabledExtensionNames = &swapchain_extension,
		};
		Check(vkCreateDevice(gpu, &info, nullptr, &device), "vkCreateDevice");
		volkLoadDevice(device);
		vkGetDeviceQueue(device, queue_family, 0, &queue);
	}

	// ---- Swapchain y pintar la ventana ----

	void Renderer::Create_frame_objects()
	{
		const VkCommandPoolCreateInfo pool_info{
			.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
			.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, // Se graba otra vez en cada frame.
			.queueFamilyIndex = queue_family,
		};
		Check(vkCreateCommandPool(device, &pool_info, nullptr, &command_pool), "vkCreateCommandPool");

		const VkCommandBufferAllocateInfo commands_info{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = command_pool,
			.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = 1,
		};
		Check(vkAllocateCommandBuffers(device, &commands_info, &commands), "vkAllocateCommandBuffers");

		const VkSemaphoreCreateInfo semaphore_info{ .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
		Check(vkCreateSemaphore(device, &semaphore_info, nullptr, &image_available), "vkCreateSemaphore");

		const VkFenceCreateInfo fence_info{
			.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
			.flags = VK_FENCE_CREATE_SIGNALED_BIT, // Si no, el primer frame esperaría para siempre.
		};
		Check(vkCreateFence(device, &fence_info, nullptr, &frame_finished), "vkCreateFence");
	}

	VkSurfaceFormatKHR Renderer::Choose_format() const
	{
		const auto formats = Get_list<VkSurfaceFormatKHR>(vkGetPhysicalDeviceSurfaceFormatsKHR, gpu, surface);
		for (const VkSurfaceFormatKHR& format : formats)
		{
			const bool is_srgb = format.format == VK_FORMAT_B8G8R8A8_SRGB || format.format == VK_FORMAT_R8G8B8A8_SRGB;
			if (is_srgb && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
				return format;
		}
		return formats.at(0); // Siempre hay al menos uno.
	}

	VkPresentModeKHR Renderer::Choose_present_mode() const
	{
		const auto modes = Get_list<VkPresentModeKHR>(vkGetPhysicalDeviceSurfacePresentModesKHR, gpu, surface);
		if (std::ranges::contains(modes, VK_PRESENT_MODE_MAILBOX_KHR))
			return VK_PRESENT_MODE_MAILBOX_KHR;
		if (context.Get_display_backend() == Platform::Display_backend::Wayland)
			Platform::Log::Warning("No hay MAILBOX: con FIFO, el programa se puede congelar con la ventana minimizada");
		return VK_PRESENT_MODE_FIFO_KHR; // Existe siempre.
	}

	VkExtent2D Renderer::Choose_extent(const VkSurfaceCapabilitiesKHR& _capabilities) const
	{
		constexpr std::uint32_t chosen_by_program = 0xFFFFFFFF; // Lo que dice Wayland.
		if (_capabilities.currentExtent.width != chosen_by_program)
			return _capabilities.currentExtent;

		const Platform::Pixel_size size = window.Get_pixel_size();
		const VkExtent2D& min = _capabilities.minImageExtent;
		const VkExtent2D& max = _capabilities.maxImageExtent;
		return {
			.width = std::clamp(static_cast<std::uint32_t>(size.width), min.width, max.width),
			.height = std::clamp(static_cast<std::uint32_t>(size.height), min.height, max.height),
		};
	}

	// Devuelve false si ahora mismo no hay dónde dibujar. Entonces se queda pendiente.
	bool Renderer::Recreate_swapchain()
	{
		Check(vkDeviceWaitIdle(device), "vkDeviceWaitIdle"); // La GPU puede estar usando el anterior.

		const VkSurfaceFormatKHR format = Choose_format();
		const VkPresentModeKHR present_mode = Choose_present_mode();

		// Lo último antes de crearlo: en X11 la ventana puede cambiar de tamaño entre medias.
		VkSurfaceCapabilitiesKHR capabilities{};
		Check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu, surface, &capabilities),
		      "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");
		const VkExtent2D extent = Choose_extent(capabilities);
		if (extent.width == 0 || extent.height == 0)
			return false;

		// Una más que el mínimo, para no esperar al sistema en cada frame. Un máximo de 0 es «sin límite».
		std::uint32_t image_count = capabilities.minImageCount + 1;
		if (capabilities.maxImageCount != 0)
			image_count = std::min(image_count, capabilities.maxImageCount);

		const VkSwapchainCreateInfoKHR info{
			.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
			.surface = surface,
			.minImageCount = image_count,
			.imageFormat = format.format,
			.imageColorSpace = format.colorSpace,
			.imageExtent = extent,
			.imageArrayLayers = 1,
			.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
			.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
			.preTransform = capabilities.currentTransform,
			.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
			.presentMode = present_mode,
			.clipped = VK_TRUE,
			.oldSwapchain = swapchain, // Una ventana solo admite uno en uso: así el nuevo releva al anterior.
		};
		VkSwapchainKHR new_swapchain = VK_NULL_HANDLE;
		Check(vkCreateSwapchainKHR(device, &info, nullptr, &new_swapchain), "vkCreateSwapchainKHR");
		Destroy_swapchain();
		swapchain = new_swapchain;
		swapchain_extent = extent;

		// Vulkan puede crear más imágenes de las pedidas.
		for (const VkImage image : Get_list<VkImage>(vkGetSwapchainImagesKHR, device, swapchain))
		{
			Swapchain_image& target = swapchain_images.emplace_back(Swapchain_image{ .image = image });
			const VkImageViewCreateInfo view_info{
				.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
				.image = image,
				.viewType = VK_IMAGE_VIEW_TYPE_2D,
				.format = format.format,
				.subresourceRange = { .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 },
			};
			Check(vkCreateImageView(device, &view_info, nullptr, &target.view), "vkCreateImageView");

			const VkSemaphoreCreateInfo semaphore_info{ .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
			Check(vkCreateSemaphore(device, &semaphore_info, nullptr, &target.drawn), "vkCreateSemaphore");
		}

		needs_new_swapchain = false;
		Platform::Log::Info(std::format("Swapchain: {}x{}, {} imágenes, {}", extent.width, extent.height,
		                                swapchain_images.size(),
		                                present_mode == VK_PRESENT_MODE_MAILBOX_KHR ? "MAILBOX" : "FIFO"));
		return true;
	}

	void Renderer::Draw()
	{
		if (needs_new_swapchain && !Recreate_swapchain())
			return;

		// 1. Esperar a que la GPU acabe el frame anterior.
		constexpr std::uint64_t no_timeout = UINT64_MAX;
		Check(vkWaitForFences(device, 1, &frame_finished, VK_TRUE, no_timeout), "vkWaitForFences");

		// 2. Pedir una imagen. Con SUBOPTIMAL la da igualmente, así que se dibuja y se rehace después.
		std::uint32_t index = 0;
		const VkResult acquired = vkAcquireNextImageKHR(device, swapchain, no_timeout, image_available, VK_NULL_HANDLE, &index);
		if (acquired == VK_ERROR_OUT_OF_DATE_KHR || acquired == VK_SUBOPTIMAL_KHR)
			needs_new_swapchain = true;
		else
			Check(acquired, "vkAcquireNextImageKHR");
		if (acquired == VK_ERROR_OUT_OF_DATE_KHR)
			return;
		const Swapchain_image& target = swapchain_images[index];

		// 3. Grabar la orden de limpiarla con un color.
		Record_commands(target);

		// 4. Enviar la orden. El fence se apaga aquí y no antes: si no se llegara a enviar nada, el
		// siguiente frame esperaría para siempre.
		Check(vkResetFences(device, 1, &frame_finished), "vkResetFences");
		const VkSemaphoreSubmitInfo wait_info{
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = image_available,
			.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		};
		const VkSemaphoreSubmitInfo signal_info{
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = target.drawn,
			.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
		};
		const VkCommandBufferSubmitInfo commands_info{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
			.commandBuffer = commands,
		};
		const VkSubmitInfo2 submit_info{
			.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
			.waitSemaphoreInfoCount = 1,
			.pWaitSemaphoreInfos = &wait_info,
			.commandBufferInfoCount = 1,
			.pCommandBufferInfos = &commands_info,
			.signalSemaphoreInfoCount = 1,
			.pSignalSemaphoreInfos = &signal_info,
		};
		Check(vkQueueSubmit2(queue, 1, &submit_info, frame_finished), "vkQueueSubmit2");

		// 5. Presentar la imagen, cuando ya esté dibujada.
		const VkPresentInfoKHR present_info{
			.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &target.drawn,
			.swapchainCount = 1,
			.pSwapchains = &swapchain,
			.pImageIndices = &index,
		};
		const VkResult presented = vkQueuePresentKHR(queue, &present_info);
		if (presented == VK_ERROR_OUT_OF_DATE_KHR || presented == VK_SUBOPTIMAL_KHR)
			needs_new_swapchain = true;
		else
			Check(presented, "vkQueuePresentKHR");
	}

	void Renderer::Record_commands(const Swapchain_image& _target) const
	{
		const VkCommandBufferBeginInfo begin_info{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
			.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
		};
		Check(vkBeginCommandBuffer(commands, &begin_info), "vkBeginCommandBuffer");

		// UNDEFINED: lo que hubiera en la imagen da igual, porque se limpia entera.
		Change_layout(_target.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

		const VkRenderingAttachmentInfo color{
			.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
			.imageView = _target.view,
			.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, // Esto es lo que pinta el color.
			.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
			.clearValue = { .color = background },
		};
		const VkRenderingInfo rendering{
			.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
			.renderArea = { .extent = swapchain_extent },
			.layerCount = 1,
			.colorAttachmentCount = 1,
			.pColorAttachments = &color,
		};
		vkCmdBeginRendering(commands, &rendering);
		vkCmdEndRendering(commands); // Aquí en medio irán los triángulos del motor.

		Change_layout(_target.image, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
		Check(vkEndCommandBuffer(commands), "vkEndCommandBuffer");
	}

	// Una imagen tiene que estar en un formato interno para dibujar en ella y en otro para presentarla.
	void Renderer::Change_layout(const VkImage _image, const VkImageLayout _from, const VkImageLayout _to) const
	{
		const VkImageMemoryBarrier2 barrier{
			.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
			.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
			.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			// Presentar no necesita ningún acceso: de eso se encarga el semáforo.
			.dstAccessMask = _to == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR ? VK_ACCESS_2_NONE : VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
			.oldLayout = _from,
			.newLayout = _to,
			.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
			.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
			.image = _image,
			.subresourceRange = { .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .levelCount = 1, .layerCount = 1 },
		};
		const VkDependencyInfo dependency{
			.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
			.imageMemoryBarrierCount = 1,
			.pImageMemoryBarriers = &barrier,
		};
		vkCmdPipelineBarrier2(commands, &dependency);
	}

	// ---- Cierre ----

	void Renderer::Destroy_swapchain() noexcept
	{
		for (const Swapchain_image& target : swapchain_images)
		{
			vkDestroySemaphore(device, target.drawn, nullptr);
			vkDestroyImageView(device, target.view, nullptr);
		}
		swapchain_images.clear();
		vkDestroySwapchainKHR(device, swapchain, nullptr);
		swapchain = VK_NULL_HANDLE;
	}

	// Swapchain, dispositivo, superficie e instancia. Window y Context van después: son de quien creó el
	// Renderer. Destruir un objeto que no se llegó a crear no hace nada, salvo el dispositivo y la
	// instancia: sin ellos no hay ni funciones que llamar.
	void Renderer::Destroy() noexcept
	{
		if (device != VK_NULL_HANDLE)
		{
			vkDeviceWaitIdle(device);
			Destroy_swapchain();
			vkDestroyFence(device, frame_finished, nullptr);
			vkDestroySemaphore(device, image_available, nullptr);
			vkDestroyCommandPool(device, command_pool, nullptr);
			vkDestroyDevice(device, nullptr);
		}
		if (instance != VK_NULL_HANDLE)
		{
			vkDestroySurfaceKHR(instance, surface, nullptr);
			if (messenger != VK_NULL_HANDLE) // Sin las capas de validación, esta función no existe.
				vkDestroyDebugUtilsMessengerEXT(instance, messenger, nullptr);
			vkDestroyInstance(instance, nullptr);
		}
	}
}

int Run_vulkan_demo(const Platform::Display_backend _backend)
{
	using namespace std::chrono_literals;

	// Se destruyen al revés: primero el Renderer, luego la ventana y al final el Context.
	Platform::Context context({ .app_id = "Platform_Sandbox", .backend = _backend });
	Platform::Window window(context, { .title = "Platform_Sandbox: vulkan" });
	Renderer renderer(context, window);

	renderer.Draw();
	window.Show();

	while (true)
	{
		std::this_thread::sleep_for(16ms); // Unos 60 FPS, hasta que exista Frame_limiter (fase F5).

		const auto events = window.Has_drawable_area() ? context.Pump_events() : context.Wait_events(16ms);
		for (const Platform::Event& event : events)
		{
			if (event.Is<Platform::Close_requested>())
				return 0;
			if (event.Is<Platform::Window_resized>())
				renderer.Request_new_swapchain();
		}

		if (window.Has_drawable_area())
			renderer.Draw();
	}
}

// Platform_Sandbox: una demo por fase, para lo que hay que ver o tocar a mano.
//
//   Platform_Sandbox                    ejecuta la demo más reciente
//   Platform_Sandbox --demo=<nombre>    ejecuta esa
//   Platform_Sandbox --display=wayland  usa Wayland (si no se dice nada, el sistema de la sesión)
//   Platform_Sandbox --display=x11      usa X11
//
// Los argumentos se leen a mano hasta que exista Command_line (fase F7).

#include <exception>
#include <format>
#include <iterator>
#include <string>
#include <string_view>
#include <Platform/Platform.hpp>
#include "Vulkan_demo.hpp"

namespace
{
	struct Demo
	{
		std::string_view name;
		int (*run)(Platform::Display_backend _backend);
	};

	// F0: los cuatro niveles de Log. En Windows, las tildes y los emojis se tienen que ver bien.
	int Run_log_demo(Platform::Display_backend)
	{
		Platform::Log::Debug("Mensaje de depuración");
		Platform::Log::Info("Texto en UTF-8: ñ á € 日本 😀");
		Platform::Log::Warning("Aviso");
		Platform::Log::Error("Error de mentira: todo va bien");
		return 0;
	}

	std::string Describe(const Platform::Event& _event)
	{
		if (const auto* const resized = _event.Get_if<Platform::Window_resized>())
			return std::format("Window_resized: {}x{}", resized->size.width, resized->size.height);
		if (const auto* const scale_changed = _event.Get_if<Platform::Window_scale_changed>())
			return std::format("Window_scale_changed: {:g}", scale_changed->scale);
		if (const auto* const focus_changed = _event.Get_if<Platform::Window_focus_changed>())
			return std::format("Window_focus_changed: {}", focus_changed->focused);
		return "Close_requested";
	}

	std::string Describe(const Platform::Window& _window)
	{
		const Platform::Pixel_size pixels = _window.Get_pixel_size();
		const Platform::Logical_size logical = _window.Get_logical_size();
		return std::format("{}x{} píxeles, {:g}x{:g} lógicos, escala {:g}, {}",
		                   pixels.width, pixels.height, logical.width, logical.height, _window.Get_scale(),
		                   _window.Has_drawable_area() ? "se puede dibujar" : "no hay dónde dibujar");
	}

	// F1: la ventana y sus eventos, para lo que no se puede probar en Headless: cambiar el tamaño con
	// el ratón, minimizar, llevarla a una pantalla con otra escala y cerrar con la X. Sin tocarla, el
	// programa duerme. No dibuja nada, así que en Wayland no se ve: allí hace falta --display=x11.
	int Run_window_demo(const Platform::Display_backend _backend)
	{
		Platform::Context context({ .app_id = "Platform_Sandbox", .backend = _backend });
		Platform::Window window(context, { .title = "Platform_Sandbox" });
		window.Show();

		std::string state;
		while (true)
		{
			// Solo si cambia: poner el título también despierta a Wait_events(), y no dormiría nunca.
			if (const std::string new_state = Describe(window); new_state != state)
			{
				state = new_state;
				window.Set_title("Platform_Sandbox: " + state);
				Platform::Log::Info(state);
			}

			for (const Platform::Event& event : context.Wait_events())
			{
				Platform::Log::Info(Describe(event));
				if (event.Is<Platform::Close_requested>())
					return 0;
			}
		}
	}

	// De la más antigua a la más reciente.
	constexpr Demo demos[] = {
		{ "log", Run_log_demo },
		{ "window", Run_window_demo },
		{ "vulkan", Run_vulkan_demo },
	};
}

int main(const int argc, char** const argv)
{
	constexpr std::string_view demo_option = "--demo=";
	constexpr std::string_view display_option = "--display=";

	std::string_view name = std::rbegin(demos)->name;
	auto backend = Platform::Display_backend::Automatic;
	for (int index = 1; index < argc; ++index)
	{
		const std::string_view argument = argv[index];
		if (argument.starts_with(demo_option))
			name = argument.substr(demo_option.size());
		else if (argument.starts_with(display_option))
		{
			const std::string_view display = argument.substr(display_option.size());
			if (display == "wayland")
				backend = Platform::Display_backend::Wayland;
			else if (display == "x11")
				backend = Platform::Display_backend::X11;
			else
			{
				Platform::Log::Error(std::format("No existe el display '{}'. Hay estos: wayland x11", display));
				return 1;
			}
		}
	}

	try
	{
		for (const Demo& demo : demos)
		{
			if (demo.name == name)
				return demo.run(backend);
		}
	}
	catch (const std::exception& error)
	{
		Platform::Show_error_dialog("Platform_Sandbox", error.what());
		return 1;
	}

	std::string message = "No existe la demo '" + std::string(name) + "'. Hay estas:";
	for (const Demo& demo : demos)
		message.append(" ").append(demo.name);
	Platform::Log::Error(message);
	return 1;
}

// Platform_Sandbox: una demo por fase, para lo que hay que ver o tocar a mano.
//
//   Platform_Sandbox                  ejecuta la demo más reciente
//   Platform_Sandbox --demo=<nombre>  ejecuta esa
//
// Los argumentos se leen a mano hasta que exista Command_line (fase F7).

#include <iterator>
#include <string>
#include <string_view>
#include <Platform/Platform.hpp>

namespace
{
	struct Demo
	{
		std::string_view name;
		int (*run)();
	};

	// F0: los cuatro niveles de Log. En Windows, las tildes y los emojis se tienen que ver bien.
	int Run_log_demo()
	{
		Platform::Log::Debug("Mensaje de depuración");
		Platform::Log::Info("Texto en UTF-8: ñ á € 日本 😀");
		Platform::Log::Warning("Aviso");
		Platform::Log::Error("Error de mentira: todo va bien");
		return 0;
	}

	// De la más antigua a la más reciente.
	constexpr Demo demos[] = {
		{ "log", Run_log_demo },
	};
}

int main(const int argc, char** const argv)
{
	constexpr std::string_view demo_option = "--demo=";

	std::string_view name = std::rbegin(demos)->name;
	for (int index = 1; index < argc; ++index)
	{
		const std::string_view argument = argv[index];
		if (argument.starts_with(demo_option))
			name = argument.substr(demo_option.size());
	}

	for (const Demo& demo : demos)
	{
		if (demo.name == name)
			return demo.run();
	}

	std::string message = "No existe la demo '" + std::string(name) + "'. Hay estas:";
	for (const Demo& demo : demos)
		message.append(" ").append(demo.name);
	Platform::Log::Error(message);
	return 1;
}

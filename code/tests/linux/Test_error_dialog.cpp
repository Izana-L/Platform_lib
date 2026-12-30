#include <doctest/doctest.h>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>
#include <Platform/Error_dialog.hpp>
#include <Platform/Log.hpp>

using namespace Platform;

namespace
{
	using Messages = std::vector<std::pair<Log::Level, std::string>>;

	// Guarda los mensajes de Log mientras vive y al destruirse vuelve al destino por defecto.
	class Log_capture
	{
	public:
		Log_capture()
		{
			Log::Set_sink([this](const Log::Level _level, const std::string_view _message)
			{
				messages.emplace_back(_level, _message);
			});
		}
		~Log_capture() { Log::Set_sink({}); }

		Log_capture(const Log_capture&) = delete;
		Log_capture& operator=(const Log_capture&) = delete;

		Messages messages;
	};

	// Mientras vive, el PATH es solo una carpeta temporal: de zenity y kdialog existen los de mentira
	// que añada cada prueba, y nunca se abre un diálogo de verdad.
	class Fake_programs
	{
	public:
		Fake_programs()
		{
			std::string name = (std::filesystem::temp_directory_path() / "Test_error_dialog_XXXXXX").string();
			REQUIRE(mkdtemp(name.data()) != nullptr);
			folder = name;

			if (const char* const path = std::getenv("PATH"))
				previous_path = path;
			setenv("PATH", folder.c_str(), 1);
		}
		~Fake_programs()
		{
			setenv("PATH", previous_path.c_str(), 1);
			std::error_code ignored;
			std::filesystem::remove_all(folder, ignored);
		}

		Fake_programs(const Fake_programs&) = delete;
		Fake_programs& operator=(const Fake_programs&) = delete;

		// El programa apunta sus argumentos, uno por línea y entre corchetes. Antes tarda un poco, como
		// quien lee el mensaje, y acaba con 1, como zenity cuando se cierra con Escape.
		void Add(const std::string& _name) const
		{
			const std::filesystem::path program = folder / _name;
			std::ofstream(program) << "#!/bin/sh\n"
			                          "command -p sleep 0.1\n"
			                          "printf '[%s]\\n' \"$@\" > \"$0.arguments\"\n"
			                          "exit 1\n";
			std::filesystem::permissions(program, std::filesystem::perms::owner_all);
		}

		// Los argumentos con los que se ha ejecutado, o un texto vacío si no se ha ejecutado.
		[[nodiscard]] std::string Arguments_of(const std::string& _name) const
		{
			const std::ifstream file(folder / (_name + ".arguments"));
			std::ostringstream text;
			text << file.rdbuf();
			return text.str();
		}

	private:
		std::filesystem::path folder;
		std::string previous_path;
	};
}

TEST_CASE("Show_error_dialog: abre zenity y no vuelve hasta que se cierra")
{
	const Log_capture capture;
	const Fake_programs programs;
	programs.Add("zenity");
	programs.Add("kdialog");

	Show_error_dialog("Título", "Mensaje");
	CHECK(programs.Arguments_of("zenity") == "[--error]\n[--no-markup]\n[--title=Título]\n[--text=Mensaje]\n");

	// Cerrar zenity con Escape no es que no exista: no puede salir otro diálogo detrás.
	CHECK(programs.Arguments_of("kdialog").empty());
}

TEST_CASE("Show_error_dialog: si no hay zenity, abre kdialog")
{
	const Log_capture capture;
	const Fake_programs programs;
	programs.Add("kdialog");

	Show_error_dialog("Título", "Mensaje");
	CHECK(programs.Arguments_of("kdialog") == "[--title]\n[Título]\n[--error]\n[Mensaje]\n");
}

TEST_CASE("Show_error_dialog: el texto llega tal cual, sin que lo interprete una shell")
{
	const std::string title = "ñ 日本 😀";
	const std::string message = "\"comillas\" 'simples' $HOME $(exit) `exit` ; * \\ <b>\nsegunda línea";

	const Log_capture capture;
	const Fake_programs programs;
	programs.Add("zenity");

	Show_error_dialog(title, message);
	CHECK(programs.Arguments_of("zenity") ==
	      "[--error]\n[--no-markup]\n[--title=" + title + "]\n[--text=" + message + "]\n");
}

TEST_CASE("Show_error_dialog: sin zenity ni kdialog, el mensaje queda en Log")
{
	const Log_capture capture;
	const Fake_programs programs;

	Show_error_dialog("Título", "Mensaje");
	CHECK(capture.messages == Messages{ { Log::Level::Error, "Título: Mensaje" } });
}

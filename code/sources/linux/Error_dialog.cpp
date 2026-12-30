#include <cerrno>
#include <spawn.h>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>
#include <Platform/Error_dialog.hpp>
#include <Platform/Log.hpp>

namespace
{

	bool Run_program(std::vector<std::string> _arguments)
	{
		std::vector<char*> argv;
		for (std::string& argument : _arguments)
			argv.push_back(argument.data());
		argv.push_back(nullptr);

		pid_t process = 0;
		if (posix_spawnp(&process, argv[0], nullptr, nullptr, argv.data(), environ) != 0)
			return false;

		int status = 0;
		while (waitpid(process, &status, 0) == -1 && errno == EINTR)
		{
		}
		return true;
	}
}

namespace Platform
{
	void Show_error_dialog(const std::string& _title, const std::string& _message)
	{
		Log::Error(_title + ": " + _message);

		if (!Run_program({ "zenity", "--error", "--no-markup", "--title=" + _title, "--text=" + _message }))
			Run_program({ "kdialog", "--title", _title, "--error", _message });
	}
}

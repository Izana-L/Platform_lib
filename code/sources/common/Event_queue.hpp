#pragma once

#include <span>
#include <vector>
#include <Platform/Event.hpp>

namespace Platform::detail
{

	class Event_queue
	{
	public:

		void Push(const Event& _event);

		[[nodiscard]] bool Has_pending() const noexcept;

		[[nodiscard]] std::span<const Event> Swap() noexcept;

	private:
		std::vector<Event> reading;
		std::vector<Event> receiving;
	};
}

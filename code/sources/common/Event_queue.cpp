#include <common/Event_queue.hpp>

namespace
{
	using Platform::Event;
	using Platform::Window_resized;


	bool Try_merge(Event& _previous, const Event& _event)
	{
		if (_previous.Is<Window_resized>() && _event.Is<Window_resized>())
		{
			_previous = _event;
			return true;
		}
		return false;
	}
}

namespace Platform::detail
{
	void Event_queue::Push(const Event& _event)
	{
		if (receiving.empty() || !Try_merge(receiving.back(), _event))
			receiving.push_back(_event);
	}

	bool Event_queue::Has_pending() const noexcept
	{
		return !receiving.empty();
	}

	std::span<const Event> Event_queue::Swap() noexcept
	{

		reading.swap(receiving);
		receiving.clear();
		return reading;
	}
}

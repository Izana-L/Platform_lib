#pragma once

#include "common/Event_queue.hpp"
#include <Platform/Context.hpp>
#include <string>

namespace Platform
{
  struct Context::Impl
  {
      std::string app_id {};
      detail::Event_queue event_queue;
  };
}

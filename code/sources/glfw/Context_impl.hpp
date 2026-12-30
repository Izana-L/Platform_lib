#pragma once
#include <cassert>
#include <thread>
#include "common/Event_queue.hpp"
#include <Platform/Context.hpp>
#include <string>

namespace Platform
{
  struct Context::Impl
  {
      std::string app_id {};
      detail::Event_queue event_queue;
      std::thread::id owner_thread = std::this_thread::get_id();

      void Check_thread() const noexcept
      {
          assert(std::this_thread::get_id() == owner_thread && "Context must only be used from the thread that created it");
      }
  };
}

#pragma once

#include <atomic>
#include <chrono>
#include <concepts>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>
#include <stdexec/execution.hpp>
#include <string>

class diagnostic_message {
public:
  std::string $message;
  std::chrono::system_clock::time_point $timestamp;

  diagnostic_message(std::string message)
      : $message(message), $timestamp(std::chrono::system_clock::now()) {}
};

class diagnostic_informer {
public:
  static diagnostic_informer &instance() {
    static diagnostic_informer instance;
    return instance;
  }

  diagnostic_informer(const diagnostic_informer &) = delete;
  diagnostic_informer &operator=(const diagnostic_informer &) = delete;

  bool init();
  template <typename Scheduler> bool init(Scheduler scheduler);
  template <typename Derived> Derived &as();

private:
  diagnostic_informer() = default;

  std::atomic_bool $running{false};
  mutable std::mutex $mutex;
  std::condition_variable $cv;

  std::queue<diagnostic_message> $messages;

  void _process_messages();
};

template <typename Scheduler>
bool diagnostic_informer::init(Scheduler scheduler) {
  if ($running.load()) {
    return false;
  }

  $running.store(true);

  auto work = stdexec::schedule(scheduler) | stdexec::then([this]() {
                while ($running.load()) {
                  // todo: use some sort of lock-free circular queue
                  std::unique_lock<std::mutex> lock($mutex);
                  $cv.wait(lock, [this]() {
                    return !$messages.empty() || !$running.load();
                  });

                  if (!$running.load()) {
                    break;
                  }

                  _process_messages();
                }
              });

  stdexec::start_detached(work);

  return true;
}

template <typename Derived> Derived &diagnostic_informer::as() {
  static_assert(std::is_base_of_v<diagnostic_informer, Derived>, "Derived must inherit from diagnostic_informer");
  static_assert(!std::is_polymorphic_v<Derived>, "Derived must not be polymorphic");
  static_assert(sizeof(Derived) == sizeof(diagnostic_informer), "Derived must have the same size as diagnostic_informer");
  return static_cast<Derived &>(*this);
}
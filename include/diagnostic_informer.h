#pragma once

#include <asio.hpp>
#include <asio/io_context.hpp>
#include <asio/ip/tcp.hpp>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <stdexec/execution.hpp>

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>

#include <queue>
#include <string>
#include <thread>

#include "export.h"

// todo: this is a simple implementation, we should build a more robust one
// using asio and stdexec

class GIN_API diagnostic_message {
public:
  nlohmann::json $message;
  diagnostic_message(nlohmann::json message);

  size_t get_next_id() const { return $id++; }

private:
  static size_t $id;
};

class GIN_API diagnostic_informer {
public:
  static diagnostic_informer &instance() {
    static diagnostic_informer instance;
    return instance;
  }

  diagnostic_informer(const diagnostic_informer &) = delete;
  diagnostic_informer &operator=(const diagnostic_informer &) = delete;

  bool init();
  bool run();
  template <typename Scheduler> bool init(Scheduler scheduler);
  template <typename Derived> Derived &as();

  void set_host(const std::string &host) { $host = host; }
  void set_port(uint16_t port) { $port = port; }
  std::string get_host() const { return $host; }
  uint16_t get_port() const { return $port; }

  void stop();
  bool is_running() const { return $running.load(); }
  bool is_connected() const { return $socket.is_open(); }
  bool commit(const std::string &message);
  bool commit(const nlohmann::json &message);

private:
  diagnostic_informer();
  ~diagnostic_informer();

  std::atomic_bool $running{false};
  mutable std::mutex $mutex;
  std::condition_variable $cv;

  std::queue<diagnostic_message> $messages;

  void _get_default_host();
  void _process_messages();
  bool _connect_to_server();
  bool _connect_to_server_with_retries(size_t max_retries);

  // socket
  std::string $host;
  uint16_t $port = 0;

  asio::io_context $io_ctx;
  asio::ip::tcp::socket $socket;
  asio::ip::tcp::endpoint $endpoint;
  asio::ip::tcp::resolver $resolver;

  std::function<void()> $work_waiter;
};

template <typename Scheduler>
bool diagnostic_informer::init(Scheduler scheduler) {
  if ($running.load()) {
    return false;
  }

  if ($host.empty() || $port == 0) {
    _get_default_host();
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

  // this is bad. But now I'm not that familiar with stdexec, so let's do it
  // this way for now
  $work_waiter = [&work]() { stdexec::sync_wait(work); };

  return true;
}

template <typename Derived> Derived &diagnostic_informer::as() {
  static_assert(std::is_base_of_v<diagnostic_informer, Derived>,
                "Derived must inherit from diagnostic_informer");
  static_assert(!std::is_polymorphic_v<Derived>,
                "Derived must not be polymorphic");
  static_assert(sizeof(Derived) == sizeof(diagnostic_informer),
                "Derived must have the same size as diagnostic_informer");
  return static_cast<Derived &>(*this);
}

GIN_API bool setup_diagnostic_informer();
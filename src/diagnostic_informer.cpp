#include "diagnostic_informer.h"
#include "nlohmann/json_fwd.hpp"
#include <asio/buffer.hpp>
#include <asio/impl/write.hpp>
#include <asio/ip/tcp.hpp>
#include <asioexec/use_sender.hpp>
#include <chrono>
#include <cstdlib>
#include <exception>
#include <mutex>
#include <nlohmann/json.hpp>
#include <print>
#include <stdexec/execution.hpp>
#include <string>
#include <thread>

namespace {

constexpr size_t MAX_RETRIES = 10;
constexpr size_t RETRY_DELAY = 1;

} // namespace

void diagnostic_informer::_get_default_host() {
  $host = std::getenv("DIAGNOSTIC_HOST");
  if ($host.empty()) {
    $host = "localhost";
  }

  $port = std::atoi(std::getenv("DIAGNOSTIC_PORT"));
  if ($port == 0) {
    $port = 12555;
  }
}

bool diagnostic_informer::_connect_to_server() {
  try {
    $resolver.resolve($host, std::to_string($port));
    $endpoint = asio::ip::tcp::endpoint{asio::ip::tcp::v4(), $port};
    $socket.connect($endpoint);
    std::println("Connected to server {}:{}", $host, $port);
    return true;
  } catch (const std::exception &e) {
    std::println("Failed to connect to server {}:{}: {}", $host, $port,
                 e.what());
    return false;
  }
}

bool diagnostic_informer::_connect_to_server_with_retries(size_t max_retries) {
  bool connected = false;
  size_t retries = 0;
  while (retries < max_retries) {
    connected = _connect_to_server();
    if (connected) {
      break;
    }

    std::println("Failed to connect to server {}:{}: {}", $host, $port,
                 "Retrying in {} seconds", RETRY_DELAY * (1 << retries));

    retries++;
    int retry_delay = RETRY_DELAY * (1 << retries);
    std::this_thread::sleep_for(std::chrono::seconds(retry_delay));
  }

  return connected;
}

void diagnostic_informer::_process_messages() {
  auto send_json = [this](const nlohmann::json &message) {
    auto data = message.dump();
    auto send_size = asio::write(this->$socket, asio::buffer(data));
    std::println("Sent {} bytes", send_size);
    return send_size == data.size();
  };

  do {
    // 1. if socket is not open, try to connect
    if (!$socket.is_open() && !_connect_to_server_with_retries(MAX_RETRIES)) {
      return;
    }

    // 2. send messages
    while (!$messages.empty() && $running.load()) {
      const auto &message = $messages.front();
      if (!send_json(message.$message)) {
        if (!_connect_to_server_with_retries(MAX_RETRIES)) {
          return;
        } else {
          // resend
          continue;
        }
      }

      $messages.pop();
    }
  } while ($running.load() && $socket.is_open());
}

size_t diagnostic_message::$id = 0;

diagnostic_message::diagnostic_message(nlohmann::json message)
    : $message(message) {
  $message["timestamp"] =
      std::chrono::system_clock::now().time_since_epoch().count();
  $message["id"] = get_next_id();
}

diagnostic_informer::diagnostic_informer()
    : $socket($io_ctx), $resolver($io_ctx) {}

diagnostic_informer::~diagnostic_informer() {
  stop();
}

bool diagnostic_informer::init() {
  if ($running.load()) {
    return false;
  }

  if (is_connected() || _connect_to_server_with_retries(MAX_RETRIES)) {
    $running.store(true);
    return true;
  }

  return false;
}

bool diagnostic_informer::run() {
  if (!$running.load()) {
    return false;
  }

  $io_ctx.run(); // will block current thread
  return true;
}

bool diagnostic_informer::commit(const std::string &message) {
  nlohmann::json json_message;
  json_message["message"] = message;
  return commit(json_message);
}

bool diagnostic_informer::commit(const nlohmann::json &message) {
  if (!$running.load()) {
    return false;
  }

  std::lock_guard<std::mutex> lock($mutex);

  $messages.push(message);
  $cv.notify_one();
  return true;
}

void diagnostic_informer::stop() {
  $running.store(false);
  $cv.notify_all();

  $work_waiter();
}

bool setup_diagnostic_informer() {
  {
    auto &informer =
        diagnostic_informer::instance(); // force initialize before use
    informer.set_host("localhost");
    informer.set_port(18888);
  }

  std::jthread informer_thread{[]() {
    auto &informer = diagnostic_informer::instance();
    informer.init();
    informer.run(); // will start the event loop
  }};

  informer_thread.detach();
  return true;
}

#include <csignal>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

// asio
#include <asio.hpp>
#include <asio/awaitable.hpp>
#include <asio/buffer.hpp>
#include <asio/detached.hpp>
#include <asio/error_code.hpp>
#include <asio/impl/co_spawn.hpp>
#include <asio/io_context.hpp>
#include <asio/ip/basic_endpoint.hpp>
#include <asio/ip/tcp.hpp>
#include <asio/signal_set.hpp>
#include <asio/this_coro.hpp>
#include <asio/use_awaitable.hpp>

class echo_server {
public:
  using endpoint_t = asio::ip::tcp::endpoint;
  using acceptor_t = asio::ip::tcp::acceptor;
  using socket_t = asio::ip::tcp::socket;

  echo_server(uint16_t port);
  ~echo_server();

  bool run();

private:
  asio::awaitable<void> _run_acceptor();
  asio::awaitable<std::string> _run_socket(socket_t socket);

  asio::io_context $io_ctx;
  endpoint_t $endpoint;
  acceptor_t $acceptor;
};

echo_server::echo_server(uint16_t port)
    : $endpoint{asio::ip::tcp::v4(),
                static_cast<asio::ip::port_type>(port ? port : 18888)},
      $acceptor{$io_ctx, $endpoint} {
  $acceptor.set_option(acceptor_t::reuse_address(true));
}

auto echo_server::_run_acceptor() -> asio::awaitable<void> {
  while (true) {
    auto executor = co_await asio::this_coro::executor;

    socket_t soc =
        co_await $acceptor.async_accept(executor, asio::use_awaitable);

    std::println("Connection from: {}:{}",
                 soc.remote_endpoint().address().to_string(),
                 soc.remote_endpoint().port());

    asio::co_spawn(executor, _run_socket(std::move(soc)), asio::detached);
  }
}

auto echo_server::_run_socket(socket_t socket) -> asio::awaitable<std::string> {
  std::string ret, cur_line;

  while (true) {
    try {
      char buf[1024];

      size_t n = co_await socket.async_read_some(asio::buffer(buf),
                                                 asio::use_awaitable);

      buf[n] = '\0';
      ret += std::string(buf, n);

      if (size_t pos = std::string_view{buf, n}.find('\n');
          pos == std::string_view::npos) {
        cur_line += std::string(buf, n);
      } else {
        size_t s = co_await socket.async_write_some(asio::buffer(cur_line),
                                                    asio::use_awaitable);
        if (s != cur_line.size()) {
          throw std::runtime_error("Failed to write all data");
        }
        cur_line.clear();
      }

    } catch (std::exception &e) {
      std::println("Exception: {}", e.what());
      break;
    }
  }

  co_return ret;
}

bool echo_server::run() {
  // set signal handler
  asio::signal_set signals{$io_ctx, SIGINT, SIGTERM};
  signals.async_wait([this](const asio::error_code &ec, int signal_number) {
    if (!ec) {
      std::println("Received signal {}", signal_number);
    }
    $acceptor.close();
    $io_ctx.stop();
  });

  std::println("Server started on port {}", $endpoint.port());
  asio::co_spawn($io_ctx, _run_acceptor(), asio::detached);

  std::println("Started event loop, press Ctrl+C to stop");
  $io_ctx.run();
  return true;
}

echo_server::~echo_server() {
  if (!$io_ctx.stopped()) {
    $io_ctx.stop();
  }
}

int main() {
  echo_server server(18888);
  return server.run() ? 0 : 1;
}
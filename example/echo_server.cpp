#include <asio/co_spawn.hpp>
#include <asio/detached.hpp>
#include <asio/io_context.hpp>
#include <asio/ip/tcp.hpp>
#include <asio/signal_set.hpp>
#include <asio/write.hpp>
#include <asio/awaitable.hpp>
#include <asio/use_awaitable.hpp>
#include <cstdio>
#include <csignal>

using asio::ip::tcp;
using asio::awaitable;
using asio::co_spawn;
using asio::detached;
using asio::use_awaitable;

// Echo session coroutine - handles a single client connection
awaitable<void> echo_session(tcp::socket socket) {
    try {
        char data[1024];
        for (;;) {
            // Read data from client
            std::size_t n = co_await socket.async_read_some(
                asio::buffer(data), use_awaitable);
            
            // Echo it back
            co_await asio::async_write(
                socket, asio::buffer(data, n), use_awaitable);
        }
    } catch (std::exception& e) {
        std::printf("Echo session error: %s\n", e.what());
    }
}

// Listener coroutine - accepts incoming connections
awaitable<void> listener(tcp::acceptor acceptor) {
    for (;;) {
        // Accept a new connection
        tcp::socket socket = co_await acceptor.async_accept(use_awaitable);
        
        std::printf("New connection from %s:%d\n",
            socket.remote_endpoint().address().to_string().c_str(),
            socket.remote_endpoint().port());
        
        // Spawn a new coroutine to handle this client
        co_spawn(socket.get_executor(), 
            echo_session(std::move(socket)), detached);
    }
}

int main() {
    try {
        asio::io_context io_context(1);
        
        // Listen on port 8888
        tcp::acceptor acceptor(io_context, 
            tcp::endpoint(tcp::v4(), 8888));
        
        std::printf("Echo server listening on port 8888...\n");
        std::printf("Press Ctrl+C to shutdown\n");
        
        // Set up signal handling for graceful shutdown
        asio::signal_set signals(io_context, SIGINT, SIGTERM);
        signals.async_wait([&](auto, auto) { 
            std::printf("\nReceived interrupt signal, shutting down...\n");
            acceptor.close();
            io_context.stop(); 
        });
        
        // Start the listener coroutine
        co_spawn(io_context, listener(std::move(acceptor)), detached);
        
        // Run the event loop
        io_context.run();
        
        std::printf("Server stopped\n");
        
    } catch (std::exception& e) {
        std::fprintf(stderr, "Error: %s\n", e.what());
        return 1;
    }
    
    return 0;
}

#include "diagnostic_informer.h"
#include <sstream>
#include <iomanip>
#include <iostream>
#include <asio.hpp>
#include <asioexec/use_sender.hpp>
#include <stdexec/execution.hpp>

bool diagnostic_informer::init() {
    if ($running.load()) {
        return false;
    }
   
    asio::io_service 
    
    return true;
}

void diagnostic_informer::_process_messages() {
    // 如果未连接，尝试连接到服务器
    if (!g_connected && g_socket) {
        try {
            asio::ip::tcp::endpoint endpoint(
                asio::ip::address::from_string("192.168.100.100"), 
                8883
            );
            
            // 使用 asioexec::use_sender 将 async_connect 转换为 sender
            auto connect_sender = g_socket->async_connect(endpoint, asioexec::use_sender);
            
            // 同步等待连接完成
            auto result = stdexec::sync_wait(std::move(connect_sender));
            if (result.has_value()) {
                g_connected = true;
                std::cout << "[Diagnostic] Connected to 192.168.100.100:8883" << std::endl;
            } else {
                std::cerr << "[Diagnostic] Failed to connect" << std::endl;
                return;
            }
        } catch (const std::exception& e) {
            std::cerr << "[Diagnostic] Connection error: " << e.what() << std::endl;
            return;
        }
    }
    
    // 处理所有消息
    while (!$messages.empty() && g_connected && g_socket) {
        auto& message = $messages.front();
        
        // 格式化消息：添加时间戳
        std::ostringstream oss;
        auto time_t_val = std::chrono::system_clock::to_time_t(message.$timestamp);
        oss << "[" << std::put_time(std::localtime(&time_t_val), "%Y-%m-%d %H:%M:%S") << "] "
            << message.$message << "\n";
        std::string formatted_msg = oss.str();
        
        try {
            // 使用 asioexec::use_sender 将 async_write 转换为 sender
            auto write_sender = asio::async_write(
                *g_socket,
                asio::buffer(formatted_msg),
                asioexec::use_sender
            );
            
            // 同步等待写入完成
            auto result = stdexec::sync_wait(std::move(write_sender));
            if (!result.has_value()) {
                std::cerr << "[Diagnostic] Failed to send message" << std::endl;
                g_connected = false;
                break;
            }
        } catch (const std::exception& e) {
            std::cerr << "[Diagnostic] Send error: " << e.what() << std::endl;
            g_connected = false;
            break;
        }
        
        $messages.pop();
    }
    
    // 运行 io_context 处理所有挂起的操作
    g_io_ctx.poll();
}

#include "diagnostic_informer.h"
#include "exec/static_thread_pool.hpp"
#include <thread>
#include <chrono>

int main(int argc, char *argv[]) {
    exec::static_thread_pool app_pool(4);
    auto scheduler = app_pool.get_scheduler();

    // Initialize the diagnostic informer with lock-free message queue
    diagnostic_informer::instance().init(scheduler);

    // Push some test messages from multiple threads
    std::thread producer1([&]() {
        for (int i = 0; i < 5; ++i) {
            diagnostic_informer::instance().push_message("Producer 1 - Message " + std::to_string(i));
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    });

    std::thread producer2([&]() {
        for (int i = 0; i < 5; ++i) {
            diagnostic_informer::instance().push_message("Producer 2 - Message " + std::to_string(i));
            std::this_thread::sleep_for(std::chrono::milliseconds(150));
        }
    });

    producer1.join();
    producer2.join();

    // Wait a bit for messages to be processed
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // Stop the diagnostic informer
    diagnostic_informer::instance().stop();

    return 0;
}
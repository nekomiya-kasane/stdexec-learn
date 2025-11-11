cmake_minimum_required(VERSION 3.25)
project(executation_test LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

set(STDEXEC_BUILD_EXAMPLES OFF CACHE INTERNAL "")
set(STDEXEC_BUILD_TESTS OFF CACHE INTERNAL "")
set(STDEXEC_ENABLE_ASIO ON CACHE INTERNAL "")
set(STDEXEC_ASIO_IMPLEMENTATION "standalone" CACHE STRING "standalone")

if(MSVC)
    add_compile_options(/utf-8 /Zc:__cplusplus)
endif()
add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
add_compile_definitions(ASIO_STANDALONE ASIO_HAS_CO_AWAIT)

add_subdirectory(thirdparty/json)
add_subdirectory(thirdparty/stdexec)

add_library(async_tools SHARED)
target_include_directories(async_tools
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        src
        example
)
target_sources(async_tools PRIVATE 
    src/diagnostic_informer.cpp
)
target_link_libraries(async_tools PRIVATE 
    STDEXEC::stdexec 
    STDEXEC::asioexec_asio
    nlohmann_json::nlohmann_json
    asio
)
target_compile_definitions(async_tools PRIVATE GIN_EXPORTS)

# tools
add_executable(echo_socket_server tools/echo_socket_server.cpp)
target_include_directories(echo_socket_server
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        tools
)
target_link_libraries(echo_socket_server PRIVATE 
    STDEXEC::stdexec 
    STDEXEC::asioexec_asio
    nlohmann_json::nlohmann_json
    asio
)

add_executable(diagnostic_informer_client tools/diagnostic_informer_client.cpp)
target_include_directories(diagnostic_informer_client
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        tools
)
target_link_libraries(diagnostic_informer_client PRIVATE 
    STDEXEC::stdexec 
    STDEXEC::asioexec_asio
    nlohmann_json::nlohmann_json
    asio
    async_tools
)
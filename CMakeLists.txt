cmake_minimum_required(VERSION 3.25)
project(executation_test LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

FetchContent_Declare(json URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz)
FetchContent_MakeAvailable(json)

set(STDEXEC_BUILD_EXAMPLES OFF CACHE INTERNAL "")
set(STDEXEC_BUILD_TESTS OFF CACHE INTERNAL "")
set(STDEXEC_ENABLE_ASIO ON CACHE INTERNAL "")
set(STDEXEC_ASIO_IMPLEMENTATION "standalone" CACHE STRING "standalone")

add_compile_options(/utf-8)

add_subdirectory(thirdparty/stdexec)

add_executable(exec-tool)
target_include_directories(exec-tool
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        src
        example
)
target_sources(exec-tool PRIVATE example/main.cpp src/diagnostic_informer.cpp)
target_link_libraries(exec-tool PRIVATE 
    STDEXEC::stdexec 
    STDEXEC::asioexec_asio
    nlohmann_json::nlohmann_json
    asio
)
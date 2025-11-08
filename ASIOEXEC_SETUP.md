# 启用 asioexec 网络功能

当前 `diagnostic_informer::_process_messages()` 使用占位实现（仅打印到控制台）。要启用真正的网络发送功能，需要配置 asioexec 和 standalone Asio。

## 步骤 1: 添加 standalone Asio 依赖

在 `CMakeLists.txt` 中添加：

```cmake
include(FetchContent)

# 添加 standalone Asio
FetchContent_Declare(
  asio
  GIT_REPOSITORY https://github.com/chriskohlhoff/asio.git
  GIT_TAG asio-1-30-2
)
FetchContent_MakeAvailable(asio)
```

## 步骤 2: 配置 stdexec 启用 asioexec

修改 `CMakeLists.txt` 中的 stdexec 配置：

```cmake
set(STDEXEC_BUILD_EXAMPLES OFF CACHE INTERNAL "")
set(STDEXEC_BUILD_TESTS OFF CACHE INTERNAL "")
set(STDEXEC_ENABLE_ASIOEXEC ON CACHE BOOL "Enable asioexec")  # 添加这行
set(ASIOEXEC_USES_STANDALONE ON CACHE BOOL "Use standalone Asio")  # 添加这行

add_subdirectory(thirdparty/stdexec)
```

## 步骤 3: 链接 asioexec

修改 `target_link_libraries`：

```cmake
target_link_libraries(exec-tool PRIVATE 
    STDEXEC::stdexec 
    STDEXEC::asioexec  # 添加这行
    nlohmann_json::nlohmann_json
)
```

## 步骤 4: 添加 Asio 包含目录

```cmake
target_include_directories(exec-tool
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
        ${asio_SOURCE_DIR}/asio/include  # 添加这行
    PRIVATE
        src
        example
)
```

## 步骤 5: 启用实际实现

在 `src/diagnostic_informer.cpp` 中：

1. 删除占位实现代码（第 13-30 行）
2. 取消注释完整的 asioexec 实现（第 32-80 行）
3. 将注释块中的代码移到文件顶部

## 使用示例

```cpp
#include "diagnostic_informer.h"

// 初始化 diagnostic_informer
auto& informer = diagnostic_informer::instance();
informer.init(some_scheduler);

// 发送消息（会被发送到 192.168.100.100:8883）
informer.push_message("Hello from diagnostic system!");
```

## 注意事项

- 确保目标服务器 192.168.100.100:8883 可访问
- 网络操作在后台线程中异步执行
- 连接失败时会自动重试
- 消息格式：`[YYYY-MM-DD HH:MM:SS] message_content\n`

# Echo Server - ASIO + C++20 Coroutines

一个使用 ASIO 协程和 C++20 实现的最小化 echo socket 服务器。

## 特性

- **C++20 协程**: 使用 `co_await` 实现异步操作
- **并发连接**: 每个客户端连接在独立的协程中处理
- **简洁代码**: 不到 70 行的完整实现

## 依赖

- C++20 编译器 (MSVC 2019+, GCC 10+, Clang 10+)
- ASIO (standalone, header-only)
- CMake 3.20+

## 安装 ASIO

### 使用 vcpkg (推荐)
```bash
vcpkg install asio
```

### 手动安装
从 https://think-async.com/Asio/ 下载并解压到系统路径

## 构建

```bash
# 创建构建目录
mkdir build && cd build

# 配置 (如果使用 vcpkg)
cmake .. -DCMAKE_TOOLCHAIN_FILE=[vcpkg根目录]/scripts/buildsystems/vcpkg.cmake

# 或者直接配置
cmake ..

# 编译
cmake --build . --config Release
```

## 运行

```bash
./echo_server
```

服务器将在端口 8888 上监听连接。

## 测试

使用 telnet 或 netcat 测试:

```bash
# Windows
telnet localhost 8888

# Linux/Mac
nc localhost 8888
```

输入任何文本，服务器会原样返回。

## 代码结构

- `echo_session()`: 处理单个客户端连接的协程
- `listener()`: 接受新连接的协程
- `main()`: 初始化 io_context 并启动服务器

## 工作原理

1. 服务器在端口 8888 上监听
2. 每个新连接触发一个新的 `echo_session` 协程
3. 每个会话读取数据并立即回显
4. 使用 Ctrl+C 优雅关闭

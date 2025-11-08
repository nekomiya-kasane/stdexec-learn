# 构建说明 - 启用 asioexec 支持

## 配置已完成

CMakeLists.txt 已配置为使用 standalone Asio 和 asioexec：

- ✅ 添加了 standalone Asio 依赖（通过 FetchContent）
- ✅ 设置 `STDEXEC_ENABLE_ASIO=ON`
- ✅ 设置 `STDEXEC_ASIO_IMPLEMENTATION=standalone`
- ✅ 链接 `STDEXEC::asioexec` 库
- ✅ 添加 Asio 包含目录

## 构建步骤

### 方法 1: 使用 PowerShell 脚本（推荐）

```powershell
# 在项目根目录运行
.\configure.ps1

# 然后构建
cd build
cmake --build . --config Release
```

### 方法 2: 手动配置

```powershell
# 清理旧构建
Remove-Item -Recurse -Force build -ErrorAction SilentlyContinue

# 创建构建目录
mkdir build
cd build

# 配置 CMake
cmake .. -G "Visual Studio 17 2022" `
    -DCMAKE_CXX_STANDARD=23 `
    -DSTDEXEC_ENABLE_ASIO=ON `
    -DSTDEXEC_ASIO_IMPLEMENTATION=standalone

# 构建
cmake --build . --config Release
```

### 方法 3: 使用 Visual Studio

```powershell
# 配置后，打开生成的解决方案
cd build
start executation_test.sln
```

## 重要说明

### 首次构建

首次构建时，CMake 会：
1. 下载 standalone Asio（约 2-3 分钟）
2. 下载 nlohmann/json
3. 配置 stdexec 并生成 asioexec 配置文件
4. 编译所有依赖

**这个过程可能需要 5-10 分钟，请耐心等待。**

### clangd 错误

在 CMake 配置完成之前，clangd 会报错找不到 `asio.hpp`。这是正常的，因为：
- Asio 需要通过 CMake FetchContent 下载
- asioexec 配置文件需要 CMake 生成

**解决方法：**
1. 运行 CMake 配置（见上面的构建步骤）
2. 等待配置完成
3. 重新加载 VS Code 或重启 clangd

配置完成后，Asio 将位于：
```
build/_deps/asio-src/asio/include/
```

asioexec 配置文件将位于：
```
build/_deps/stdexec-build/include/asioexec/asio_config.hpp
```

### 验证配置

配置成功后，检查这些文件是否存在：
```powershell
# 检查 Asio
Test-Path build/_deps/asio-src/asio/include/asio.hpp

# 检查 asioexec 配置
Test-Path build/_deps/stdexec-build/include/asioexec/asio_config.hpp
```

## 使用示例

```cpp
#include "diagnostic_informer.h"

int main() {
    auto& informer = diagnostic_informer::instance();
    
    // 初始化（会创建 socket）
    informer.init();
    
    // 使用 scheduler 初始化后台处理
    informer.init(some_scheduler);
    
    // 发送消息到 192.168.100.100:8883
    // 注意：需要通过 diagnostic_informer 的接口添加消息
    
    return 0;
}
```

## 故障排除

### 问题：CMake 找不到 Asio

**解决：** 确保网络连接正常，CMake 会自动从 GitHub 下载。

### 问题：编译错误 "asio.hpp not found"

**解决：** 
1. 删除 build 目录
2. 重新运行 CMake 配置
3. 确保 `STDEXEC_ENABLE_ASIO=ON`

### 问题：链接错误找不到 asioexec

**解决：** 检查 CMakeLists.txt 中是否有：
```cmake
target_link_libraries(exec-tool PRIVATE STDEXEC::asioexec)
```

## 网络功能说明

配置完成后，`diagnostic_informer::_process_messages()` 将：

1. 自动连接到 `192.168.100.100:8883`
2. 使用 `asioexec::use_sender` 进行异步网络操作
3. 通过 `stdexec::sync_wait` 等待操作完成
4. 发送格式化的诊断消息（带时间戳）
5. 连接失败时自动重试

消息格式：
```
[2025-11-07 18:14:32] Your diagnostic message here
```

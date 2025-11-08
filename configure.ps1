# 配置脚本：重新生成 CMake 配置以启用 asioexec

Write-Host "清理旧的构建目录..." -ForegroundColor Yellow
if (Test-Path "build") {
    Remove-Item -Recurse -Force "build"
}

Write-Host "创建新的构建目录..." -ForegroundColor Yellow
New-Item -ItemType Directory -Force -Path "build" | Out-Null

Write-Host "运行 CMake 配置..." -ForegroundColor Yellow
Set-Location "build"

cmake .. -G "Visual Studio 17 2022" `
    -DCMAKE_CXX_STANDARD=23 `
    -DSTDEXEC_ENABLE_ASIO=ON `
    -DSTDEXEC_ASIO_IMPLEMENTATION=standalone

if ($LASTEXITCODE -eq 0) {
    Write-Host "配置成功！" -ForegroundColor Green
    Write-Host ""
    Write-Host "下一步：" -ForegroundColor Cyan
    Write-Host "  1. 运行: cmake --build . --config Release" -ForegroundColor White
    Write-Host "  2. 或在 Visual Studio 中打开 build/executation_test.sln" -ForegroundColor White
} else {
    Write-Host "配置失败！" -ForegroundColor Red
}

Set-Location ..

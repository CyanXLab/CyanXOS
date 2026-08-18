# CyanxOS QEMU 启动脚本
# 用法：.\run-qemu.ps1

param(
    [int]$Memory = 64,
    [switch]$Debug = $false,
    [switch]$FullScreen = $false
)

$QEMU = "qemu-system-i386"

# 检查 QEMU 是否安装
try {
    $qemuPath = Get-Command $QEMU -ErrorAction Stop
    Write-Host "✓ 找到 QEMU: $($qemuPath.Source)" -ForegroundColor Green
} catch {
    Write-Host "❌ 错误：未找到 QEMU" -ForegroundColor Red
    Write-Host ""
    Write-Host "请安装 QEMU for Windows:" -ForegroundColor Yellow
    Write-Host "  1. 访问：https://www.qemu.org/download/#windows" -ForegroundColor Cyan
    Write-Host "  2. 下载并安装 Windows 版本" -ForegroundColor Cyan
    Write-Host "  3. 将 QEMU 添加到 PATH 环境变量" -ForegroundColor Cyan
    Write-Host ""
    Write-Host "或者使用 Chocolatey 安装:" -ForegroundColor Yellow
    Write-Host "  choco install qemu" -ForegroundColor Cyan
    exit 1
}

# 检查内核是否存在
$kernelPath = "build/kernel.bin"
if (!(Test-Path $kernelPath)) {
    Write-Host "⚠️  内核不存在，正在构建..." -ForegroundColor Yellow
    Write-Host ""
    .\build.ps1
    
    if (!(Test-Path $kernelPath)) {
        Write-Host "❌ 构建失败！" -ForegroundColor Red
        exit 1
    }
}

# 获取内核信息
$kernelSize = (Get-Item $kernelPath).Length
Write-Host "✓ 内核文件：$kernelPath ($([math]::Round($kernelSize / 1KB, 2)) KB)" -ForegroundColor Green
Write-Host ""

# 构建 QEMU 参数
$qemuArgs = @(
    "-kernel", $kernelPath,
    "-m", "$Memory",
    "-serial", "stdio",
    "-no-reboot",
    "-no-shutdown"
)

# 调试模式
if ($Debug) {
    Write-Host "🔧 调试模式已启用" -ForegroundColor Cyan
    $qemuArgs += "-d", "int,cpu_reset"
    $qemuArgs += "-D", "qemu-debug.log"
}

# 全屏模式
if ($FullScreen) {
    $qemuArgs += "-full-screen"
}

# 显示启动信息
Write-Host "═══════════════════════════════════════" -ForegroundColor Cyan
Write-Host "  启动 CyanxOS" -ForegroundColor White
Write-Host "═══════════════════════════════════════" -ForegroundColor Cyan
Write-Host "  内存：     ${Memory}MB" -ForegroundColor White
Write-Host "  内核：     $kernelPath" -ForegroundColor White
Write-Host "  调试：     $($Debug ? '是' : '否')" -ForegroundColor White
Write-Host "  全屏：     $($FullScreen ? '是' : '否')" -ForegroundColor White
Write-Host "═══════════════════════════════════════" -ForegroundColor Cyan
Write-Host ""
Write-Host "提示：" -ForegroundColor Yellow
Write-Host "  - Ctrl+Alt+G 释放鼠标" -ForegroundColor Gray
Write-Host "  - Ctrl+Alt+2 切换到 QEMU 控制台" -ForegroundColor Gray
Write-Host "  - Ctrl+A+X 退出 QEMU" -ForegroundColor Gray
Write-Host ""

# 启动 QEMU
try {
    & $QEMU $qemuArgs
} catch {
    Write-Host "❌ QEMU 启动失败：$_" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "CyanxOS 已退出" -ForegroundColor Green

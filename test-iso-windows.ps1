# CyanxOS QEMU 测试脚本 (Windows 版本)

param(
    [switch]$Debug,
    [switch]$FullScreen,
    [int]$Memory = 64
)

$QEMU = "D:\softwares\qemu\qemu-system-i386.exe"
$ISO_PATH = "$PSScriptRoot\CyanxOS.iso"

# 检查 QEMU
if (!(Test-Path $QEMU)) {
    Write-Host "❌ 错误：未找到 QEMU: $QEMU" -ForegroundColor Red
    exit 1
}

# 检查 ISO
if (!(Test-Path $ISO_PATH)) {
    Write-Host "❌ 错误：ISO 文件不存在：$ISO_PATH" -ForegroundColor Red
    Write-Host ""
    Write-Host "请先运行：.\build.ps1" -ForegroundColor Yellow
    Write-Host "然后运行 WSL 脚本：wsl -d Debian /mnt/c/Users/Zjq01/Desktop/code/CyanxOS/create-iso-wsl.sh" -ForegroundColor Yellow
    exit 1
}

# 构建参数
$qemuArgs = @(
    "-cdrom", "`"$ISO_PATH`"",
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

Write-Host "═══════════════════════════════════════" -ForegroundColor Cyan
Write-Host "  启动 CyanxOS (从 ISO)" -ForegroundColor White
Write-Host "═══════════════════════════════════════" -ForegroundColor Cyan
Write-Host "  ISO 文件：$ISO_PATH" -ForegroundColor White
Write-Host "  内存：     ${Memory}MB" -ForegroundColor White
Write-Host "  引导模式：BIOS" -ForegroundColor White
Write-Host "  调试：     $($Debug ? '是' : '否')" -ForegroundColor White
Write-Host "  全屏：     $($FullScreen ? '是' : '否')" -ForegroundColor White
Write-Host "═══════════════════════════════════════" -ForegroundColor Cyan
Write-Host ""
Write-Host "提示：" -ForegroundColor Yellow
Write-Host "  - Ctrl+Alt+G 释放鼠标" -ForegroundColor Gray
Write-Host "  - Ctrl+A+X 退出 QEMU" -ForegroundColor Gray
Write-Host "  - Ctrl+Alt+2 切换到 QEMU 控制台（如果支持）" -ForegroundColor Gray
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

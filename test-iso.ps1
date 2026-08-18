# CyanxOS ISO 测试脚本
# 使用 WSL 中的 grub-mkrescue 创建 ISO，然后测试

param(
    [switch]$CreateOnly = $false,
    [switch]$TestOnly = $false
)

Write-Host "═══════════════════════════════════════" -ForegroundColor Cyan
Write-Host "  CyanxOS ISO 构建和测试工具" -ForegroundColor White
Write-Host "═══════════════════════════════════════" -ForegroundColor Cyan
Write-Host ""

$ISO_PATH = "$PSScriptRoot\CyanxOS.iso"
$BUILD_SCRIPT = "$PSScriptRoot\build.ps1"
$ISO_CREATE_SCRIPT = "$PSScriptRoot\create-iso-wsl.sh"

# 检查是否只测试
if (-not $CreateOnly) {
    # 先构建项目
    Write-Host "📦 正在构建项目..." -ForegroundColor Yellow
    if (Test-Path $BUILD_SCRIPT) {
        & $BUILD_SCRIPT
        
        if ($LASTEXITCODE -ne 0) {
            Write-Host "❌ 构建失败！" -ForegroundColor Red
            exit 1
        }
        Write-Host "✓ 构建成功" -ForegroundColor Green
    } else {
        Write-Host "❌ 未找到构建脚本：$BUILD_SCRIPT" -ForegroundColor Red
        exit 1
    }
}

# 检查是否只构建
if (-not $TestOnly) {
    # 创建 ISO
    Write-Host ""
    Write-Host "💿 正在创建 ISO..." -ForegroundColor Yellow
    
    if (Test-Path $ISO_CREATE_SCRIPT) {
        wsl -d Debian /mnt/c/Users/Zjq01/Desktop/code/CyanxOS/create-iso-wsl.sh
        
        if ($LASTEXITCODE -ne 0) {
            Write-Host "❌ ISO 创建失败！" -ForegroundColor Red
            exit 1
        }
        
        if (Test-Path $ISO_PATH) {
            $ISO_SIZE = (Get-Item $ISO_PATH).Length
            Write-Host "✓ ISO 创建成功：$ISO_PATH ($([math]::Round($ISO_SIZE / 1MB, 2)) MB)" -ForegroundColor Green
        } else {
            Write-Host "❌ ISO 文件不存在！" -ForegroundColor Red
            exit 1
        }
    } else {
        Write-Host "❌ 未找到 ISO 创建脚本：$ISO_CREATE_SCRIPT" -ForegroundColor Red
        exit 1
    }
}

# 如果只创建 ISO，就退出
if ($CreateOnly) {
    Write-Host ""
    Write-Host "✅ ISO 已创建，不进行测试" -ForegroundColor Green
    exit 0
}

# 测试 ISO
Write-Host ""
Write-Host "🚀 正在启动 QEMU 测试 ISO..." -ForegroundColor Yellow

# 检查 QEMU 是否安装
try {
    $qemuPath = Get-Command qemu-system-i386 -ErrorAction Stop
    Write-Host "✓ 找到 QEMU: $($qemuPath.Source)" -ForegroundColor Green
} catch {
    Write-Host "❌ 错误：未找到 QEMU" -ForegroundColor Red
    Write-Host ""
    Write-Host "请安装 QEMU for Windows:" -ForegroundColor Yellow
    Write-Host "  访问：https://www.qemu.org/download/#windows" -ForegroundColor Cyan
    Write-Host "  或使用 Chocolatey: choco install qemu" -ForegroundColor Cyan
    exit 1
}

Write-Host ""
Write-Host "═══════════════════════════════════════" -ForegroundColor Cyan
Write-Host "  启动 CyanxOS (从 ISO)" -ForegroundColor White
Write-Host "═══════════════════════════════════════" -ForegroundColor Cyan
Write-Host "  ISO 文件：$ISO_PATH" -ForegroundColor White
Write-Host "  内存：     64MB" -ForegroundColor White
Write-Host ""
Write-Host "提示：" -ForegroundColor Yellow
Write-Host "  - Ctrl+Alt+G 释放鼠标" -ForegroundColor Gray
Write-Host "  - Ctrl+Alt+2 切换到 QEMU 控制台" -ForegroundColor Gray
Write-Host "  - Ctrl+A+X 退出 QEMU" -ForegroundColor Gray
Write-Host ""

# 启动 QEMU
& qemu-system-i386 `
    -cdrom $ISO_PATH `
    -m 64 `
    -serial stdio `
    -no-reboot `
    -no-shutdown

Write-Host ""
Write-Host "CyanxOS 已退出" -ForegroundColor Green

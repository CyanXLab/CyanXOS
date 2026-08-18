# CyanxOS - 使用 7-Zip 创建简易 ISO
# 不需要 Windows ADK，使用 7-Zip 和 GRUB4DOS

param(
    [string]$Output = "CyanxOS.iso"
)

Write-Host "═══════════════════════════════════════" -ForegroundColor Cyan
Write-Host "  CyanxOS 简易 ISO 创建工具" -ForegroundColor White
Write-Host "═══════════════════════════════════════" -ForegroundColor Cyan
Write-Host ""

# 检查 7-Zip
$sevenZipPaths = @(
    "C:\Program Files\7-Zip\7z.exe",
    "C:\Program Files (x86)\7-Zip\7z.exe",
    "$env:ProgramFiles\7-Zip\7z.exe"
)

$sevenZip = $null
foreach ($path in $sevenZipPaths) {
    if (Test-Path $path) {
        $sevenZip = $path
        break
    }
}

if (!$sevenZip) {
    Write-Host "❌ 未找到 7-Zip" -ForegroundColor Red
    Write-Host ""
    Write-Host "请安装 7-Zip:" -ForegroundColor Yellow
    Write-Host "  访问：https://www.7-zip.org/" -ForegroundColor Cyan
    Write-Host ""
    exit 1
}

Write-Host "✓ 找到 7-Zip: $sevenZip" -ForegroundColor Green

# 检查源目录
$sourceDir = "isodir"
if (!(Test-Path $sourceDir)) {
    Write-Host "❌ 源目录不存在，请先运行：.\build.ps1" -ForegroundColor Red
    exit 1
}

Write-Host "✓ 源目录：$sourceDir" -ForegroundColor Green

# 创建临时工作目录
$workDir = "temp_iso_work"
if (Test-Path $workDir) {
    Remove-Item -Recurse -Force $workDir
}
New-Item -ItemType Directory -Path $workDir | Out-Null

try {
    # 复制文件到工作目录
    Write-Host "📁 复制文件..." -ForegroundColor Cyan
    Copy-Item -Recurse "$sourceDir\*" "$workDir\"
    
    # 下载 GRUB4DOS
    Write-Host "📥 下载 GRUB4DOS..." -ForegroundColor Cyan
    $grub4dosUrl = "https://github.com/chenall/grub4dos/releases/download/0.4.6a/grub4dos-0.4.6a.zip"
    $zipFile = "grub4dos.zip"
    
    try {
        Invoke-WebRequest -Uri $grub4dosUrl -OutFile $zipFile
        
        # 解压
        & $sevenZip x $zipFile -o"$workDir\grub" -y | Out-Null
        Remove-Item $zipFile
        
        # 找到并复制 grub.exe
        $grubExe = Get-ChildItem -Recurse -Filter "grub.exe" -Path "$workDir\grub" | Select-Object -First 1
        if ($grubExe) {
            Copy-Item $grubExe.FullName "$workDir\grub.exe" -Force
            Write-Host "✓ GRUB4DOS 已准备" -ForegroundColor Green
        }
    } catch {
        Write-Host "⚠️  GRUB4DOS 下载失败，尝试使用备用方法" -ForegroundColor Yellow
    }
    
    # 创建菜单文件
    $menuFile = "$workDir\menu.lst"
    @"
title CyanxOS
kernel /boot/cyanxos.bin
"@ | Set-Content $menuFile
    
    Write-Host "✓ 创建启动菜单" -ForegroundColor Green
    
    # 使用 7-Zip 创建 ISO
    Write-Host ""
    Write-Host "💿 创建 ISO 映像..." -ForegroundColor Cyan
    
    # 注意：7-Zip 不能直接创建可启动 ISO
    # 这里创建的是普通 ISO，需要使用其他工具添加引导
    & $sevenZip a -tiso "$Output" "$workDir\*" -mx=0 | Out-Null
    
    if (Test-Path $Output) {
        Write-Host ""
        Write-Host "═══════════════════════════════════════" -ForegroundColor Green
        Write-Host "  ⚠️  注意：此方法创建的 ISO 可能无法启动" -ForegroundColor Yellow
        Write-Host "═══════════════════════════════════════" -ForegroundColor Green
        Write-Host ""
        Write-Host "建议使用以下方法之一：" -ForegroundColor Cyan
        Write-Host "  1. 使用 Rufus 创建启动盘" -ForegroundColor White
        Write-Host "  2. 使用 UltraISO 添加引导信息" -ForegroundColor White
        Write-Host "  3. 使用 QEMU 直接测试内核" -ForegroundColor White
        Write-Host ""
        Write-Host "  运行：.\run-qemu.ps1" -ForegroundColor Cyan
        Write-Host ""
        
        $isoSize = (Get-Item $Output).Length
        Write-Host "ISO 文件：$Output ($([math]::Round($isoSize / 1MB, 2)) MB)" -ForegroundColor White
    } else {
        Write-Host "❌ ISO 创建失败" -ForegroundColor Red
    }
    
} finally {
    # 清理
    if (Test-Path $workDir) {
        Remove-Item -Recurse -Force $workDir
    }
}

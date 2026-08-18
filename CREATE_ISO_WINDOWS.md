# CyanxOS - Windows 纯原生 ISO 制作指南

## 方法 1：使用 Rufus（推荐，最简单）

### 步骤：
1. **下载 Rufus**
   - 官网：https://rufus.ie/
   - 下载便携版（无需安装）

2. **准备 ISO 文件**
   ```powershell
   # 在 CyanxOS 目录运行
   .\build.ps1
   ```

3. **使用 Rufus 创建**
   - 打开 Rufus
   - 选择"磁盘或 ISO 模式"
   - 选择 `isodir` 文件夹
   - 点击"开始"

---

## 方法 2：使用 UltraISO（软碟通）

### 步骤：
1. **下载 UltraISO**
   - 官网：https://www.ultraiso.com/
   - 有免费试用版

2. **创建 ISO**
   - 打开 UltraISO
   - 文件 → 新建 → 光盘映像
   - 将 `isodir` 文件夹拖入
   - 操作 → 添加引导文件 → 选择 GRUB 引导
   - 文件 → 另存为 → `CyanxOS.iso`

---

## 方法 3：使用 AnyBurn（免费）

### 步骤：
1. **下载 AnyBurn**
   - 官网：http://www.anyburn.com/
   - 完全免费

2. **创建 ISO**
   - 选择"创建光盘映像文件"
   - 添加 `isodir` 中的所有文件
   - 设置引导信息
   - 创建 ISO

---

## 方法 4：使用 PowerShell 脚本（高级）

### 使用 oscdimg（微软官方工具）

1. **下载 Windows ADK**
   - 下载地址：https://learn.microsoft.com/zh-cn/windows-hardware/get-started/adk-install
   - 安装"部署工具和映像处理"

2. **运行脚本**
   ```powershell
   # 创建 ISO 的 PowerShell 脚本
   .\create-iso.ps1
   ```

---

## 方法 5：使用 QEMU 直接测试（无需 ISO）

如果只是为了测试，可以直接用 QEMU：

### 安装 QEMU for Windows
1. 下载：https://www.qemu.org/download/#windows
2. 安装后添加到 PATH

### 直接启动内核
```powershell
# 方法 1：直接加载内核（推荐）
qemu-system-i386 -kernel build/kernel.bin

# 方法 2：使用 ISO 目录
qemu-system-i386 -cdrom isodir

# 方法 3：创建虚拟硬盘
qemu-img create -f qcow2 cyanxos.img 64M
qemu-system-i386 -hda cyanxos.img -kernel build/kernel.bin
```

---

## 快速测试脚本

创建一个 `run-qemu.ps1` 脚本：

```powershell
# CyanxOS QEMU 启动脚本

$QEMU = "qemu-system-i386"

# 检查 QEMU 是否安装
try {
    $null = Get-Command $QEMU -ErrorAction Stop
} catch {
    Write-Host "错误：未找到 QEMU，请安装 QEMU for Windows" -ForegroundColor Red
    Write-Host "下载地址：https://www.qemu.org/download/#windows" -ForegroundColor Yellow
    exit 1
}

# 检查内核是否存在
if (!(Test-Path "build/kernel.bin")) {
    Write-Host "内核不存在，正在构建..." -ForegroundColor Cyan
    .\build.ps1
}

# 启动 QEMU
Write-Host "启动 CyanxOS..." -ForegroundColor Green
& $QEMU `
    -kernel "build/kernel.bin" `
    -m 64M `
    -serial stdio `
    -no-reboot `
    -no-shutdown

# 等待进程结束
Start-Sleep -Seconds 2
```

使用方法：
```powershell
.\run-qemu.ps1
```

---

## 完整的 Windows 原生工作流

### 1. 构建内核
```powershell
.\build.ps1
```

### 2. 测试（使用 QEMU）
```powershell
.\run-qemu.ps1
```

### 3. 创建 ISO（使用 UltraISO 或其他工具）
- 手动操作或使用 GUI 工具

### 4. 在虚拟机中测试 ISO
- VirtualBox
- VMware
- Hyper-V

---

## 推荐工具清单

| 工具 | 用途 | 费用 | 推荐度 |
|------|------|------|--------|
| **QEMU** | 测试内核 | 免费 | ⭐⭐⭐⭐⭐ |
| **Rufus** | 创建启动盘 | 免费 | ⭐⭐⭐⭐⭐ |
| **UltraISO** | 编辑 ISO | 付费/试用 | ⭐⭐⭐⭐ |
| **AnyBurn** | 创建 ISO | 免费 | ⭐⭐⭐⭐ |
| **VirtualBox** | 虚拟机测试 | 免费 | ⭐⭐⭐⭐⭐ |
| **oscdimg** | 命令行创建 ISO | 免费 | ⭐⭐⭐ |

---

## 常见问题

### Q1: GRUB 引导文件在哪里？
A: GRUB 的引导镜像通常在 GRUB 安装目录的 `i386-pc` 文件夹中。
   - MSYS2: `/mingw64/lib/grub/i386-pc/`
   - 或者从 GRUB4DOS 获取

### Q2: 如何验证 ISO 是否正确？
A: 使用 QEMU 测试：
   ```powershell
   qemu-system-i386 -cdrom CyanxOS.iso
   ```

### Q3: 创建 ISO 后无法启动？
A: 检查：
   1. GRUB 配置文件路径是否正确
   2. 内核文件是否在正确位置
   3. ISO 是否正确设置了引导扇区

### Q4: 没有 GRUB 工具怎么办？
A: 可以使用 GRUB4DOS 或 syslinux 作为替代引导加载程序。

---

## 最简单的方案（强烈推荐）

**如果你只是想测试：**
```powershell
# 1. 安装 QEMU for Windows
# 2. 运行
.\build.ps1
qemu-system-i386 -kernel build/kernel.bin
```

**如果你需要 ISO 文件：**
1. 使用 Rufus 或 UltraISO
2. 将 `isodir` 文件夹制作成 ISO
3. 在 VirtualBox/VMware 中测试

**不需要 Linux 容器！**

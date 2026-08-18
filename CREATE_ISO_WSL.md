# CyanxOS - 使用 WSL Debian 创建 ISO

## 📋 前提条件

### 1. 安装 WSL 和 Debian
```powershell
# 在 PowerShell 中运行（需要管理员权限）
wsl --install -d Debian

# 重启电脑后，设置用户名和密码
wsl -d Debian
```

### 2. 安装必要的工具
```bash
# 在 WSL Debian 中运行
sudo apt update
sudo apt install -y grub-pc-bin grub2-common xorriso
```

### 3. 验证安装
```bash
which grub-mkrescue
which xorriso
```

---

## 🚀 快速开始

### 方法 1: 一键构建和测试（推荐）⭐

```powershell
# 在 Windows PowerShell 中运行
.\test-iso.ps1
```

这个脚本会：
1. 自动构建内核
2. 使用 WSL 创建 ISO
3. 启动 QEMU 进行测试

### 方法 2: 分步操作

#### 步骤 1: 构建内核
```powershell
.\build.ps1
```

#### 步骤 2: 创建 ISO
```powershell
wsl -d Debian /mnt/c/Users/Zjq01/Desktop/code/CyanxOS/create-iso-wsl.sh
```

#### 步骤 3: 测试 ISO
```powershell
qemu-system-i386 -cdrom CyanxOS.iso
```

---

## 📁 文件说明

| 文件 | 用途 |
|------|------|
| `create-iso-wsl.sh` | WSL ISO 创建脚本 |
| `test-iso.ps1` | 一键构建 + 测试脚本 |
| `build.ps1` | 内核构建脚本 |
| `CyanxOS.iso` | 生成的可启动 ISO 文件 |
| `isodir/` | ISO 目录结构 |

---

## 🔧 工作原理

### ISO 创建流程

```
Windows PowerShell
    ↓
1. build.ps1
   - 编译 C 代码 (MinGW)
   - 汇编代码 (NASM)
   - 链接生成 kernel.bin
   - 复制到 isodir/boot/
   
2. create-iso-wsl.sh (WSL)
   - 检查 grub-mkrescue
   - 检查 xorriso
   - 运行 grub-mkrescue
   - 生成 CyanxOS.iso
   
3. test-iso.ps1
   - 启动 QEMU
   - 从 ISO 加载
```

### GRUB Multiboot 配置

```grub
menuentry "CyanxOS" {
    multiboot /boot/cyanos.bin
}
```

GRUB 会将内核加载到内存地址 `0x100000` (1MB)，然后跳转到入口点。

---

## 🐛 故障排除

### 问题 1: grub-mkrescue 未找到

**解决方案:**
```bash
sudo apt update
sudo apt install -y grub-pc-bin grub2-common
```

### 问题 2: ISO 创建失败

**检查:**
```bash
# 确认 isodir 存在
ls /mnt/c/Users/Zjq01/Desktop/code/CyanxOS/isodir

# 确认内核存在
ls /mnt/c/Users/Zjq01/Desktop/code/CyanxOS/isodir/boot/cyanxos.bin
```

### 问题 3: QEMU 无法启动

**解决方案:**
```powershell
# 安装 QEMU for Windows
# 访问: https://www.qemu.org/download/#windows

# 或使用 Chocolatey
choco install qemu
```

### 问题 4: WSL 路径问题

**确保:**
- Windows 路径转换为 WSL 路径：`C:\Users\...` → `/mnt/c/Users/...`
- 脚本中的路径与实际路径匹配

---

## 📊 ISO 内容

创建成功后，ISO 包含以下文件：

```
CyanxOS.iso/
├── boot/
│   ├── cyanxos.bin      # 内核镜像 (49KB)
│   └── grub/
│       └── grub.cfg     # GRUB 配置文件
└── [GRUB 引导数据]
```

---

## 🎯 高级选项

### 自定义 ISO 名称

编辑 `create-iso-wsl.sh`:
```bash
OUTPUT_ISO="$WINDOWS_PATH/MyCustomOS.iso"
```

### 添加更多 GRUB 选项

编辑 `isodir/boot/grub/grub.cfg`:
```grub
menuentry "CyanxOS (Debug)" {
    multiboot /boot/cyanxos.bin
    # 添加调试参数
}
```

### 使用不同的引导加载程序

替换为 syslinux、rEFInd 等：
```bash
# 示例：使用 syslinux
syslinux --isohybrid --install CyanxOS.iso
```

---

## 🔄 自动化工作流

### 创建快捷方式

在桌面创建 `Build CyanxOS.bat`:
```batch
@echo off
cd /d %USERPROFILE%\Desktop\code\CyanxOS
powershell -ExecutionPolicy Bypass -File .\test-iso.ps1
```

### 添加到 PATH

```powershell
# 永久添加到 PATH
$env:Path += ";$env:USERPROFILE\Desktop\code\CyanxOS"
[Environment]::SetEnvironmentVariable("Path", $env:Path, [EnvironmentVariableTarget]::User)
```

---

## 📝 日志和调试

### 查看详细日志

```bash
# 在 WSL 中运行
wsl -d Debian bash -x /mnt/c/Users/Zjq01/Desktop/code/CyanxOS/create-iso-wsl.sh
```

### 保存构建日志

```powershell
.\build.ps1 2>&1 | Out-File -FilePath build.log
.\test-iso.ps1 2>&1 | Out-File -FilePath test.log
```

---

## ✅ 验证清单

- [ ] WSL Debian 已安装
- [ ] grub-pc-bin 已安装
- [ ] xorriso 已安装
- [ ] 内核编译成功 (`build/kernel.bin`)
- [ ] ISO 目录结构正确 (`isodir/boot/cyanxos.bin`)
- [ ] ISO 文件已创建 (`CyanxOS.iso`, ~10MB)
- [ ] QEMU 可以启动 ISO
- [ ] 系统正常引导并显示欢迎信息

---

## 🎓 学习资源

- [GRUB Multiboot 规范](https://www.gnu.org/software/grub/manual/multiboot/multiboot.html)
- [OSDev Wiki](https://wiki.osdev.org/)
- [QEMU 文档](https://www.qemu.org/docs/)
- [WSL 文档](https://learn.microsoft.com/en-us/windows/wsl/)

---

## 📞 技术支持

如果遇到问题：
1. 查看故障排除部分
2. 检查构建日志
3. 确认所有依赖项已安装
4. 参考 OSDev 论坛

---

**最后更新**: 2026 年 5 月 3 日  
**版本**: 1.0  
**作者**: CyanxOS Team

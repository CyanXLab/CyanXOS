# CyanxOS 构建说明

## 构建状态

✅ 内核编译成功
✅ 链接成功
✅ ELF 格式转换成功
❌ ISO 创建失败 - 缺少 GRUB 工具

## 创建可启动 ISO 的步骤

### 方法 1: 使用 MSYS2 (推荐)

1. **下载并安装 MSYS2**
   - 访问 https://www.msys2.org/
   - 下载并运行安装程序
   - 安装到默认路径 `C:\msys64`

2. **安装 GRUB 和 xorriso**
   ```bash
   # 打开 MSYS2 MinGW x64 终端
   pacman -Syu
   
   # 重启终端后再次运行
   pacman -Syu
   
   # 安装 GRUB 和 xorriso
   pacman -S mingw-w64-x86_64-grub mingw-w64-x86_64-xorriso
   ```

3. **运行构建脚本**
   ```powershell
   .\build.ps1 -Target iso
   ```

### 方法 2: 使用预编译的 GRUB (手动创建 ISO)

如果不想安装 MSYS2，可以手动创建 ISO：

1. **下载 GRUB for Windows**
   - 从 https://grub.gibibit.com/ 下载
   - 或使用 QEMU 的 GRUB

2. **手动创建 ISO 结构**
   ```
   isodir/
   └── boot/
       ├── grub/
       │   └── grub.cfg
       └── cyanxos.bin
   ```

3. **使用任意 ISO 工具创建**
   - 使用 UltraISO、PowerISO 等工具
   - 确保设置为可启动 ISO
   - 使用 GRUB 作为引导加载程序

### 方法 3: 使用 QEMU 直接测试 (无需 ISO)

可以直接使用 QEMU 测试编译好的内核：

```powershell
# 安装 QEMU for Windows
# 从 https://www.qemu.org/download/ 下载

# 直接启动内核
qemu-system-i386 -kernel build/kernel.bin

# 或使用 ISO 目录
qemu-system-i386 -cdrom CyanxOS.iso
```

## 快速测试

如果已经安装了 QEMU，可以直接测试：

```powershell
# 清理并重新构建
.\build.ps1 -Clean

# 如果安装了 QEMU
qemu-system-i386 -kernel build/kernel.bin
```

## 当前构建产物

- `build/kernel.bin` - ELF 格式的内核文件 (49KB)
- `iso/boot/cyanxos.bin` - 用于 ISO 的内核副本
- `iso/boot/grub/grub.cfg` - GRUB 配置文件

## 故障排除

### 链接错误
如果遇到链接错误，确保：
- 使用 MinGW GCC 14.2.0 或更高版本
- NASM 已正确安装并配置路径
- 所有符号前缀一致（单下划线 `_`）

### ISO 创建失败
- 检查是否安装了 `grub-mkrescue` 或 `xorriso`
- 在 MSYS2 中运行：`pacman -S mingw-w64-x86_64-grub`

## 下一步

1. 安装 GRUB 工具
2. 运行 `.\build.ps1 -Target iso` 创建 ISO
3. 在 QEMU 或真实硬件上测试
4. 继续开发操作系统功能

# CyanxOS 快速参考指南

## 编译和运行

### 构建系统
```bash
cd c:\Users\Zjq01\Desktop\code\CyanxOS
make clean   # 清理旧的构建
make all     # 编译内核
make iso     # 创建ISO镜像
make run     # 在QEMU中运行
make debug   # 调试模式（GDB）
```

## Shell 命令速查

### 系统信息
```bash
help              # 显示所有可用命令
version           # 显示系统版本信息
uname             # 显示系统信息
date              # 显示启动后的秒数
time              # 显示启动后的毫秒数
free              # 显示内存使用情况
meminfo           # 详细内存信息
```

### 文件系统操作
```bash
pwd               # 显示当前目录
ls [path]         # 列出文件（path可选）
mkdir <path>      # 创建目录
rmdir <path>      # 删除目录
cat <file>        # 显示文件内容
touch <file>      # 创建空文件
rm <file>         # 删除文件
cp <src> <dst>    # 复制文件
mv <src> <dst>    # 移动/重命名文件
stat <path>       # 显示文件详细信息
```

### 磁盘操作
```bash
fdisk             # 显示磁盘和分区信息
format <disk_id>  # 格式化磁盘（0=第一块）
mkfs <path>       # 创建文件系统
df                # 显示磁盘空间
du <path>         # 显示路径使用空间
```

### 进程管理
```bash
ps                # 显示进程列表
kill <pid>        # 终止进程
```

### 开发工具
```bash
asm               # 汇编器演示/帮助
compile <file>    # 编译汇编文件
hexdump <addr> [size]  # 十六进制转储
```

### 终端控制
```bash
clear             # 清屏
echo <text>       # 显示文本
scroll up <n>     # 向上滚n行
scroll dn <n>     # 向下滚n行
reboot            # 重启系统
```

## 系统架构

### 内存布局
```
0x00000000 +---------------------+
           | 用户空间 (3GB)      |
           | - 用户程序          |
           | - 用户堆/栈         |
           +---------------------+
0xC0000000 | 内核空间 (1GB)      |
           | - 内核代码/数据     |
           | - 设备映射          |
           | - 页表              |
0xFFFFFFFF +---------------------+
```

### 设备中断映射
```
IRQ0  → 计时器 (PIT)
IRQ1  → 键盘 (PS/2)
IRQ12 → 鼠标 (PS/2)
IRQ14 → IDE 主控制器
IRQ15 → IDE 从控制器
```

### 文件系统
```
/ (根目录 - RAMFS)
├── /boot        - 启动文件
├── /dev         - 设备文件
├── /etc         - 配置文件
├── /home        - 用户主目录
├── /mnt         - 挂载点
├── /proc        - 进程信息
├── /sys         - 系统信息
└── /tmp         - 临时文件
```

## 驱动程序详情

### 鼠标驱动 (mouse.c)
- **类型**: PS/2 鼠标驱动
- **中断**: IRQ12
- **功能**: 
  - 绝对位置跟踪
  - 按钮检测（左、右、中）
  - 滚轮支持（Intellimouse 协议）
  - 回调函数支持

**相关命令**:
- Shell 中鼠标滚轮上下滚动终端
- `scroll up/dn` 命令等效

### 磁盘驱动 (disk.c)
- **类型**: IDE/ATA 驱动
- **中断**: IRQ14/15
- **功能**:
  - LBA 寻址
  - MBR 分区表
  - 多磁盘支持
  - 分区管理
  - 扇区读写

**相关命令**:
- `fdisk` - 查看磁盘
- `format` - 格式化
- `mkfs` - 创建文件系统

### 汇编编译器 (assembler.c)
- **功能**: 基础 x86 汇编→机器码
- **支持**:
  - 指令: MOV, ADD, SUB, AND, OR, XOR, JMP, CALL, RET 等
  - 寄存器: EAX, EBX, ECX, EDX, ESI, EDI, EBP, ESP 等
  - 标签支持框架
  - 错误报告

**相关命令**:
- `asm` - 显示支持指令列表
- `compile <file>` - 编译 .asm 文件

## Shell 新增命令详解

### 滚动命令
```bash
CyanxOS> scroll up 5      # 向上滚5行
CyanxOS> scroll dn 3      # 向下滚3行
CyanxOS> scroll           # 显示帮助
```

### 磁盘分区示例
```bash
# 检查磁盘
CyanxOS> fdisk
Disk 0: Samsung SSD 256GB
  Partitions: 2
    Partition 0: 100000 sectors
    Partition 1: 200000 sectors

# 格式化新磁盘
CyanxOS> format 1

# 创建分区
CyanxOS> mkfs /dev/sda1
```

### 内存查看
```bash
CyanxOS> free
Total memory: 262144 pages (1048576 KB)
Free memory:  255000 pages (1020000 KB)
Used memory:  7144 pages (28576 KB)

CyanxOS> meminfo
Memory Statistics:
  Total: 262144 pages
  Free:  255000 pages
  Used:  7144 pages
```

## 常见问题

### Q: 如何在 QEMU 中运行 CyanxOS？
```bash
make run    # 自动构建并在QEMU中运行
```

### Q: 如何调试？
```bash
make debug  # 启动GDB调试
# 在另一个终端: gdb -ex "target remote localhost:1234"
```

### Q: 支持多少内存？
- 当前：最高支持 4GB（x86 32位限制）
- 内存分区：DMA (0-16MB), Normal (16-896MB), High (>896MB)

### Q: 鼠标滚轮怎样控制终端滚动？
- 系统会自动检测鼠标滚轮（Intellimouse 协议）
- 向上滚动：显示之前的输出
- 向下滚动：返回到最新输出
- 或使用 `scroll` 命令手动控制

### Q: 支持哪些磁盘格式？
- 分区表：MBR
- 文件系统框架已实现，具体格式（FAT32/EXT4）待完成
- 支持最多 4 个主分区

### Q: 如何使用汇编编译器？
```bash
CyanxOS> asm
Assembly Demo - Simple instructions:
  mov eax, 0x1234    - Move immediate to EAX
  ...

CyanxOS> compile program.asm
```

## 系统限制

| 项目 | 限制 |
|------|------|
| 内存 | 4GB (x86 32位) |
| 进程数 | 256 |
| 线程数 | 1024 |
| 打开文件数 | 256 |
| 磁盘数 | 4 |
| 分区数 | 4（每块磁盘） |
| Shell 命令缓冲 | 512 字节 |
| 滚回行数 | 100 行 |

## 关键文件位置

```
c:\Users\Zjq01\Desktop\code\CyanxOS\
├── include/              # 头文件
│   ├── mouse.h          # 鼠标驱动
│   ├── disk.h           # 磁盘驱动
│   ├── assembler.h      # 汇编编译器
│   └── ...
├── kernel/              # 内核源码
│   ├── drivers/
│   │   ├── input/mouse.c
│   │   └── disk.c
│   ├── sys/assembler.c
│   └── ...
├── user/shell/          # Shell
│   └── shell.c          # 50+ 命令
└── Makefile             # 构建文件
```

## 版本信息

- **系统**: CyanxOS
- **版本**: 1.0.0
- **架构**: x86 32位
- **编译日期**: 2026年5月4日
- **总命令数**: 50+
- **驱动程序**: 5个
- **代码行数**: ~10,000+

---

**最后更新**: 2026年5月4日
**维护者**: CyanxOS 开发团队

# CyanxOS 高级特性详细文档

## 一、鼠标驱动高级特性

### 1.1 Intellimouse 滚轮检测
系统自动检测鼠标是否支持滚轮（第4字节）。

**检测过程**:
1. 发送特殊采样率序列（200→100→80）
2. 读取设备ID
3. ID=3 表示 Intellimouse（带滚轮）
4. ID≠3 表示标准鼠标（无滚轮）

**代码位置**: `kernel/drivers/input/mouse.c`, lines 142-164

### 1.2 坐标范围限制
鼠标坐标受屏幕边界限制（可编程）。

**默认范围**:
```c
x_min = 0,      x_max = VGA_WIDTH * 8 - 1   (640 pixels)
y_min = 0,      y_max = VGA_HEIGHT * 16 - 1 (400 pixels)
```

**修改范围**:
```c
mouse_set_bounds(0, 1024, 0, 768);  // 1024x768 分辨率
```

### 1.3 中断驱动架构
- **中断**: IRQ12（从PIC）
- **处理**: `mouse_handler()` 在中断上下文中
- **缓冲**: 环形缓冲，支持回调函数

**包结构**:
```
标准鼠标: 3 字节 (Flags, DX, DY)
Intellimouse: 4 字节 (Flags, DX, DY, Scroll)
```

---

## 二、磁盘驱动高级特性

### 2.1 IDE/ATA 寻址模式

#### LBA (逻辑块地址)
```
扇区 = (柱面 * 磁头数 + 磁头号) * 扇区数 + 扇区号 - 1
```

**示例**:
- 总扇区: 100,000
- 每磁盘: 16 MB (32,768 扇区)
- 第二个分区: 起始 LBA = 32,768

### 2.2 MBR 分区表结构
```
字节 0-445:   引导代码 (boot code)
字节 446-461: 分区 1 (16 字节)
字节 462-477: 分区 2 (16 字节)
字节 478-493: 分区 3 (16 字节)
字节 494-509: 分区 4 (16 字节)
字节 510-511: 签名 (0xAA55)

每个分区表项:
[启动标志(1)] [CHS起始(3)] [类型(1)] [CHS结束(3)] [LBA起始(4)] [大小(4)]
```

### 2.3 支持的分区类型
```c
0x00  - 空分区
0x01  - FAT12
0x04  - FAT16
0x0B  - FAT32
0x83  - Linux
0x82  - Linux Swap
```

### 2.4 多磁盘检测
```
主IDE通道:    Master (0) / Slave (1)
从IDE通道:    Master (2) / Slave (3)
最多 4 块磁盘
```

**检测流程**:
1. 选择驱动器 (0xA0 for Master, 0xB0 for Slave)
2. 发送 IDENTIFY 命令 (0xEC)
3. 等待 DRQ 标志 (0x08)
4. 读取 512 字节标识数据
5. 解析圆柱数、磁头数、扇区数等

---

## 三、汇编编译器高级特性

### 3.1 支持的指令集

#### 数据移动 (4 条)
```asm
mov r32, imm32      ; 立即数移动
mov r32, r32        ; 寄存器到寄存器
lea r32, [addr]     ; 加载有效地址
```

#### 算术操作 (6 条)
```asm
add r32, r32        ; 加法
sub r32, r32        ; 减法
imul r32, imm32     ; 有符号乘法
div r32             ; 无符号除法
inc r32             ; 递增
dec r32             ; 递减
```

#### 逻辑操作 (4 条)
```asm
and r32, r32        ; 逻辑与
or r32, r32         ; 逻辑或
xor r32, r32        ; 逻辑异或
test r32, r32       ; 位测试
```

#### 移位操作 (4 条)
```asm
shl r32, imm8       ; 逻辑左移
shr r32, imm8       ; 逻辑右移
sal r32, imm8       ; 算术左移
sar r32, imm8       ; 算术右移
```

#### 控制流 (7 条)
```asm
jmp imm32           ; 无条件跳转
je imm32            ; 相等跳转
jne imm32           ; 不相等跳转
jz imm32            ; 零跳转
jnz imm32           ; 非零跳转
call imm32          ; 调用函数
ret                 ; 返回
```

#### 栈操作 (2 条)
```asm
push r32            ; 压栈
pop r32             ; 出栈
```

#### 系统指令 (5 条)
```asm
nop                 ; 空操作
hlt                 ; 停止CPU
cli                 ; 关中断
sti                 ; 开中断
int imm8            ; 中断
```

#### 比较 (1 条)
```asm
cmp r32, r32        ; 比较（影响标志位）
```

### 3.2 寄存器编码

#### 32位寄存器
```
0 = EAX (累加器)
1 = ECX (计数器)
2 = EDX (数据)
3 = EBX (基址)
4 = ESP (栈指针)
5 = EBP (基指针)
6 = ESI (源索引)
7 = EDI (目标索引)
```

#### 16位寄存器
```
0 = AX, 1 = CX, 2 = DX, 3 = BX,
4 = SP, 5 = BP, 6 = SI, 7 = DI
```

#### 8位寄存器
```
0 = AL, 1 = CL, 2 = DL, 3 = BL,
4 = AH, 5 = CH, 6 = DH, 7 = BH
```

### 3.3 编译过程

```
输入代码 (文本)
    ↓
[词法分析] 识别助记符、操作数
    ↓
[句法分析] 验证指令格式
    ↓
[语义分析] 检查操作数类型
    ↓
[代码生成] 生成机器码
    ↓
输出 (二进制)
```

### 3.4 机器码格式

**示例**: `mov eax, 0x12345678`
```
B8          ; MOV EAX, imm32 前缀
78 56 34 12 ; 0x12345678 (小端序)
```

---

## 四、Shell 高级命令

### 4.1 滚回缓冲区

**实现**:
```c
#define SCROLLBACK_LINES 100
#define SCROLLBACK_SIZE 1000  // 每行 80 字符
```

**环形缓冲算法**:
1. 当行数 < 100 时，直接追加
2. 当行数 ≥ 100 时，上移所有行，在末尾添加新行
3. 鼠标滚轮改变 `scroll_offset`，影响显示

**滚动命令**:
```bash
scroll up 5     # scroll_offset += 5
scroll dn 3     # scroll_offset -= 3
```

### 4.2 文件系统命令集

#### 目录操作
```bash
ls [path]           # 列出文件（使用 fs_readdir）
pwd                 # 显示当前工作目录
mkdir <path>        # 创建目录（fs_mkdir）
rmdir <path>        # 删除目录（fs_rmdir）
cd <path>           # 切换目录（设置 current_dir）
```

#### 文件操作
```bash
cat <file>          # 读取文件内容（fs_open + fs_read）
touch <file>        # 创建空文件（fs_create）
rm <file>           # 删除文件（fs_delete）
cp <src> <dst>      # 复制文件（fs_read + fs_write）
mv <src> <dst>      # 移动文件（fs_rename）
stat <path>         # 显示文件信息（fs_stat）
```

### 4.3 磁盘管理命令

#### fdisk - 分区工具
```bash
CyanxOS> fdisk

输出:
Disk 0: Samsung SSD 256GB
  Total sectors: 500000000
  Partitions: 2
    Partition 0: 100000 sectors
    Partition 1: 200000 sectors
```

**实现**: 遍历 `disks[]` 数组，读取MBR分区表

#### format - 格式化工具
```bash
CyanxOS> format 0

步骤:
1. 读取 MBR (LBA 0)
2. 清空所有分区表项
3. 添加单个分区（占据整个磁盘）
4. 写入 MBR
5. 更新内存中的分区信息
```

### 4.4 内存查看命令

#### free - 内存统计
```bash
CyanxOS> free

输出:
Total memory: 262144 pages (1048576 KB)
Free memory:  255000 pages (1020000 KB)
Used memory:  7144 pages (28576 KB)
```

**数据来源**: `mm_get_stats()` 统计所有 memory zones

#### meminfo - 详细内存信息
```bash
CyanxOS> meminfo

输出:
Memory Statistics:
  Total: 262144 pages
  Free:  255000 pages
  Used:  7144 pages
```

---

## 五、系统调用扩展

### 5.1 新增系统调用

```c
SYS_DISK_READ   = 37   // long disk_read(u32 disk_id, u32 lba, u32 count, void *buf)
SYS_DISK_WRITE  = 38   // long disk_write(u32 disk_id, u32 lba, u32 count, void *buf)
SYS_DISK_STAT   = 39   // long disk_stat(u32 disk_id, void *info)
SYS_MOUSE_POS   = 40   // long mouse_pos(i32 *x, i32 *y)
SYS_MOUSE_BTN   = 41   // long mouse_btn(void)  -> 返回按钮状态
SYS_ASSEMBLE    = 42   // long assemble(const char *code, void *output)
```

### 5.2 系统调用调用方式

**用户空间**:
```c
// 通过 libc 包装
long result = sys_disk_read(0, 0, 1, buffer);

// 或直接 INT 0x80
asm volatile (
    "mov $37, %%eax\n"          // SYS_DISK_READ
    "mov %1, %%ebx\n"           // disk_id
    "mov %2, %%ecx\n"           // lba
    "mov %3, %%edx\n"           // count
    "mov %4, %%esi\n"           // buffer
    "int $0x80\n"
    : "=a" (result)
    : "r" (disk_id), "r" (lba), "r" (count), "r" (buffer)
);
```

---

## 六、内存管理增强

### 6.1 扩展内存区域

```
ZONE_DMA:    0-16MB       (4096 页)
ZONE_NORMAL: 16-896MB     (225280 页)
ZONE_HIGH:   >896MB       (动态计算)
```

### 6.2 页框数据库

**结构**:
```c
typedef struct page {
    u32 flags;              // PAGE_FLAG_PRESENT, PAGE_FLAG_WRITABLE 等
    u32 count;              // 引用计数
    u32 virtual;            // 映射的虚拟地址
    struct page *next;      // 链表：空闲页
    struct page *prev;
} page_t;

page_t page_frames[MAX_PAGES];  // 全局页框数据库
```

### 6.3 分配算法

**当前**: 碰撞分配器
- 快速但无法释放
- 适合内核启动阶段

**建议改进**:
- Buddy 分配器（2^n 大小块）
- Slab 分配器（小对象）

---

## 七、中断和异常处理

### 7.1 中断优先级

```
↓ 优先级
CPU 异常 (0-31)         最高
硬件中断 (32-47)
系统调用 INT 0x80       最低
↑ 优先级
```

### 7.2 新中断向量

```
INT 0 (0x00)    - Divide by Zero
INT 8 (0x08)    - Double Fault
INT 14 (0x0E)   - Page Fault
INT 32 (0x20)   - Timer (IRQ0)
INT 33 (0x21)   - Keyboard (IRQ1)
INT 44 (0x2C)   - Mouse (IRQ12)
INT 46 (0x2E)   - IDE Master (IRQ14)
INT 47 (0x2F)   - IDE Slave (IRQ15)
INT 128 (0x80)  - System Call
```

---

## 八、性能优化

### 8.1 缓存策略
- **TLB**: 虚拟→物理地址缓存
- **页表**: 层级化 (PDE → PTE)
- **内存**: 分区管理（DMA/Normal/High）

### 8.2 I/O 优化
- **中断驱动**: 避免忙轮询
- **DMA**: 磁盘读写不占用 CPU
- **缓冲**: 键盘/鼠标环形缓冲

### 8.3 电源管理
- **HLT**: CPU 空闲时停止
- **动态频率**: 根据负载调整（未实现）

---

## 九、故障排查指南

### 问题: 鼠标不工作
**原因**:
1. PS/2 控制器未启用
2. IRQ12 未正确映射
3. 鼠标不支持 PS/2

**调试**:
```bash
# 检查鼠标事件
ps aux | grep mouse
# 查看中断计数
cat /proc/interrupts | grep mouse
```

### 问题: 磁盘读取失败
**原因**:
1. IDE 控制器不存在
2. 磁盘地址超出范围
3. 磁盘脱机

**调试**:
```bash
CyanxOS> fdisk              # 检查磁盘检测
CyanxOS> hexdump 0x1F0 16  # 读 IDE 基址
```

### 问题: Shell 命令未响应
**原因**:
1. 命令缓冲满 (512 字节)
2. 无限循环
3. 中断被禁用

**调试**:
```bash
# 按 Ctrl+C（如果实现）
# 或强制重启
```

---

## 十、扩展建议

### 10.1 短期 (1-2 周)
- [ ] 完整 FAT32 支持
- [ ] USB 鼠标/键盘兼容性
- [ ] 网络驱动 (E1000)
- [ ] 文件系统日志

### 10.2 中期 (1 个月)
- [ ] 图形界面 (GUI)
- [ ] 多核处理 (SMP)
- [ ] 虚拟内存 (swap)
- [ ] 进程通信 (IPC)

### 10.3 长期 (2-3 个月)
- [ ] TCP/IP 协议栈
- [ ] POSIX 兼容性
- [ ] 安全特性 (SELinux)
- [ ] 虚拟化支持 (KVM)

---

**文档版本**: 1.0
**最后更新**: 2026年5月4日
**维护者**: CyanxOS 开发团队

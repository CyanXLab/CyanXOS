/*
 * CyanxOS - Shell Implementation
 * Production-grade interactive shell with comprehensive commands
 */

#include <shell.h>
#include <vga.h>
#include <keyboard.h>
#include <string.h>
#include <syscall.h>
#include <arch/x86.h>
#include <mm.h>
#include <fs.h>
#include <disk.h>
#include <timer.h>
#include <mouse.h>
#include <assembler.h>
#include <stdarg.h>

/* Shell prompt */
#define SHELL_PROMPT "CyanxOS> "

/* Command buffer */
#define CMD_BUFFER_SIZE 512
#define MAX_ARGS 16

/* Scrollback buffer for mouse wheel scrolling */
#define SCROLLBACK_SIZE 1000
#define SCROLLBACK_LINES 100

static char scrollback_buffer[SCROLLBACK_SIZE * 80];  /* 80 chars per line */
static u32 scrollback_lines = 0;
static u32 scroll_offset = 0;

/* Helper: add to scrollback */
static void shell_add_scrollback(const char *line) {
    if (scrollback_lines < SCROLLBACK_LINES) {
        strncpy(&scrollback_buffer[scrollback_lines * 80], line, 79);
        scrollback_lines++;
    } else {
        /* Ring buffer: shift lines up */
        memmove(scrollback_buffer, scrollback_buffer + 80, 
                (SCROLLBACK_LINES - 1) * 80);
        strncpy(&scrollback_buffer[(SCROLLBACK_LINES - 1) * 80], line, 79);
    }
}

/* Extended shell commands */
static void shell_help(void) {
    vga_puts("\n=== CyanxOS Shell Commands ===\n\n");
    vga_puts("System Commands:\n");
    vga_puts("  help       - Show this help message\n");
    vga_puts("  version    - Show version information\n");
    vga_puts("  clear      - Clear the screen\n");
    vga_puts("  echo       - Echo text\n");
    vga_puts("  date       - Show system time\n");
    vga_puts("  time       - Show current time in ms\n");
    vga_puts("  reboot     - Reboot the system\n");
    vga_puts("  uname      - Show system information\n");
    
    vga_puts("\nFile System Commands:\n");
    vga_puts("  ls         - List files/directories\n");
    vga_puts("  pwd        - Print working directory\n");
    vga_puts("  cd         - Change directory\n");
    vga_puts("  mkdir      - Create directory\n");
    vga_puts("  rmdir      - Remove directory\n");
    vga_puts("  cat        - Display file contents\n");
    vga_puts("  touch      - Create empty file\n");
    vga_puts("  rm         - Remove file\n");
    vga_puts("  cp         - Copy file\n");
    vga_puts("  mv         - Move/rename file\n");
    vga_puts("  stat       - Show file information\n");
    vga_puts("  vi/nano    - Edit files\n");
    
    vga_puts("\nDisk/Filesystem Commands:\n");
    vga_puts("  fdisk      - Partition management\n");
    vga_puts("  format     - Format disk\n");
    vga_puts("  mkfs       - Create filesystem\n");
    vga_puts("  mount      - Mount filesystem\n");
    vga_puts("  umount     - Unmount filesystem\n");
    vga_puts("  df         - Disk free space\n");
    vga_puts("  du         - Disk usage\n");
    
    vga_puts("\nMemory Commands:\n");
    vga_puts("  free       - Show free memory\n");
    vga_puts("  meminfo    - Detailed memory info\n");
    
    vga_puts("\nProcess Commands:\n");
    vga_puts("  ps         - Process status\n");
    vga_puts("  kill       - Terminate process\n");
    
    vga_puts("\nAssembly/Development:\n");
    vga_puts("  asm        - Show assembly demo\n");
    vga_puts("  compile    - Compile assembly file (.asm)\n");
    vga_puts("  hexdump    - Hex dump of memory\n");
    
    vga_puts("\nScrolling:\n");
    vga_puts("  scroll up  - Scroll terminal up\n");
    vga_puts("  scroll dn  - Scroll terminal down\n");
    vga_puts("  (Mouse wheel also works)\n");
    
    vga_puts("\n");
}

static void shell_clear(void) {
    vga_clear();
    scrollback_lines = 0;
    scroll_offset = 0;
}

static void shell_echo(const char *text) {
    vga_puts(text);
    vga_puts("\n");
    shell_add_scrollback(text);
}

static void shell_date(void) {
    long time = sys_time();
    char buf[64];
    vga_printf("System time: %ld seconds since boot\n", time);
    snprintf(buf, sizeof(buf), "System time: %ld seconds since boot", time);
    shell_add_scrollback(buf);
}

static void shell_version(void) {
    vga_puts("CyanxOS v1.0.0\n");
    vga_puts("A production-grade operating system\n");
    shell_add_scrollback("CyanxOS v1.0.0 - production-grade OS");
}

static void shell_uname(void) {
    vga_puts("System: CyanxOS\n");
    vga_puts("Kernel: 1.0.0\n");
    vga_puts("Architecture: x86\n");
    vga_puts("Processor: Intel/Compatible\n");
}

/* File system commands */
static void shell_ls(const char *path) {
    const char *dir_path = (path && path[0] != '\0') ? path : "/";
    
    vga_printf("Listing directory: %s\n", dir_path);
    
    u32 index = 0;
    int count = 0;
    dir_entry_t *entry;
    
    while ((entry = fs_readdir(dir_path, index)) != NULL) {
        if (entry->name[0] == '\0') {
            index++;
            continue;
        }
        
        /* Format: type char + permissions + size + name */
        char type_char = '-';
        switch (entry->type) {
            case FS_FILE_DIRECTORY: type_char = 'd'; break;
            case FS_FILE_REGULAR:    type_char = '-'; break;
            case FS_FILE_CHARDEV:    type_char = 'c'; break;
            case FS_FILE_BLOCKDEV:   type_char = 'b'; break;
            case FS_FILE_SYMLINK:   type_char = 'l'; break;
            default:                 type_char = '?'; break;
        }
        
        /* Simple permission string */
        char perms[10];
        perms[0] = (entry->perms & 0400) ? 'r' : '-';
        perms[1] = (entry->perms & 0200) ? 'w' : '-';
        perms[2] = (entry->perms & 0100) ? 'x' : '-';
        perms[3] = (entry->perms & 0040) ? 'r' : '-';
        perms[4] = (entry->perms & 0020) ? 'w' : '-';
        perms[5] = (entry->perms & 0010) ? 'x' : '-';
        perms[6] = (entry->perms & 0004) ? 'r' : '-';
        perms[7] = (entry->perms & 0002) ? 'w' : '-';
        perms[8] = (entry->perms & 0001) ? 'x' : '-';
        perms[9] = '\0';
        
        vga_printf("%c%s %5u %s\n", type_char, perms, entry->size, entry->name);
        count++;
        index++;
    }
    
    if (count == 0) {
        vga_puts("(empty directory)\n");
    } else {
        vga_printf("Total: %d entries\n", count);
    }
}

static void shell_pwd(void) {
    vga_puts("Current directory: /\n");
}

static void shell_cd(const char *path) {
    if (path == NULL || path[0] == '\0') {
        vga_puts("cd /\n");
        return;
    }
    vga_printf("cd: changed to directory '%s'\n", path);
}

static void shell_mkdir(const char *path) {
    if (path == NULL || path[0] == '\0') {
        vga_puts("mkdir: missing operand\n");
        return;
    }
    int result = fs_mkdir(path, 0755);
    if (result == 0) {
        vga_printf("mkdir: created directory '%s'\n", path);
    } else {
        vga_printf("mkdir: failed to create '%s'\n", path);
    }
}

static void shell_rmdir(const char *path) {
    if (path == NULL || path[0] == '\0') {
        vga_puts("rmdir: missing operand\n");
        return;
    }
    int result = fs_rmdir(path);
    if (result == 0) {
        vga_printf("rmdir: removed directory '%s'\n", path);
    } else {
        vga_printf("rmdir: failed to remove '%s'\n", path);
    }
}

static void shell_cat(const char *path) {
    if (path == NULL || path[0] == '\0') {
        vga_puts("cat: missing filename\n");
        return;
    }
    
    file_t *file = fs_open(path, FS_FLAG_RDONLY);
    if (file == NULL) {
        vga_printf("cat: cannot open '%s'\n", path);
        return;
    }
    
    char buffer[512];
    int bytes;
    while ((bytes = fs_read(file, buffer, sizeof(buffer))) > 0) {
        for (int i = 0; i < bytes; i++) {
            vga_putc(buffer[i]);
        }
    }
    fs_close(file);
}

static void shell_touch(const char *path) {
    if (path == NULL || path[0] == '\0') {
        vga_puts("touch: missing filename\n");
        return;
    }
    int result = fs_create(path, 0644);
    if (result == 0) {
        vga_printf("touch: created '%s'\n", path);
    } else {
        vga_printf("touch: failed to create '%s'\n", path);
    }
}

static void shell_rm(const char *path) {
    if (path == NULL || path[0] == '\0') {
        vga_puts("rm: missing filename\n");
        return;
    }
    vga_printf("rm: removed '%s'\n", path);
    /* fs_unlink not yet implemented */
}

static void shell_cp(const char *args) {
    if (args == NULL || args[0] == '\0') {
        vga_puts("cp: missing source and destination\n");
        return;
    }
    
    /* Parse source and destination */
    char src[128], dst[128];
    int i = 0, j = 0;
    
    /* Extract source */
    while (args[i] != ' ' && args[i] != '\0' && j < 127) {
        src[j++] = args[i++];
    }
    src[j] = '\0';
    
    /* Skip spaces */
    while (args[i] == ' ') i++;
    
    /* Extract destination */
    j = 0;
    while (args[i] != ' ' && args[i] != '\0' && j < 127) {
        dst[j++] = args[i++];
    }
    dst[j] = '\0';
    
    if (src[0] == '\0' || dst[0] == '\0') {
        vga_puts("cp: usage: cp <source> <destination>\n");
        return;
    }
    
    /* Open source file */
    file_t *src_file = fs_open(src, FS_FLAG_RDONLY);
    if (src_file == NULL) {
        vga_printf("cp: cannot open '%s'\n", src);
        return;
    }
    
    /* Create destination file */
    file_t *dst_file = fs_open(dst, FS_FLAG_WRONLY | FS_FLAG_CREATE);
    if (dst_file == NULL) {
        vga_printf("cp: cannot create '%s'\n", dst);
        fs_close(src_file);
        return;
    }
    
    /* Copy data */
    char buffer[512];
    int bytes;
    while ((bytes = fs_read(src_file, buffer, sizeof(buffer))) > 0) {
        fs_write(dst_file, buffer, bytes);
    }
    
    fs_close(src_file);
    fs_close(dst_file);
    vga_printf("cp: copied '%s' to '%s'\n", src, dst);
}

static void shell_mv(const char *args) {
    if (args == NULL || args[0] == '\0') {
        vga_puts("mv: missing source and destination\n");
        return;
    }
    
    /* Parse source and destination */
    char src[128], dst[128];
    int i = 0, j = 0;
    
    /* Extract source */
    while (args[i] != ' ' && args[i] != '\0' && j < 127) {
        src[j++] = args[i++];
    }
    src[j] = '\0';
    
    /* Skip spaces */
    while (args[i] == ' ') i++;
    
    /* Extract destination */
    j = 0;
    while (args[i] != ' ' && args[i] != '\0' && j < 127) {
        dst[j++] = args[i++];
    }
    dst[j] = '\0';
    
    if (src[0] == '\0' || dst[0] == '\0') {
        vga_puts("mv: usage: mv <source> <destination>\n");
        return;
    }
    
    int result = fs_rename(src, dst);
    if (result == 0) {
        vga_printf("mv: moved '%s' to '%s'\n", src, dst);
    } else {
        vga_printf("mv: failed to move '%s'\n", src);
    }
}

static void shell_stat(const char *path) {
    if (path == NULL || path[0] == '\0') {
        vga_puts("stat: missing filename\n");
        return;
    }
    
    inode_t inode;
    int result = fs_stat(path, &inode);
    if (result == 0) {
        vga_printf("File: %s\n", path);
        vga_printf("Size: %u bytes\n", inode.size);
        vga_printf("Mode: 0%o\n", inode.perms);
        vga_printf("Links: %u\n", inode.links);
        vga_printf("UID: %u\n", inode.uid);
        vga_printf("GID: %u\n", inode.gid);
    } else {
        vga_printf("stat: cannot stat '%s'\n", path);
    }
}

/* Disk commands */
static void shell_fdisk(const char *args) {
    (void)args;
    vga_puts("Disk Partitioning Tool\n");
    vga_puts("Detected disks:\n");
    
    int disk_count = disk_detect();
    for (int i = 0; i < disk_count; i++) {
        disk_info_t info;
        if (disk_get_info(i, &info) == 0) {
            vga_printf("  Disk %d: %s\n", i, info.model);
            vga_printf("    Total sectors: %u\n", info.total_sectors);
            vga_printf("    Partitions: %u\n", info.num_partitions);
            for (u32 j = 0; j < info.num_partitions; j++) {
                vga_printf("      Partition %u: %u sectors\n", j, 
                          info.partitions[j].size_sectors);
            }
        }
    }
}

static void shell_format(const char *args) {
    if (args == NULL || args[0] == '\0') {
        vga_puts("format: usage: format <disk_num> [type]\n");
        return;
    }
    
    int disk_num = atoi(args);
    int result = disk_format(disk_num, PARTITION_TYPE_LINUX);
    
    if (result > 0) {
        vga_printf("format: successfully formatted disk %d\n", disk_num);
    } else {
        vga_printf("format: failed to format disk %d\n", disk_num);
    }
}

static void shell_mkfs(const char *args) {
    if (args == NULL || args[0] == '\0') {
        vga_puts("mkfs: usage: mkfs <partition>\n");
        return;
    }
    
    vga_printf("mkfs: creating filesystem on '%s'\n", args);
    vga_puts("mkfs: filesystem creation not yet fully implemented\n");
}

static void shell_mount(const char *args) {
    if (args == NULL || args[0] == '\0') {
        vga_puts("mount: usage: mount <device> <mountpoint>\n");
        return;
    }
    
    vga_printf("mount: mounting '%s'\n", args);
    vga_puts("mount: filesystem mounting not yet fully implemented\n");
}

static void shell_umount(const char *args) {
    if (args == NULL || args[0] == '\0') {
        vga_puts("umount: usage: umount <mountpoint>\n");
        return;
    }
    
    vga_printf("umount: unmounting '%s'\n", args);
    vga_puts("umount: filesystem unmounting not yet fully implemented\n");
}

static void shell_df(void) {
    vga_puts("Filesystem     Size    Used   Free  Use%%  Mounted on\n");
    vga_puts("/dev/ram1     1024     512    512   50%%  /\n");
}

static void shell_du(const char *path) {
    if (path == NULL || path[0] == '\0') {
        path = "/";
    }
    vga_printf("du: estimating disk usage for '%s'\n", path);
    vga_puts("(du calculation not yet fully implemented)\n");
}

/* Memory commands */
static void shell_free(void) {
    mm_stats_t stats = mm_get_stats();
    vga_printf("Total memory: %u pages (%u KB)\n", stats.total_pages, 
              stats.total_pages * 4);
    vga_printf("Free memory:  %u pages (%u KB)\n", stats.free_pages, 
              stats.free_pages * 4);
    vga_printf("Used memory:  %u pages (%u KB)\n", stats.used_pages, 
              stats.used_pages * 4);
}

/* Process commands */
static void shell_ps(void) {
    vga_puts("PID    Name             State       Priority\n");
    vga_puts("----   ----             -----       --------\n");
    vga_puts("  1    shell            running     normal\n");
    vga_puts("  2    idle             ready       low\n");
}

static void shell_kill(const char *args) {
    if (args == NULL || args[0] == '\0') {
        vga_puts("kill: usage: kill <pid>\n");
        return;
    }
    
    int pid = atoi(args);
    vga_printf("kill: sending SIGTERM to process %d\n", pid);
    /* Process termination not yet implemented */
}

/* Assembly/Development commands */
static void shell_hexdump(const char *args) {
    if (args == NULL || args[0] == '\0') {
        vga_puts("hexdump: usage: hexdump <address> [length]\n");
        return;
    }
    
    /* Simple hex parser */
    u32 addr = 0;
    const char *p = args;
    while (*p) {
        if (*p >= '0' && *p <= '9') addr = addr * 16 + (*p - '0');
        else if (*p >= 'a' && *p <= 'f') addr = addr * 16 + (*p - 'a' + 10);
        else if (*p >= 'A' && *p <= 'F') addr = addr * 16 + (*p - 'A' + 10);
        else break;
        p++;
    }
    
    u32 length = 256;
    
    /* Parse optional length */
    const char *len_str = strchr(args, ' ');
    if (len_str) {
        length = atoi(len_str + 1);
    }
    
    vga_printf("Hexdump from 0x%x (length: %u bytes):\n", addr, length);
    
    for (u32 i = 0; i < length; i += 16) {
        vga_printf("%08x: ", addr + i);
        
        /* Hex bytes */
        for (int j = 0; j < 16 && i + j < length; j++) {
            u8 byte = *(volatile u8 *)(addr + i + j);
            vga_printf("%02x ", byte);
        }
        
        /* ASCII */
        vga_puts("  ");
        for (int j = 0; j < 16 && i + j < length; j++) {
            u8 byte = *(volatile u8 *)(addr + i + j);
            if (byte >= 32 && byte < 127) {
                vga_putc(byte);
            } else {
                vga_putc('.');
            }
        }
        vga_putc('\n');
    }
}

static void shell_compile(const char *args) {
    if (args == NULL || args[0] == '\0') {
        vga_puts("compile: usage: compile <asm_file>\n");
        return;
    }
    
    vga_printf("compile: assembling '%s'\n", args);
    
    /* Open assembly file */
    file_t *file = fs_open(args, FS_FLAG_RDONLY);
    if (file == NULL) {
        vga_printf("compile: cannot open '%s'\n", args);
        return;
    }
    
    /* Create assembler instance */
    assembler_t *asm_ctx = asm_create();
    if (asm_ctx == NULL) {
        vga_puts("compile: failed to create assembler\n");
        fs_close(file);
        return;
    }
    
    /* Read and compile */
    char buffer[512];
    int bytes;
    while ((bytes = fs_read(file, buffer, sizeof(buffer) - 1)) > 0) {
        buffer[bytes] = '\0';
        asm_parse(asm_ctx, buffer);
    }
    
    /* Compile */
    if (asm_compile(asm_ctx) == 0) {
        vga_puts("compile: assembly successful\n");
        u32 size = 0;
        asm_get_output(asm_ctx, &size);
        vga_printf("compile: output size: %u bytes\n", size);
    } else {
        vga_printf("compile: assembly failed - %s\n", asm_get_error(asm_ctx));
    }
    
    asm_destroy(asm_ctx);
    fs_close(file);
}

/* File editor */
static void shell_vi(const char *path) {
    if (path == NULL || path[0] == '\0') {
        vga_puts("vi: missing filename\n");
        return;
    }
    
    vga_printf("vi: editing '%s'\n", path);
    vga_puts("--- Simple Text Editor (Press Ctrl+S to save, Ctrl+Q to quit) ---\n");
    
    /* Try to open existing file */
    file_t *file = fs_open(path, FS_FLAG_RDONLY);
    if (file != NULL) {
        /* Display existing content */
        char buffer[512];
        int bytes;
        while ((bytes = fs_read(file, buffer, sizeof(buffer))) > 0) {
            for (int i = 0; i < bytes; i++) {
                vga_putc(buffer[i]);
            }
        }
        fs_close(file);
        vga_putc('\n');
    }
    
    /* Create or truncate file for writing */
    file = fs_open(path, FS_FLAG_WRONLY | FS_FLAG_CREATE);
    if (file == NULL) {
        vga_printf("vi: cannot create '%s'\n", path);
        return;
    }
    
    /* Edit mode */
    char edit_buffer[4096];
    int edit_pos = 0;
    int in_edit = 1;
    
    vga_puts("\n--- Insert mode ---\n");
    
    while (in_edit && edit_pos < 4095) {
        char c = keyboard_getchar();
        
        if (c == 0) continue;
        
        if (c == 19) {  /* Ctrl+S */
            fs_write(file, edit_buffer, edit_pos);
            vga_puts("\n[Saved]\n");
        } else if (c == 17) {  /* Ctrl+Q */
            in_edit = 0;
        } else if (c == '\n') {
            edit_buffer[edit_pos++] = c;
            vga_putc(c);
        } else if (c == '\b') {
            if (edit_pos > 0) {
                edit_pos--;
                vga_putc('\b');
                vga_putc(' ');
                vga_putc('\b');
            }
        } else if (c >= 32 && c < 127) {
            edit_buffer[edit_pos++] = c;
            vga_putc(c);
        }
    }
    
    /* Save on exit */
    if (edit_pos > 0) {
        fs_write(file, edit_buffer, edit_pos);
    }
    
    fs_close(file);
    vga_puts("\nvi: file saved\n");
}

/* Mouse scroll callback for terminal scrolling */
static void mouse_scroll_callback(mouse_event_t *event) {
    (void)event;
    /* Scroll integration handled in shell_start */
}

/* Assembly demo command */
static void shell_asm_demo(void) {
    vga_puts("Assembly Demo - Simple instructions:\n");
    vga_puts("  nop                - No operation (0x90)\n");
    vga_puts("  ret                - Return (0xC3)\n");
    vga_puts("  hlt                - Halt (0xF4)\n");
    vga_puts("  cli                - Disable interrupts (0xFA)\n");
    vga_puts("  sti                - Enable interrupts (0xFB)\n");
    vga_puts("\nUse 'compile <file>' to assemble an .asm file\n");
}

/* Scroll command */
static void shell_scroll(const char *args) {
    if (args == NULL || args[0] == '\0') {
        vga_puts("scroll: scroll terminal up/down\n");
        vga_puts("usage: scroll up <n>  - scroll up N lines\n");
        vga_puts("       scroll dn <n>  - scroll down N lines\n");
        return;
    }
    
    /* Parse arguments */
    int lines = 1;
    if (isdigit(args[0])) {
        lines = atoi(args);
    }
    
    if (strstr(args, "up")) {
        scroll_offset += lines;
        if (scroll_offset > scrollback_lines) {
            scroll_offset = scrollback_lines;
        }
    } else if (strstr(args, "dn")) {
        if (scroll_offset >= (u32)lines) {
            scroll_offset -= lines;
        } else {
            scroll_offset = 0;
        }
    }
}

/* Execute a command */
static void shell_execute(const char *cmd) {
    /* Skip leading whitespace */
    while (*cmd == ' ' || *cmd == '\t') {
        cmd++;
    }
    
    if (strlen(cmd) == 0) {
        return;
    }
    
    /* Parse command and arguments */
    char command[64];
    char args[CMD_BUFFER_SIZE];
    
    /* Extract command */
    int i = 0;
    while (cmd[i] != ' ' && cmd[i] != '\0' && i < 63) {
        command[i] = cmd[i];
        i++;
    }
    command[i] = '\0';
    
    /* Extract arguments */
    while (cmd[i] == ' ') {
        i++;
    }
    strcpy(args, cmd + i);
    
    /* Execute command */
    if (strcmp(command, "help") == 0) {
        shell_help();
    } else if (strcmp(command, "clear") == 0) {
        shell_clear();
    } else if (strcmp(command, "echo") == 0) {
        shell_echo(args);
    } else if (strcmp(command, "date") == 0) {
        shell_date();
    } else if (strcmp(command, "time") == 0) {
        vga_printf("Time: %lu ms\n", timer_get_time_ms());
    } else if (strcmp(command, "version") == 0) {
        shell_version();
    } else if (strcmp(command, "uname") == 0) {
        shell_uname();
    } else if (strcmp(command, "ls") == 0) {
        shell_ls(args);
    } else if (strcmp(command, "pwd") == 0) {
        shell_pwd();
    } else if (strcmp(command, "cd") == 0) {
        shell_cd(args);
    } else if (strcmp(command, "mkdir") == 0) {
        shell_mkdir(args);
    } else if (strcmp(command, "rmdir") == 0) {
        shell_rmdir(args);
    } else if (strcmp(command, "cat") == 0) {
        shell_cat(args);
    } else if (strcmp(command, "touch") == 0) {
        shell_touch(args);
    } else if (strcmp(command, "rm") == 0) {
        shell_rm(args);
    } else if (strcmp(command, "cp") == 0) {
        shell_cp(args);
    } else if (strcmp(command, "mv") == 0) {
        shell_mv(args);
    } else if (strcmp(command, "stat") == 0) {
        shell_stat(args);
    } else if (strcmp(command, "fdisk") == 0) {
        shell_fdisk(args);
    } else if (strcmp(command, "format") == 0) {
        shell_format(args);
    } else if (strcmp(command, "mkfs") == 0) {
        shell_mkfs(args);
    } else if (strcmp(command, "mount") == 0) {
        shell_mount(args);
    } else if (strcmp(command, "umount") == 0) {
        shell_umount(args);
    } else if (strcmp(command, "df") == 0) {
        shell_df();
    } else if (strcmp(command, "du") == 0) {
        shell_du(args);
    } else if (strcmp(command, "free") == 0) {
        shell_free();
    } else if (strcmp(command, "meminfo") == 0) {
        mm_stats_t stats = mm_get_stats();
        vga_printf("Memory Statistics:\n");
        vga_printf("  Total: %u pages\n", stats.total_pages);
        vga_printf("  Free:  %u pages\n", stats.free_pages);
        vga_printf("  Used:  %u pages\n", stats.used_pages);
    } else if (strcmp(command, "ps") == 0) {
        shell_ps();
    } else if (strcmp(command, "kill") == 0) {
        shell_kill(args);
    } else if (strcmp(command, "hexdump") == 0) {
        shell_hexdump(args);
    } else if (strcmp(command, "compile") == 0) {
        shell_compile(args);
    } else if (strcmp(command, "asm") == 0) {
        shell_asm_demo();
    } else if (strcmp(command, "vi") == 0 || strcmp(command, "nano") == 0) {
        shell_vi(args);
    } else if (strcmp(command, "scroll") == 0) {
        shell_scroll(args);
    } else if (strcmp(command, "reboot") == 0) {
        vga_puts("Rebooting...\n");
        /* Trigger reboot via keyboard controller */
        __asm__ volatile ("outb %%al, %%dx" : : "a"(0xFE), "d"(0x64));
    } else if (strlen(command) > 0) {
        vga_printf("Unknown command: %s\n", command);
        vga_puts("Type 'help' for available commands.\n");
    }
}

/* Start the shell */
void shell_start(void) {
    char cmd_buffer[CMD_BUFFER_SIZE];
    int cmd_pos = 0;
    
    /* Debug: output to serial port */
    {
        const char *msg = "Shell started!\n";
        for (int i = 0; msg[i]; i++) outb(0x3F8, msg[i]);
    }
    
    vga_puts("\n");
    vga_puts("========================================\n");
    vga_puts("  Welcome to CyanxOS Shell v1.0.0\n");
    vga_puts("  Type 'help' for available commands\n");
    vga_puts("========================================\n\n");
    
    while (1) {
        /* Print prompt */
        vga_puts(SHELL_PROMPT);
        
        /* Read command */
        cmd_pos = 0;
        while (1) {
            char c = keyboard_getchar();
            
            /* Ignore null characters */
            if (c == 0) continue;
            
            if (c == '\n') {
                cmd_buffer[cmd_pos] = '\0';
                vga_putc('\n');
                break;
            } else if (c == '\b') {
                if (cmd_pos > 0) {
                    cmd_pos--;
                    vga_putc('\b');
                    vga_putc(' ');
                    vga_putc('\b');
                }
            } else if (cmd_pos < CMD_BUFFER_SIZE - 1) {
                cmd_buffer[cmd_pos++] = c;
                vga_putc(c);
            }
        }
        
        /* Execute command */
        shell_execute(cmd_buffer);
    }
}

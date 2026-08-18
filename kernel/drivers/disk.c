/*
 * CyanxOS - IDE/ATA Disk Driver Implementation
 * Hard disk and partition support
 */

#include <disk.h>
#include <arch/x86.h>
#include <vga.h>
#include <mm.h>
#include <string.h>

/* Disk devices */
static disk_info_t disks[4];  /* Up to 4 disks (2 primary, 2 secondary) */
static u32 num_disks = 0;

/* Identify command helper */
static int ide_identify(int controller, int drive_type) {
    u16 base = (controller == 0) ? IDE_PRIMARY_BASE : IDE_SECONDARY_BASE;
    u16 ctrl = (controller == 0) ? IDE_PRIMARY_CTRL : IDE_SECONDARY_CTRL;
    
    /* Select drive */
    outb(base + IDE_DRIVE_HEAD, (drive_type == DISK_TYPE_MASTER) ? 0xA0 : 0xB0);
    
    /* Small delay */
    for (int i = 0; i < 1000; i++) __asm__ volatile("nop");
    
    /* Clear interrupt flag */
    outb(ctrl, 0x02);
    
    /* Send identify command */
    outb(base + IDE_COMMAND, IDE_CMD_IDENTIFY);
    
    /* Wait for response */
    u32 timeout = 100000;
    u8 status;
    
    while (timeout--) {
        status = inb(base + IDE_ALT_STATUS);
        if ((status & IDE_SR_ERR) != 0) {
            return -1;  /* Error or device not present */
        }
        if ((status & IDE_SR_DRQ) != 0) {
            break;  /* Data ready */
        }
        if ((status & IDE_SR_BSY) == 0 && status == 0) {
            return -1;  /* No device */
        }
    }
    
    if (timeout == 0 || (status & IDE_SR_DRQ) == 0) {
        return -1;  /* Timeout */
    }
    
    /* Read identification data */
    u16 *buffer = (u16 *)kmalloc(512);
    if (buffer == NULL) {
        return -1;
    }
    
    for (int i = 0; i < 256; i++) {
        buffer[i] = inw(base + IDE_DATA);
    }
    
    /* Parse identification data */
    disk_info_t *disk = &disks[num_disks];
    memset(disk, 0, sizeof(disk_info_t));
    
    /* Model (bytes 54-93) */
    for (int i = 0; i < 40; i += 2) {
        disk->model[i] = ((u8 *)buffer)[54 + i + 1];
        disk->model[i + 1] = ((u8 *)buffer)[54 + i];
    }
    disk->model[40] = '\0';
    
    /* Serial (bytes 20-39) */
    for (int i = 0; i < 20; i += 2) {
        disk->serial[i] = ((u8 *)buffer)[20 + i + 1];
        disk->serial[i + 1] = ((u8 *)buffer)[20 + i];
    }
    disk->serial[20] = '\0';
    
    /* Geometry */
    disk->cylinders = buffer[1];
    disk->heads = buffer[3];
    disk->sectors = buffer[6];
    disk->total_sectors = buffer[60] | ((u32)buffer[61] << 16);
    
    disk->type = drive_type;
    disk->controller = controller;
    disk->num_partitions = 0;
    
    kfree(buffer);
    return num_disks++;
}

/* Initialize disk subsystem */
void disk_init(void) {
    vga_puts("Initializing disk subsystem...\n");
    
    /* Detect IDE controllers */
    disk_detect();
}

/* Detect disks */
int disk_detect(void) {
    num_disks = 0;
    
    /* Check primary controller */
    if (ide_identify(0, DISK_TYPE_MASTER) >= 0) {
        vga_printf("Found disk: %s\n", disks[num_disks - 1].model);
    }
    if (ide_identify(0, DISK_TYPE_SLAVE) >= 0) {
        vga_printf("Found disk: %s\n", disks[num_disks - 1].model);
    }
    
    /* Check secondary controller */
    if (ide_identify(1, DISK_TYPE_MASTER) >= 0) {
        vga_printf("Found disk: %s\n", disks[num_disks - 1].model);
    }
    if (ide_identify(1, DISK_TYPE_SLAVE) >= 0) {
        vga_printf("Found disk: %s\n", disks[num_disks - 1].model);
    }
    
    return num_disks;
}

/* Get disk info */
int disk_get_info(int disk_id, disk_info_t *info) {
    if (disk_id < 0 || disk_id >= (int)num_disks || info == NULL) {
        return -1;
    }
    
    memcpy(info, &disks[disk_id], sizeof(disk_info_t));
    return 0;
}

/* Read sectors */
int disk_read_sectors(int disk_id, u32 lba, u32 count, void *buffer) {
    if (disk_id < 0 || disk_id >= (int)num_disks || buffer == NULL) {
        return -1;
    }
    
    disk_info_t *disk = &disks[disk_id];
    u16 base = (disk->controller == 0) ? IDE_PRIMARY_BASE : IDE_SECONDARY_BASE;
    
    /* Select drive */
    u8 drive_head = (disk->type == DISK_TYPE_MASTER) ? 0xE0 : 0xF0;
    outb(base + IDE_DRIVE_HEAD, drive_head | ((lba >> 24) & 0x0F));
    
    for (int i = 0; i < 1000; i++) __asm__ volatile("nop");
    
    /* Set up read command */
    outb(base + IDE_SECTOR_COUNT, (u8)count);
    outb(base + IDE_SECTOR_NUM, (u8)(lba & 0xFF));
    outb(base + IDE_CYLINDER_LO, (u8)((lba >> 8) & 0xFF));
    outb(base + IDE_CYLINDER_HI, (u8)((lba >> 16) & 0xFF));
    
    /* Send read command */
    outb(base + IDE_COMMAND, IDE_CMD_READ_SECTORS);
    
    /* Read data */
    u16 *buf = (u16 *)buffer;
    
    for (u32 i = 0; i < count; i++) {
        /* Wait for data ready */
        u32 timeout = 100000;
        while (timeout--) {
            u8 status = inb(base + IDE_ALT_STATUS);
            if ((status & IDE_SR_ERR) != 0) {
                return -1;
            }
            if ((status & IDE_SR_DRQ) != 0) {
                break;
            }
        }
        
        if (timeout == 0) {
            return -1;  /* Timeout */
        }
        
        /* Read sector (256 words = 512 bytes) */
        for (int j = 0; j < 256; j++) {
            *buf++ = inw(base + IDE_DATA);
        }
    }
    
    return count;
}

/* Write sectors */
int disk_write_sectors(int disk_id, u32 lba, u32 count, const void *buffer) {
    if (disk_id < 0 || disk_id >= (int)num_disks || buffer == NULL) {
        return -1;
    }
    
    disk_info_t *disk = &disks[disk_id];
    u16 base = (disk->controller == 0) ? IDE_PRIMARY_BASE : IDE_SECONDARY_BASE;
    
    /* Select drive */
    u8 drive_head = (disk->type == DISK_TYPE_MASTER) ? 0xE0 : 0xF0;
    outb(base + IDE_DRIVE_HEAD, drive_head | ((lba >> 24) & 0x0F));
    
    for (int i = 0; i < 1000; i++) __asm__ volatile("nop");
    
    /* Set up write command */
    outb(base + IDE_SECTOR_COUNT, (u8)count);
    outb(base + IDE_SECTOR_NUM, (u8)(lba & 0xFF));
    outb(base + IDE_CYLINDER_LO, (u8)((lba >> 8) & 0xFF));
    outb(base + IDE_CYLINDER_HI, (u8)((lba >> 16) & 0xFF));
    
    /* Send write command */
    outb(base + IDE_COMMAND, IDE_CMD_WRITE_SECTORS);
    
    /* Write data */
    const u16 *buf = (const u16 *)buffer;
    
    for (u32 i = 0; i < count; i++) {
        /* Wait for ready */
        u32 timeout = 100000;
        while (timeout--) {
            u8 status = inb(base + IDE_ALT_STATUS);
            if ((status & IDE_SR_ERR) != 0) {
                return -1;
            }
            if ((status & IDE_SR_DRQ) != 0) {
                break;
            }
        }
        
        if (timeout == 0) {
            return -1;
        }
        
        /* Write sector */
        for (int j = 0; j < 256; j++) {
            outw(base + IDE_DATA, *buf++);
        }
    }
    
    return count;
}

/* Format disk */
int disk_format(int disk_id, u32 partition_type) {
    if (disk_id < 0 || disk_id >= (int)num_disks) {
        return -1;
    }
    
    /* Create MBR */
    mbr_t *mbr = (mbr_t *)kmalloc(512);
    if (mbr == NULL) {
        return -1;
    }
    
    memset(mbr, 0, sizeof(mbr_t));
    
    /* Add single partition covering entire disk */
    disk_info_t *disk = &disks[disk_id];
    mbr->partitions[0].boot_flag = 0x00;
    mbr->partitions[0].type = partition_type;
    mbr->partitions[0].lba_start = 1;
    mbr->partitions[0].lba_size = disk->total_sectors - 1;
    
    mbr->signature = 0xAA55;
    
    /* Write MBR to sector 0 */
    int result = disk_write_sectors(disk_id, 0, 1, mbr);
    kfree(mbr);
    
    if (result > 0) {
        /* Parse and update partition info */
        disk->num_partitions = 1;
        disk->partitions[0].start_lba = 1;
        disk->partitions[0].size_sectors = disk->total_sectors - 1;
        disk->partitions[0].type = partition_type;
    }
    
    return result;
}

/* Create partition */
int disk_create_partition(int disk_id, u32 start_lba, u32 size_sectors, u8 type) {
    if (disk_id < 0 || disk_id >= (int)num_disks) {
        return -1;
    }
    
    disk_info_t *disk = &disks[disk_id];
    if (disk->num_partitions >= 4) {
        return -1;  /* Too many partitions */
    }
    
    /* Read MBR */
    mbr_t *mbr = (mbr_t *)kmalloc(512);
    if (mbr == NULL) {
        return -1;
    }
    
    if (disk_read_sectors(disk_id, 0, 1, mbr) <= 0) {
        kfree(mbr);
        return -1;
    }
    
    /* Add partition */
    int idx = disk->num_partitions;
    mbr->partitions[idx].boot_flag = 0x00;
    mbr->partitions[idx].type = type;
    mbr->partitions[idx].lba_start = start_lba;
    mbr->partitions[idx].lba_size = size_sectors;
    mbr->signature = 0xAA55;
    
    /* Write MBR back */
    if (disk_write_sectors(disk_id, 0, 1, mbr) > 0) {
        disk->num_partitions++;
        disk->partitions[idx].start_lba = start_lba;
        disk->partitions[idx].size_sectors = size_sectors;
        disk->partitions[idx].type = type;
    }
    
    kfree(mbr);
    return disk->num_partitions - 1;
}

/* Delete partition */
int disk_delete_partition(int disk_id, int partition_num) {
    if (disk_id < 0 || disk_id >= (int)num_disks) {
        return -1;
    }
    
    disk_info_t *disk = &disks[disk_id];
    if (partition_num < 0 || partition_num >= (int)disk->num_partitions) {
        return -1;
    }
    
    /* Read MBR */
    mbr_t *mbr = (mbr_t *)kmalloc(512);
    if (mbr == NULL) {
        return -1;
    }
    
    if (disk_read_sectors(disk_id, 0, 1, mbr) <= 0) {
        kfree(mbr);
        return -1;
    }
    
    /* Mark partition as empty */
    mbr->partitions[partition_num].type = PARTITION_TYPE_EMPTY;
    mbr->partitions[partition_num].lba_start = 0;
    mbr->partitions[partition_num].lba_size = 0;
    
    /* Shift remaining partitions */
    for (int i = partition_num; i < (int)disk->num_partitions - 1; i++) {
        disk->partitions[i] = disk->partitions[i + 1];
        mbr->partitions[i] = mbr->partitions[i + 1];
    }
    disk->num_partitions--;
    
    /* Write MBR back */
    disk_write_sectors(disk_id, 0, 1, mbr);
    kfree(mbr);
    return 0;
}

/* Mount partition as filesystem */
int disk_mount_partition(int disk_id, int partition_num, const char *path) {
    (void)disk_id;
    (void)partition_num;
    (void)path;
    
    /* This would be implemented with actual filesystem support */
    return -1;
}
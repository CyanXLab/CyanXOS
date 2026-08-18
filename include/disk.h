/*
 * CyanxOS - IDE/ATA Disk Driver Header
 * Hard disk and partition support
 */

#ifndef DISK_H
#define DISK_H

#include <cyanxos.h>

/* IDE controller base ports */
#define IDE_PRIMARY_BASE    0x1F0
#define IDE_PRIMARY_CTRL    0x3F6
#define IDE_SECONDARY_BASE  0x170
#define IDE_SECONDARY_CTRL  0x376

/* IDE registers */
#define IDE_DATA            0x00
#define IDE_ERROR           0x01
#define IDE_FEATURES        0x01
#define IDE_SECTOR_COUNT    0x02
#define IDE_SECTOR_NUM      0x03
#define IDE_CYLINDER_LO     0x04
#define IDE_CYLINDER_HI     0x05
#define IDE_DRIVE_HEAD      0x06
#define IDE_STATUS          0x07
#define IDE_COMMAND         0x07
#define IDE_CONTROL         0x06
#define IDE_ALT_STATUS      0x06

/* IDE commands */
#define IDE_CMD_READ_SECTORS    0x20
#define IDE_CMD_WRITE_SECTORS   0x30
#define IDE_CMD_IDENTIFY        0xEC
#define IDE_CMD_FLUSH_CACHE     0xE7

/* IDE status flags */
#define IDE_SR_ERR              0x01
#define IDE_SR_IDX              0x02
#define IDE_SR_CORR             0x04
#define IDE_SR_DRQ              0x08  /* Data ready */
#define IDE_SR_SRV              0x10
#define IDE_SR_DF               0x20
#define IDE_SR_RDY              0x40
#define IDE_SR_BSY              0x80  /* Busy */

/* Disk types */
#define DISK_TYPE_MASTER        0x00
#define DISK_TYPE_SLAVE         0x01

/* Partition types */
#define PARTITION_TYPE_EMPTY    0x00
#define PARTITION_TYPE_FAT12    0x01
#define PARTITION_TYPE_FAT16    0x04
#define PARTITION_TYPE_FAT32    0x0B
#define PARTITION_TYPE_LINUX    0x83
#define PARTITION_TYPE_SWAP     0x82

/* MBR partition entry */
typedef struct {
    u8 boot_flag;       /* 0x80 = bootable */
    u8 chs_start[3];    /* CHS address of start */
    u8 type;            /* Partition type */
    u8 chs_end[3];      /* CHS address of end */
    u32 lba_start;      /* LBA of start */
    u32 lba_size;       /* Size in sectors */
} __attribute__((packed)) mbr_partition_t;

/* MBR structure */
typedef struct {
    u8 code[446];                       /* Boot code */
    mbr_partition_t partitions[4];      /* 4 primary partitions */
    u16 signature;                      /* 0xAA55 */
} __attribute__((packed)) mbr_t;

/* Partition info */
typedef struct {
    u32 start_lba;
    u32 size_sectors;
    u8 type;
    char name[32];
} partition_info_t;

/* Disk info */
typedef struct {
    u32 cylinders;
    u32 heads;
    u32 sectors;
    u32 total_sectors;
    char model[40];
    char serial[20];
    u8 type;
    int controller;
    partition_info_t partitions[4];
    u32 num_partitions;
} disk_info_t;

/* Initialize disk subsystem */
void disk_init(void);

/* Detect disks */
int disk_detect(void);

/* Get disk info */
int disk_get_info(int disk_id, disk_info_t *info);

/* Read sectors */
int disk_read_sectors(int disk_id, u32 lba, u32 count, void *buffer);

/* Write sectors */
int disk_write_sectors(int disk_id, u32 lba, u32 count, const void *buffer);

/* Format disk */
int disk_format(int disk_id, u32 partition_type);

/* Create partition */
int disk_create_partition(int disk_id, u32 start_lba, u32 size_sectors, u8 type);

/* Delete partition */
int disk_delete_partition(int disk_id, int partition_num);

/* Mount partition as filesystem */
int disk_mount_partition(int disk_id, int partition_num, const char *path);

#endif /* DISK_H */
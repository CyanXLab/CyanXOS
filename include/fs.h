/*
 * CyanxOS - Virtual File System Header
 */

#ifndef FS_H
#define FS_H

#include <cyanxos.h>

/* File types */
typedef enum {
    FS_FILE_UNKNOWN = 0,
    FS_FILE_REGULAR,
    FS_FILE_DIRECTORY,
    FS_FILE_CHARDEV,
    FS_FILE_BLOCKDEV,
    FS_FILE_FIFO,
    FS_FILE_SYMLINK,
    FS_FILE_SOCKET
} file_type_t;

/* File permissions */
#define FS_PERM_READ    0x04
#define FS_PERM_WRITE   0x02
#define FS_PERM_EXEC    0x01
#define FS_PERM_USER    0x0700
#define FS_PERM_GROUP   0x0070
#define FS_PERM_OTHER   0x0007

/* File flags */
#define FS_FLAG_RDONLY  0x01
#define FS_FLAG_WRONLY  0x02
#define FS_FLAG_RDWR    0x04
#define FS_FLAG_APPEND  0x08
#define FS_FLAG_CREATE  0x10
#define FS_FLAG_TRUNC   0x20
#define FS_FLAG_EXCL    0x40

/* Directory entry */
typedef struct {
    char name[256];
    file_type_t type;
    u32 inode;
    u32 size;
    u32 perms;
} dir_entry_t;

/* Inode structure */
typedef struct inode {
    u32 ino;                    /* Inode number */
    file_type_t type;           /* File type */
    u32 size;                   /* File size */
    u32 perms;                  /* Permissions */
    u32 links;                  /* Number of links */
    u32 blocks;                 /* Number of blocks */
    u32 block_size;             /* Block size */
    
    u32 uid;                    /* Owner user ID */
    u32 gid;                    /* Owner group ID */
    
    u32 atime;                  /* Access time */
    u32 mtime;                  /* Modification time */
    u32 ctime;                  /* Creation time */
    
    u32 data[12];               /* Direct block pointers */
    u32 indirect;               /* Indirect block pointer */
    u32 double_indirect;        /* Double indirect block pointer */
    u32 triple_indirect;        /* Triple indirect block pointer */
    
    struct superblock *sb;      /* Superblock */
    struct inode *next;         /* Next inode in list */
} inode_t;

/* File structure */
typedef struct file {
    inode_t *inode;             /* Associated inode */
    u32 offset;                 /* Current offset */
    u32 flags;                  /* Open flags */
    u32 ref_count;              /* Reference count */
    
    struct file *next;          /* Next file in list */
    struct file *prev;          /* Previous file in list */
} file_t;

/* Superblock structure */
typedef struct superblock {
    u32 block_size;             /* Block size */
    u32 total_blocks;           /* Total blocks */
    u32 free_blocks;            /* Free blocks */
    u32 total_inodes;           /* Total inodes */
    u32 free_inodes;            /* Free inodes */
    
    inode_t *root;              /* Root inode */
    
    void *fs_data;              /* Filesystem-specific data */
    
    struct filesystem *fs;      /* Filesystem type */
    struct superblock *next;    /* Next superblock */
} superblock_t;

/* Filesystem operations */
typedef struct filesystem {
    char name[32];              /* Filesystem name */
    
    /* Mount operations */
    int (*mount)(superblock_t *sb, void *data);
    int (*unmount)(superblock_t *sb);
    
    /* Inode operations */
    inode_t *(*inode_read)(superblock_t *sb, u32 ino);
    int (*inode_write)(inode_t *inode);
    int (*inode_delete)(inode_t *inode);
    
    /* File operations */
    int (*file_read)(file_t *file, void *buf, size_t count);
    int (*file_write)(file_t *file, const void *buf, size_t count);
    int (*file_open)(inode_t *inode, file_t *file, u32 flags);
    int (*file_close)(file_t *file);
    
    /* Directory operations */
    int (*dir_create)(inode_t *parent, const char *name, u32 perms);
    int (*dir_delete)(inode_t *dir);
    dir_entry_t *(*dir_read)(inode_t *dir, u32 index);
    
    /* Symbolic link operations */
    int (*symlink_create)(inode_t *parent, const char *name, const char *target);
    int (*symlink_read)(inode_t *link, char *buf, size_t size);
    
    struct filesystem *next;    /* Next filesystem type */
} filesystem_t;

/* Mount point */
typedef struct mount {
    superblock_t *sb;           /* Superblock */
    inode_t *mountpoint;        /* Mount point inode */
    char path[256];             /* Mount path */
    
    struct mount *next;         /* Next mount */
} mount_t;

/* Initialize file system */
void fs_init(void);

/* Register filesystem */
int fs_register(filesystem_t *fs);

/* Mount filesystem */
int fs_mount(const char *source, const char *target, const char *fs_type, u32 flags);

/* Unmount filesystem */
int fs_unmount(const char *target);

/* File operations */
file_t *fs_open(const char *path, u32 flags);
int fs_close(file_t *file);
int fs_read(file_t *file, void *buf, size_t count);
int fs_write(file_t *file, const void *buf, size_t count);
int fs_seek(file_t *file, long offset, int whence);
int fs_stat(const char *path, inode_t *inode);
int fs_fstat(file_t *file, inode_t *inode);

/* Directory operations */
int fs_mkdir(const char *path, u32 perms);
int fs_rmdir(const char *path);
dir_entry_t *fs_readdir(const char *path, u32 index);

/* File management */
int fs_create(const char *path, u32 perms);
int fs_delete(const char *path);
int fs_rename(const char *oldpath, const char *newpath);

/* Path utilities */
inode_t *fs_path_lookup(const char *path);
inode_t *fs_path_lookup_inode(inode_t *start, const char *path);
char *fs_path_basename(const char *path);
char *fs_path_dirname(const char *path);

/* Root filesystem */
void fs_set_root(superblock_t *sb);
inode_t *fs_get_root(void);

#endif /* FS_H */
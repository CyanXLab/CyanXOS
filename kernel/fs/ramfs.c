/*
 * CyanxOS - RAM Filesystem Implementation
 * Simple in-memory filesystem for root directory
 */

#include <fs.h>
#include <mm.h>
#include <string.h>
#include <vga.h>

/* RAMFS configuration */
#define RAMFS_BLOCK_SIZE    PAGE_SIZE
#define RAMFS_MAX_FILES     1024
#define RAMFS_MAX_INODES    1024

/* RAMFS inode data */
typedef struct ramfs_inode_data {
    void *data;                 /* File data */
    u32 allocated_size;         /* Allocated size */
} ramfs_inode_data_t;

/* RAMFS directory entry */
typedef struct ramfs_dir_entry {
    char name[256];
    u32 inode;
    file_type_t type;
    struct ramfs_dir_entry *next;
} ramfs_dir_entry_t;

/* RAMFS inode info */
typedef struct ramfs_inode_info {
    ramfs_dir_entry_t *entries; /* Directory entries */
    u32 num_entries;
} ramfs_inode_info_t;

/* RAMFS superblock data */
typedef struct ramfs_sb_data {
    inode_t *inodes;
    u32 next_ino;
} ramfs_sb_data_t;

/* Inode data array */
static ramfs_inode_data_t inode_data[RAMFS_MAX_INODES];
static ramfs_inode_info_t inode_info[RAMFS_MAX_INODES];

/* RAMFS mount */
static int ramfs_mount(superblock_t *sb, void *data) {
    (void)data;  /* Unused parameter */
    
    /* Allocate superblock data */
    ramfs_sb_data_t *sb_data = (ramfs_sb_data_t *)kmalloc(sizeof(ramfs_sb_data_t));
    if (sb_data == NULL) {
        return -1;
    }
    
    sb_data->next_ino = 1;
    
    sb->block_size = RAMFS_BLOCK_SIZE;
    sb->total_blocks = 0;
    sb->free_blocks = 0;
    sb->total_inodes = RAMFS_MAX_INODES;
    sb->free_inodes = RAMFS_MAX_INODES - 1;
    sb->fs_data = sb_data;  /* CRITICAL: set fs_data */
    
    /* Create root inode */
    inode_t *root = (inode_t *)kmalloc(sizeof(inode_t));
    if (root == NULL) {
        kfree(sb_data);
        return -1;
    }
    
    memset(root, 0, sizeof(inode_t));
    root->ino = sb_data->next_ino++;
    root->type = FS_FILE_DIRECTORY;
    root->size = 0;
    root->perms = FS_PERM_READ | FS_PERM_WRITE | FS_PERM_EXEC;
    root->sb = sb;
    root->links = 1;
    
    sb->root = root;
    
    /* Initialize root directory */
    inode_info[root->ino].entries = NULL;
    inode_info[root->ino].num_entries = 0;
    
    return 0;
}

/* RAMFS unmount */
static int ramfs_unmount(superblock_t *sb) {
    /* Free all inodes */
    inode_t *inode = sb->root;
    while (inode != NULL) {
        inode_t *next = inode->next;
        
        /* Free file data */
        if (inode_data[inode->ino].data != NULL) {
            mm_free_page((page_t *)inode_data[inode->ino].data);
        }
        
        /* Free directory entries */
        if (inode->type == FS_FILE_DIRECTORY) {
            ramfs_dir_entry_t *entry = inode_info[inode->ino].entries;
            while (entry != NULL) {
                ramfs_dir_entry_t *next_entry = entry->next;
                kfree(entry);
                entry = next_entry;
            }
        }
        
        kfree(inode);
        inode = next;
    }
    
    return 0;
}

/* RAMFS inode read */
static inode_t *ramfs_inode_read(superblock_t *sb, u32 ino) {
    /* Find inode in superblock's list */
    inode_t *inode = sb->root;
    while (inode != NULL) {
        if (inode->ino == ino) {
            return inode;
        }
        inode = inode->next;
    }
    
    return NULL;
}

/* RAMFS inode write */
static int ramfs_inode_write(inode_t *inode) {
    (void)inode;  /* Unused parameter */
    
    /* In-memory filesystem, no need to write to disk */
    return 0;
}

/* RAMFS inode delete */
static int ramfs_inode_delete(inode_t *inode) {
    if (inode == NULL) {
        return -1;
    }
    
    /* Free file data */
    if (inode_data[inode->ino].data != NULL) {
        mm_free_page((page_t *)inode_data[inode->ino].data);
        inode_data[inode->ino].data = NULL;
    }
    
    /* Remove from inode list */
    inode_t *prev = NULL;
    inode_t *curr = inode->sb->root;
    while (curr != NULL && curr != inode) {
        prev = curr;
        curr = curr->next;
    }
    
    if (curr == inode) {
        if (prev != NULL) {
            prev->next = inode->next;
        } else {
            inode->sb->root = inode->next;
        }
    }
    
    inode->sb->free_inodes++;
    
    kfree(inode);
    
    return 0;
}

/* RAMFS file read */
static int ramfs_file_read(file_t *file, void *buf, size_t count) {
    if (file == NULL || buf == NULL) {
        return -1;
    }
    
    inode_t *inode = file->inode;
    
    /* Check if file has data */
    if (inode_data[inode->ino].data == NULL) {
        return 0;
    }
    
    /* Calculate readable bytes */
    size_t readable = inode->size - file->offset;
    if (readable > count) {
        readable = count;
    }
    
    /* Copy data */
    memcpy(buf, inode_data[inode->ino].data + file->offset, readable);
    file->offset += readable;
    
    return readable;
}

/* RAMFS file write */
static int ramfs_file_write(file_t *file, const void *buf, size_t count) {
    if (file == NULL || buf == NULL) {
        return -1;
    }
    
    inode_t *inode = file->inode;
    
    /* Allocate or expand data buffer */
    size_t needed_size = file->offset + count;
    
    if (inode_data[inode->ino].data == NULL) {
        /* Allocate initial buffer */
        inode_data[inode->ino].data = kmalloc(needed_size);
        inode_data[inode->ino].allocated_size = needed_size;
        memset(inode_data[inode->ino].data, 0, needed_size);
    } else if (needed_size > inode_data[inode->ino].allocated_size) {
        /* Expand buffer - allocate new page */
        void *new_data = kmalloc(needed_size);
        if (new_data == NULL) {
            return -1;
        }
        
        memcpy(new_data, inode_data[inode->ino].data, inode_data[inode->ino].allocated_size);
        memset(new_data + inode_data[inode->ino].allocated_size, 0, 
               needed_size - inode_data[inode->ino].allocated_size);
        
        inode_data[inode->ino].data = new_data;
        inode_data[inode->ino].allocated_size = needed_size;
    }
    
    /* Write data */
    memcpy(inode_data[inode->ino].data + file->offset, buf, count);
    file->offset += count;
    
    /* Update inode size */
    if (file->offset > inode->size) {
        inode->size = file->offset;
    }
    
    return count;
}

/* RAMFS file open */
static int ramfs_file_open(inode_t *inode, file_t *file, u32 flags) {
    (void)inode;   /* Unused parameter */
    (void)file;    /* Unused parameter */
    (void)flags;   /* Unused parameter */
    
    /* Nothing special needed for RAMFS */
    return 0;
}

/* RAMFS file close */
static int ramfs_file_close(file_t *file) {
    (void)file;  /* Unused parameter */
    /* Nothing special needed for RAMFS */
    return 0;
}

/* RAMFS directory create */
static int ramfs_dir_create(inode_t *parent, const char *name, u32 perms) {
    (void)perms;  /* Unused parameter */
    
    if (parent == NULL || name == NULL) {
        return -1;
    }
    
    /* Create new inode */
    inode_t *new_inode = (inode_t *)kmalloc(sizeof(inode_t));
    if (new_inode == NULL) {
        return -1;
    }
    
    memset(new_inode, 0, sizeof(inode_t));
    
    /* Get superblock data */
    ramfs_sb_data_t *sb_data = (ramfs_sb_data_t *)parent->sb->fs_data;
    new_inode->ino = sb_data->next_ino++;
    
    new_inode->type = FS_FILE_DIRECTORY;
    new_inode->size = 0;
    new_inode->perms = perms;
    new_inode->sb = parent->sb;
    new_inode->links = 1;
    
    /* Initialize directory */
    inode_info[new_inode->ino].entries = NULL;
    inode_info[new_inode->ino].num_entries = 0;
    
    /* Add to inode list */
    new_inode->next = parent->sb->root;
    parent->sb->root = new_inode;
    
    /* Add directory entry to parent */
    ramfs_dir_entry_t *entry = (ramfs_dir_entry_t *)kmalloc(sizeof(ramfs_dir_entry_t));
    if (entry == NULL) {
        kfree(new_inode);
        return -1;
    }
    
    strncpy(entry->name, name, 255);
    entry->name[255] = '\0';
    entry->inode = new_inode->ino;
    entry->type = FS_FILE_DIRECTORY;
    entry->next = inode_info[parent->ino].entries;
    inode_info[parent->ino].entries = entry;
    inode_info[parent->ino].num_entries++;
    
    parent->sb->free_inodes--;
    
    return 0;
}

/* RAMFS directory read */
static dir_entry_t *ramfs_dir_read(inode_t *dir, u32 index) {
    if (dir == NULL || dir->type != FS_FILE_DIRECTORY) {
        return NULL;
    }
    
    ramfs_dir_entry_t *entry = inode_info[dir->ino].entries;
    u32 i = 0;
    
    while (entry != NULL && i < index) {
        entry = entry->next;
        i++;
    }
    
    if (entry == NULL) {
        return NULL;
    }
    
    static dir_entry_t result;
    strncpy(result.name, entry->name, 255);
    result.name[255] = '\0';
    result.inode = entry->inode;
    result.type = entry->type;
    
    /* Get inode for more info */
    inode_t *inode = ramfs_inode_read(dir->sb, entry->inode);
    if (inode != NULL) {
        result.size = inode->size;
        result.perms = inode->perms;
    }
    
    return &result;
}

/* RAMFS filesystem structure */
static filesystem_t ramfs_fs = {
    .name = "ramfs",
    .mount = ramfs_mount,
    .unmount = ramfs_unmount,
    .inode_read = ramfs_inode_read,
    .inode_write = ramfs_inode_write,
    .inode_delete = ramfs_inode_delete,
    .file_read = ramfs_file_read,
    .file_write = ramfs_file_write,
    .file_open = ramfs_file_open,
    .file_close = ramfs_file_close,
    .dir_create = ramfs_dir_create,
    .dir_read = ramfs_dir_read,
    .next = NULL
};

/* Initialize RAMFS */
void ramfs_init(void) {
    fs_register(&ramfs_fs);
    
    /* Mount root filesystem */
    fs_mount(NULL, "/", "ramfs", 0);
}
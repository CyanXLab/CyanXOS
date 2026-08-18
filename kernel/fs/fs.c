/*
 * CyanxOS - Virtual File System Implementation
 */

#include <fs.h>
#include <mm.h>
#include <string.h>
#include <vga.h>

/* Forward declaration */
extern void ramfs_init(void);

/* Registered filesystems */
static filesystem_t *filesystems = NULL;

/* Mounted filesystems */
static mount_t *mounts = NULL;

/* Root filesystem */
static superblock_t *root_sb = NULL;
static inode_t *root_inode = NULL;

/* Open files list */
static file_t *open_files = NULL;

/* Initialize file system */
void fs_init(void) {
    filesystems = NULL;
    mounts = NULL;
    open_files = NULL;
    
    /* Initialize root ramfs */
    ramfs_init();
}

/* Register filesystem */
int fs_register(filesystem_t *fs) {
    if (fs == NULL) {
        return -1;
    }
    
    fs->next = filesystems;
    filesystems = fs;
    
    return 0;
}

/* Find filesystem type */
static filesystem_t *fs_find_type(const char *name) {
    filesystem_t *fs = filesystems;
    while (fs != NULL) {
        if (strcmp(fs->name, name) == 0) {
            return fs;
        }
        fs = fs->next;
    }
    return NULL;
}

/* Mount filesystem */
int fs_mount(const char *source, const char *target, const char *fs_type, u32 flags) {
    (void)flags;  /* Unused parameter */
    
    filesystem_t *fs = fs_find_type(fs_type);
    if (fs == NULL) {
        return -1;
    }
    
    /* Allocate superblock */
    superblock_t *sb = (superblock_t *)kmalloc(sizeof(superblock_t));
    if (sb == NULL) {
        return -1;
    }
    
    memset(sb, 0, sizeof(superblock_t));
    sb->fs = fs;
    
    /* Call filesystem mount */
    if (fs->mount(sb, (void *)source) != 0) {
        kfree(sb);
        return -1;
    }
    
    /* Find mount point */
    inode_t *mountpoint = fs_path_lookup(target);
    if (mountpoint == NULL && strcmp(target, "/") == 0) {
        /* Root mount */
        root_sb = sb;
        root_inode = sb->root;
        return 0;
    }
    
    if (mountpoint == NULL) {
        kfree(sb);
        return -1;
    }
    
    /* Create mount entry */
    mount_t *mnt = (mount_t *)kmalloc(sizeof(mount_t));
    if (mnt == NULL) {
        kfree(sb);
        return -1;
    }
    
    mnt->sb = sb;
    mnt->mountpoint = mountpoint;
    strncpy(mnt->path, target, 255);
    mnt->path[255] = '\0';
    mnt->next = mounts;
    mounts = mnt;
    
    return 0;
}

/* Unmount filesystem */
int fs_unmount(const char *target) {
    mount_t *mnt = mounts;
    mount_t *prev = NULL;
    
    while (mnt != NULL) {
        if (strcmp(mnt->path, target) == 0) {
            if (prev != NULL) {
                prev->next = mnt->next;
            } else {
                mounts = mnt->next;
            }
            
            mnt->sb->fs->unmount(mnt->sb);
            kfree(mnt);
            return 0;
        }
        prev = mnt;
        mnt = mnt->next;
    }
    
    return -1;
}

/* Open file */
file_t *fs_open(const char *path, u32 flags) {
    inode_t *inode = fs_path_lookup(path);
    
    if (inode == NULL && (flags & FS_FLAG_CREATE)) {
        /* Create file */
        char *dirname = fs_path_dirname(path);
        char *basename = fs_path_basename(path);
        
        inode_t *parent = fs_path_lookup(dirname);
        if (parent != NULL) {
            parent->sb->fs->dir_create(parent, basename, FS_PERM_READ | FS_PERM_WRITE);
            inode = fs_path_lookup(path);
        }
    }
    
    if (inode == NULL) {
        return NULL;
    }
    
    /* Allocate file structure */
    file_t *file = (file_t *)kmalloc(sizeof(file_t));
    if (file == NULL) {
        return NULL;
    }
    
    memset(file, 0, sizeof(file_t));
    file->inode = inode;
    file->flags = flags;
    file->ref_count = 1;
    
    /* Call filesystem open */
    if (inode->sb->fs->file_open(inode, file, flags) != 0) {
        kfree(file);
        return NULL;
    }
    
    /* Add to open files list */
    file->next = open_files;
    if (open_files != NULL) {
        open_files->prev = file;
    }
    open_files = file;
    
    return file;
}

/* Close file */
int fs_close(file_t *file) {
    if (file == NULL) {
        return -1;
    }
    
    file->ref_count--;
    
    if (file->ref_count == 0) {
        /* Remove from open files list */
        if (file->prev != NULL) {
            file->prev->next = file->next;
        } else {
            open_files = file->next;
        }
        
        if (file->next != NULL) {
            file->next->prev = file->prev;
        }
        
        /* Call filesystem close */
        file->inode->sb->fs->file_close(file);
        kfree(file);
    }
    
    return 0;
}

/* Read file */
int fs_read(file_t *file, void *buf, size_t count) {
    if (file == NULL || buf == NULL) {
        return -1;
    }
    
    return file->inode->sb->fs->file_read(file, buf, count);
}

/* Write file */
int fs_write(file_t *file, const void *buf, size_t count) {
    if (file == NULL || buf == NULL) {
        return -1;
    }
    
    return file->inode->sb->fs->file_write(file, buf, count);
}

/* Seek file */
int fs_seek(file_t *file, long offset, int whence) {
    if (file == NULL) {
        return -1;
    }
    
    switch (whence) {
    case 0:  /* SEEK_SET */
        file->offset = offset;
        break;
    case 1:  /* SEEK_CUR */
        file->offset += offset;
        break;
    case 2:  /* SEEK_END */
        file->offset = file->inode->size + offset;
        break;
    default:
        return -1;
    }
    
    if ((long)file->offset < 0) {
        file->offset = 0;
    }
    
    if (file->offset > file->inode->size) {
        file->offset = file->inode->size;
    }
    
    return file->offset;
}

/* Lookup path */
inode_t *fs_path_lookup(const char *path) {
    if (path == NULL || path[0] != '/') {
        return NULL;
    }
    
    if (root_inode == NULL) {
        return NULL;
    }
    
    return fs_path_lookup_inode(root_inode, path);
}

/* Lookup path from inode */
inode_t *fs_path_lookup_inode(inode_t *start, const char *path) {
    if (start == NULL || path == NULL) {
        return NULL;
    }
    
    /* Skip leading slash */
    if (path[0] == '/') {
        path++;
    }
    
    /* Empty path means current directory */
    if (path[0] == '\0') {
        return start;
    }
    
    /* Extract first component */
    char component[256];
    int i = 0;
    while (path[i] != '/' && path[i] != '\0' && i < 255) {
        component[i] = path[i];
        i++;
    }
    component[i] = '\0';
    
    /* Find component in directory */
    u32 index = 0;
    dir_entry_t *entry;
    while ((entry = start->sb->fs->dir_read(start, index)) != NULL) {
        if (strcmp(entry->name, component) == 0) {
            inode_t *found = start->sb->fs->inode_read(start->sb, entry->inode);
            
            /* Continue with rest of path */
            const char *rest = path + i;
            if (rest[0] == '/') {
                rest++;
            }
            
            if (rest[0] == '\0') {
                return found;
            }
            
            return fs_path_lookup_inode(found, rest);
        }
        index++;
    }
    
    return NULL;
}

/* Get basename */
char *fs_path_basename(const char *path) {
    if (path == NULL) {
        return NULL;
    }
    
    /* Find last slash */
    const char *last = path;
    const char *p = path;
    while (*p) {
        if (*p == '/') {
            last = p + 1;
        }
        p++;
    }
    
    /* Copy basename */
    static char basename[256];
    strncpy(basename, last, 255);
    basename[255] = '\0';
    
    return basename;
}

/* Get dirname */
char *fs_path_dirname(const char *path) {
    if (path == NULL) {
        return NULL;
    }
    
    /* Find last slash */
    const char *last = NULL;
    const char *p = path;
    while (*p) {
        if (*p == '/') {
            last = p;
        }
        p++;
    }
    
    /* Copy dirname */
    static char dirname[256];
    if (last == NULL) {
        dirname[0] = '/';
        dirname[1] = '\0';
    } else {
        size_t len = last - path;
        if (len == 0) {
            dirname[0] = '/';
            dirname[1] = '\0';
        } else {
            strncpy(dirname, path, len);
            dirname[len] = '\0';
        }
    }
    
    return dirname;
}

/* Set root filesystem */
void fs_set_root(superblock_t *sb) {
    root_sb = sb;
    root_inode = sb->root;
}

/* Get root inode */
inode_t *fs_get_root(void) {
    return root_inode;
}

/* Create directory */
int fs_mkdir(const char *path, u32 perms) {
    if (path == NULL || root_inode == NULL) {
        return -1;
    }
    
    /* Find parent directory */
    char *dirname = fs_path_dirname(path);
    char *basename = fs_path_basename(path);
    
    inode_t *parent = fs_path_lookup(dirname);
    if (parent == NULL) {
        return -1;
    }
    
    /* Call filesystem dir_create */
    if (parent->sb->fs->dir_create != NULL) {
        return parent->sb->fs->dir_create(parent, basename, perms);
    }
    
    return -1;
}

/* Remove directory */
int fs_rmdir(const char *path) {
    if (path == NULL || root_inode == NULL) {
        return -1;
    }
    
    inode_t *dir = fs_path_lookup(path);
    if (dir == NULL) {
        return -1;
    }
    
    /* Call filesystem dir_delete */
    if (dir->sb->fs->dir_delete != NULL) {
        return dir->sb->fs->dir_delete(dir);
    }
    
    return -1;
}

/* Create file */
int fs_create(const char *path, u32 perms) {
    if (path == NULL || root_inode == NULL) {
        return -1;
    }
    
    /* Find parent directory */
    char *dirname = fs_path_dirname(path);
    char *basename = fs_path_basename(path);
    
    inode_t *parent = fs_path_lookup(dirname);
    if (parent == NULL) {
        return -1;
    }
    
    /* Use dir_create for regular files too */
    if (parent->sb->fs->dir_create != NULL) {
        return parent->sb->fs->dir_create(parent, basename, perms);
    }
    
    return -1;
}

/* Rename file */
int fs_rename(const char *oldpath, const char *newpath) {
    if (oldpath == NULL || newpath == NULL) {
        return -1;
    }
    
    /* Simple implementation: copy content, delete old */
    /* For now, just return -1 as full rename needs more VFS work */
    (void)oldpath;
    (void)newpath;
    return -1;
}

/* Stat file */
int fs_stat(const char *path, inode_t *inode_out) {
    if (path == NULL || inode_out == NULL) {
        return -1;
    }
    
    inode_t *inode = fs_path_lookup(path);
    if (inode == NULL) {
        return -1;
    }
    
    /* Copy inode data */
    memcpy(inode_out, inode, sizeof(inode_t));
    return 0;
}

/* Read directory entry */
dir_entry_t *fs_readdir(const char *path, u32 index) {
    if (path == NULL || root_inode == NULL) {
        return NULL;
    }
    
    inode_t *dir = fs_path_lookup(path);
    if (dir == NULL) {
        return NULL;
    }
    
    /* Must be a directory */
    if (dir->type != FS_FILE_DIRECTORY) {
        return NULL;
    }
    
    /* Call filesystem dir_read */
    if (dir->sb->fs->dir_read != NULL) {
        return dir->sb->fs->dir_read(dir, index);
    }
    
    return NULL;
}
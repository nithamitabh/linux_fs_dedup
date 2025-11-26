/**
 * Compile with:
 * g++ -Wall hello_fs.cpp -o hello_fs $(pkg-config fuse --cflags --libs) -D_FILE_OFFSET_BITS=64
 */

#define FUSE_USE_VERSION 26

#include <fuse.h>
#include <cstdio>
#include <cstring>
#include <cerrno>
#include <fcntl.h>
#include <string>
#include <iostream>

// The content of our virtual file
const std::string FILE_NAME = "hello";
const std::string FILE_CONTENT = "Hello from Amitabh's FS!\n";

// 1. GET ATTRIBUTES (stat)
static int hello_getattr(const char *path, struct stat *stbuf) {
    memset(stbuf, 0, sizeof(struct stat));

    if (strcmp(path, "/") == 0) {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
    }
    else if (strcmp(path, ("/" + FILE_NAME).c_str()) == 0) {
        stbuf->st_mode = S_IFREG | 0444;
        stbuf->st_nlink = 1;
        stbuf->st_size = FILE_CONTENT.size();
    }
    else {
        return -ENOENT;
    }
    return 0;
}

// 2. READ DIRECTORY (ls)
// Moved this function definition, but the critical fix is in the struct at the bottom
static int hello_readdir(const char *path, void *buf, fuse_fill_dir_t filler,
                         off_t offset, struct fuse_file_info *fi) {
    (void) offset;
    (void) fi;

    if (strcmp(path, "/") != 0)
        return -ENOENT;

    filler(buf, ".", NULL, 0);
    filler(buf, "..", NULL, 0);
    filler(buf, FILE_NAME.c_str(), NULL, 0);

    return 0;
}

// 3. OPEN FILE
static int hello_open(const char *path, struct fuse_file_info *fi) {
    if (strcmp(path, ("/" + FILE_NAME).c_str()) != 0)
        return -ENOENT;

    if ((fi->flags & 3) != O_RDONLY)
        return -EACCES;

    return 0;
}

// 4. READ CONTENT (cat)
static int hello_read(const char *path, char *buf, size_t size, off_t offset,
                      struct fuse_file_info *fi) {
    (void) fi;
    if (strcmp(path, ("/" + FILE_NAME).c_str()) != 0)
        return -ENOENT;

    size_t len = FILE_CONTENT.size();

    // FIX 2: Cast offset to size_t to fix the "signed/unsigned comparison" warning
    if ((size_t)offset >= len)
        return 0;

    if (offset + size > len)
        size = len - offset;

    memcpy(buf, FILE_CONTENT.c_str() + offset, size);

    return size;
}

// ==========================================
// FIX 1: REORDERED TO MATCH FUSE.H DEFINITION
// ==========================================
static struct fuse_operations hello_oper = {
    .getattr = hello_getattr,
    // .readlink would go here
    // .mknod would go here
    // ...
    .open    = hello_open,   // 'open' comes earlier in the struct definition
    .read    = hello_read,   // 'read' is after 'open'
    // ...
    .readdir = hello_readdir, // 'readdir' is much later in the struct definition
};

int main(int argc, char *argv[]) {
    return fuse_main(argc, argv, &hello_oper, NULL);
}

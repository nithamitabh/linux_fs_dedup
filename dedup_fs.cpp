/**
 * Compile with:
 * g++ -Wall dedup_fs.cpp -o dedup_fs $(pkg-config fuse --cflags --libs) -lssl -lcrypto -D_FILE_OFFSET_BITS=64
 */

#define FUSE_USE_VERSION 26

#include <fuse.h>
#include <cstdio>
#include <cstring>
#include <cerrno>
#include <fcntl.h>
#include <string>
#include <iostream>
#include <map>
#include <vector>
#include <iomanip>
#include <sstream>
#include <openssl/evp.h> // Modern OpenSSL Header

using namespace std;

// --- DATA STRUCTURES ---

// Maps Content Hash -> Actual Data
map<string, string> content_store;

// Maps Filename -> Content Hash
map<string, string> file_table;

// Helper: Calculate SHA256 using modern EVP API (OpenSSL 3.0+)
string sha256(const string str) {
    EVP_MD_CTX *mdctx;
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int md_len;

    mdctx = EVP_MD_CTX_new();
    EVP_DigestInit_ex(mdctx, EVP_sha256(), NULL);
    EVP_DigestUpdate(mdctx, str.c_str(), str.size());
    EVP_DigestFinal_ex(mdctx, hash, &md_len);
    EVP_MD_CTX_free(mdctx);

    stringstream ss;
    for(unsigned int i = 0; i < md_len; i++) {
        ss << hex << setw(2) << setfill('0') << (int)hash[i];
    }
    return ss.str();
}

// --- FUSE OPERATIONS ---

static int dedup_getattr(const char *path, struct stat *stbuf) {
    memset(stbuf, 0, sizeof(struct stat));

    if (strcmp(path, "/") == 0) {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
    }
    else if (strcmp(path, "/stats") == 0) {
        stbuf->st_mode = S_IFREG | 0444;
        stbuf->st_nlink = 1;
        // FIX: We lie and say size is 4096 so 'cat' attempts to read it.
        // If we set this to 0, 'cat' exits immediately without reading.
        stbuf->st_size = 4096;
    }
    else if (file_table.count(path)) {
        stbuf->st_mode = S_IFREG | 0644;
        stbuf->st_nlink = 1;
        string hash = file_table[path];
        stbuf->st_size = content_store[hash].size();
    }
    else {
        return -ENOENT;
    }
    return 0;
}

static int dedup_readdir(const char *path, void *buf, fuse_fill_dir_t filler,
                         off_t offset, struct fuse_file_info *fi) {
    (void) offset; (void) fi;

    if (strcmp(path, "/") != 0) return -ENOENT;

    filler(buf, ".", NULL, 0);
    filler(buf, "..", NULL, 0);
    filler(buf, "stats", NULL, 0);

    for (auto const& [filename, hash] : file_table) {
        // Filenames in map include "/", skip the first char
        filler(buf, filename.c_str() + 1, NULL, 0);
    }
    return 0;
}

static int dedup_create(const char *path, mode_t mode, struct fuse_file_info *fi) {
    if (file_table.count(path)) return -EEXIST;

    string empty_hash = sha256("");
    content_store[empty_hash] = "";
    file_table[path] = empty_hash;

    return 0;
}

static int dedup_truncate(const char *path, off_t size) {
    if (!file_table.count(path)) return -ENOENT;

    string hash = file_table[path];
    string data = content_store[hash];

    if ((size_t)size < data.size()) {
        data.resize(size);
    } else {
        data.resize(size, '\0');
    }

    string new_hash = sha256(data);

    if (content_store.find(new_hash) == content_store.end()) {
        content_store[new_hash] = data;
    }
    file_table[path] = new_hash;
    return 0;
}

static int dedup_write(const char *path, const char *buf, size_t size,
                       off_t offset, struct fuse_file_info *fi) {

    string current_hash = file_table[path];
    string data = content_store[current_hash];

    if ((size_t)offset + size > data.size()) {
        data.resize(offset + size);
    }
    data.replace(offset, size, buf, size);

    string new_hash = sha256(data);

    // DEDUPLICATION: Only store if we haven't seen this hash before
    if (content_store.find(new_hash) == content_store.end()) {
        content_store[new_hash] = data;
    }

    file_table[path] = new_hash;
    return size;
}

static int dedup_read(const char *path, char *buf, size_t size, off_t offset,
                      struct fuse_file_info *fi) {

    if (strcmp(path, "/stats") == 0) {
        string stats = "--- DedupFS Stats ---\n";
        stats += "Files: " + to_string(file_table.size()) + "\n";
        stats += "Unique Blocks: " + to_string(content_store.size()) + "\n";

        size_t logical_size = 0;
        size_t physical_size = 0;
        for(auto const& [f, h] : file_table) logical_size += content_store[h].size();
        for(auto const& [h, d] : content_store) physical_size += d.size();

        stats += "Logical Size: " + to_string(logical_size) + " bytes\n";
        stats += "Physical Size: " + to_string(physical_size) + " bytes\n";
        stats += "Dedup Ratio: " + (physical_size > 0 ? to_string((double)logical_size/physical_size) : "0") + "x\n";

        if ((size_t)offset >= stats.size()) return 0;
        if (offset + size > stats.size()) size = stats.size() - offset;
        memcpy(buf, stats.c_str() + offset, size);
        return size;
    }

    if (!file_table.count(path)) return -ENOENT;

    string hash = file_table[path];
    string data = content_store[hash];

    if ((size_t)offset >= data.size()) return 0;
    if (offset + size > data.size()) size = data.size() - offset;
    memcpy(buf, data.c_str() + offset, size);

    return size;
}

// STRICT ORDERING for C++ designated initializers
static struct fuse_operations dedup_oper = {
    .getattr = dedup_getattr,
    .truncate = dedup_truncate,
    .open    = NULL, // using default open
    .read    = dedup_read,
    .write   = dedup_write,
    .readdir = dedup_readdir,
    .create  = dedup_create,
};

int main(int argc, char *argv[]) {
    return fuse_main(argc, argv, &dedup_oper, NULL);
}

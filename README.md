# Linux FUSE Projects: From Basic VFS to Deduplication Engine

## 📖 Overview

This repository contains two custom Linux File Systems implemented in **C++** using the **FUSE (Filesystem in Userspace)** interface.

The goal of this project is to explore low-level Systems Engineering concepts, specifically **Virtual File System (VFS)** abstraction, **Kernel-User Space context switching**, and **Content-Addressable Storage**.

### The Projects

1.  **HelloFS:** A foundational, read-only file system demonstrating basic inode and file handling.
2.  **DedupFS:** An advanced, writeable file system implementing **Data Deduplication**. It uses SHA-256 hashing to detect duplicate data blocks in real-time, storing unique content only once to maximize storage efficiency.

-----

## 📂 Project Structure

```text
.
├── hello_fs.cpp    # Project 1: Basic Read-Only FS source
├── dedup_fs.cpp    # Project 2: Deduplication Engine source
├── Makefile        # Build automation for both projects
├── test_dedup.sh   # MVP Benchmark & Integration Test
└── mnt/            # Mount point for the filesystems
```

-----

## 🚀 Quick Start

This project uses a `Makefile` for easy compilation.

### 1\. Build and Mount

```bash
# Compile
make

# Run (Mounts to ./mnt)
make run
```

-----

## 🧪 MVP Benchmark: Automated Testing

We have included an automated integration test (`test_dedup.sh`) to benchmark the deduplication logic. This script simulates a real-world usage scenario: writing duplicate files, modifying content, and verifying storage consumption.

### How to Run the Benchmark

While the file system is running in one terminal, open a **new terminal** and run:

```bash
chmod +x test_dedup.sh
./test_dedup.sh
```

### What the Test Does

1.  **Writes `fileA`** with generic content.
2.  **Writes `fileB`** with the *exact same content*.
3.  **Verifies Stats:** Checks if `Physical Size` remained constant (Proof of Deduplication).
4.  **Modifies `fileB`:** Changes content to be unique.
5.  **Verifies Stats:** Checks if `Physical Size` increased correctly.

**Expected Output:**

```text
=== Starting DedupFS Test ===
Writing File A (Hello World)...
--- DedupFS Stats ---
Files: 1
Unique Blocks: 2
Logical Size: 12 bytes
Physical Size: 12 bytes
Dedup Ratio: 1.00x

Writing File B (Identical content)...
--- DedupFS Stats ---
Files: 2
Unique Blocks: 2  <-- NOTICE: Block count did not increase!
Logical Size: 24 bytes
Physical Size: 12 bytes <-- NOTICE: 50% Storage Savings
Dedup Ratio: 2.00x
```

-----

## ⭐️ Deep Dive: DedupFS Architecture

**DedupFS** is a storage engine designed to simulate high-efficiency storage arrays (like those used in Dell PowerStore or NetApp ONTAP).

### How It Works (Content-Addressable Storage)

Instead of writing data directly to disk based on the filename, DedupFS uses a **Hash-Based approach**:

1.  **Interception:** When a user writes a file, DedupFS intercepts the buffer via FUSE.
2.  **Hashing:** It calculates the **SHA-256 Hash** (using OpenSSL EVP) of the content.
3.  **Lookup:** It checks an in-memory `std::map`.
      * **If Hash Exists:** It maps the new filename to the *existing* data block. (Zero new storage used).
      * **If New:** It writes the data to the store and updates the map.

-----

## 🛠 Technical Implementation Details

The core of the system relies on implementing the `fuse_operations` struct.

| Function | Responsibility | Implementation Logic |
| :--- | :--- | :--- |
| `getattr` | Metadata | Returns file permissions. For `/stats`, we fake a file size (4KB) to allow `cat` to read dynamic metrics. |
| `write` | Data Ingestion | Hashes incoming buffer. Checks `content_store` map. If hash is unique, saves data. |
| `read` | Data Retrieval | Looks up hash for the filename, retrieves data from `content_store`. |
| `truncate` | Resizing | Handles file resizing, recalculating hashes for truncated content. |

### Technologies Used

  * **Language:** C++ (STL Maps, Vectors)
  * **System API:** FUSE (Filesystem in Userspace)
  * **Cryptography:** OpenSSL (EVP API for SHA-256)
  * **Build System:** GNU Make

-----

## 👨‍💻 Author

**Amitabh Kumar**
*MTech, Electronics & Wireless Communication*
*Research Interests: 5G/6G, Federated Learning, Systems Engineering.*

> "Building systems that are not just functional, but efficient."

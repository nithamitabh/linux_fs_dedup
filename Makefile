CC = g++
CFLAGS = -Wall -D_FILE_OFFSET_BITS=64
LIBS = $(shell pkg-config fuse --cflags --libs) -lssl -lcrypto
TARGET = dedup_fs
MOUNT_DIR = mnt

all: $(TARGET)

$(TARGET): dedup_fs.cpp
	$(CC) $(CFLAGS) dedup_fs.cpp -o $(TARGET) $(LIBS)

run: $(TARGET)
	mkdir -p $(MOUNT_DIR)
	./$(TARGET) $(MOUNT_DIR)

clean:
	fusermount -u $(MOUNT_DIR) || true
	rm -f $(TARGET)
	rmdir $(MOUNT_DIR) || true

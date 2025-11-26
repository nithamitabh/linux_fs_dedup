#!/bin/bash

# Colors for output
GREEN='\033[0;32m'
NC='\033[0m' # No Color

MOUNT_DIR="mnt"

echo -e "${GREEN}=== Starting DedupFS Test ===${NC}"

# 1. Write File A (10MB of zeros)
echo "Writing File A (Hello World)..."
echo "Hello World" > $MOUNT_DIR/fileA
cat $MOUNT_DIR/stats

# 2. Write File B (Identical content)
echo -e "\n${GREEN}Writing File B (Identical content)...${NC}"
echo "Hello World" > $MOUNT_DIR/fileB

# 3. Verify
echo -e "\n${GREEN}=== VERIFICATION ===${NC}"
cat $MOUNT_DIR/stats

echo -e "\nNote how 'Files' is 2, but 'Unique Blocks' should stay practically same (except for empty string overhead)."

# 4. Modify File B
echo -e "\n${GREEN}Modifying File B...${NC}"
echo "Hello Different" > $MOUNT_DIR/fileB
cat $MOUNT_DIR/stats

echo -e "\n${GREEN}=== Test Complete ===${NC}"

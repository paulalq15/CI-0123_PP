#ifndef STORAGE_H
#define STORAGE_H

#include <string>
#include <vector>
#include <cstdint>

// File system constants
const int BLOCK_SIZE = 256; // Size of each block in bytes
const int TOTAL_BLOCKS = 1024; // Total number of blocks in the file
const int BITMAP_SIZE = 128; // 1024 bits = 128 bytes

#pragma pack(push, 1) // Disable padding between struct members

// Block 0: general file system info
struct StorageHeader {
    char magic[8]; // File system ID
    uint32_t totalBlocks; // Total blocks in the file
    uint32_t nextFreeBlock; // Next available data block
    uint8_t bitmap[BITMAP_SIZE]; // Used/free block bitmap
};

// Blocks 1–10: table of entries
struct StorageEntry {
    char name[32]; // Drawing name
    int inodeNumber; // Linked inode index
    bool used; // True if entry is active
    char padding[3]; // Manual padding to reach 40 bytes
};

// Blocks 11–21: inode table
struct StorageInode {
    uint32_t size; // Size of the drawing (in bytes)
    uint32_t numBlocks; // Number of blocks used
    uint32_t blockPointersStart; // Index where block pointers start (dynamic)
};

// Blocks 22+: drawing data blocks
struct StorageBlock {
    char content[BLOCK_SIZE]; // ASCII drawing content
};

#pragma pack(pop) // Restore default alignment

// FileSystem class handles all file operations
class FileSystem {
public:
    FileSystem(const std::string& filePath);
    ~FileSystem();

    bool loadStorage(); // Load data from the storage file
    bool createStorage(); // Create storage file

    bool storeDrawing(const std::string& filename, const std::string& data); // Save a drawing
    std::string retrieveDrawing(const std::string& filename); // Retrieve a drawing
    bool deleteDrawing(const std::string& filename); // Remove a drawing
    bool drawingExists(const std::string& filename); // Check if a drawing exists
    void showStoredDrawings(); // List all saved drawings
    std::vector<std::string> listDrawings() const;

private:
    std::string storageFile; // Path to the storage file
    StorageHeader header;
    std::vector<StorageEntry> fileIndex;
    std::vector<StorageInode> inodes;
    std::vector<StorageBlock> dataBlocks;
    std::vector<uint32_t> blockPointers;

    int findFreeInode(); // Get the index of a free inode
    int findFreeEntry(); // Get the index of a free entry
    int allocateBlocks(int needed); // Allocate a number of free blocks
    void updateBitmap(int blockIndex, bool value); // Mark a block as used or free
    int findFileEntry(const std::string& filename); // Get the entry index by filename
};

#endif

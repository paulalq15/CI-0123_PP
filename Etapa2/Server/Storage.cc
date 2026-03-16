#include "Storage.h"
#include <fstream>
#include <cstring>
#include <iostream>
#include <cmath>
#include <ctime>

// Constructor: initializes the file system with an empty structure in memory
FileSystem::FileSystem(const std::string& filePath) : storageFile(filePath) {
    std::memset(&header, 0, sizeof(StorageHeader)); // Clear header by adding 0s to it
    std::memcpy(header.magic, "Storage", 7); // Adds "Storage" to the magic field
    header.totalBlocks = TOTAL_BLOCKS;
    header.nextFreeBlock = 22;

    // Dinamically allocate memory for file index and inodes
    fileIndex.clear();
    inodes.clear();
    dataBlocks.resize(TOTAL_BLOCKS);
}

// Destructor: saves the current state of the file system from memory to the binary file
FileSystem::~FileSystem() {
    createStorage();
}

// Load file system structures from the binary file to memory
bool FileSystem::loadStorage() {
    std::ifstream in(storageFile, std::ios::binary);
    if (!in.is_open()) return false;

    // Read the header
    in.read(reinterpret_cast<char*>(&header), sizeof(StorageHeader));

    // Read number of entries and entries
    uint32_t entriesCount;
    in.read(reinterpret_cast<char*>(&entriesCount), sizeof(entriesCount));
    fileIndex.resize(entriesCount);
    in.read(reinterpret_cast<char*>(fileIndex.data()), entriesCount * sizeof(StorageEntry));

    // Read number of inodes and inodes
    uint32_t inodesCount;
    in.read(reinterpret_cast<char*>(&inodesCount), sizeof(inodesCount));
    inodes.resize(inodesCount);
    in.read(reinterpret_cast<char*>(inodes.data()), inodesCount * sizeof(StorageInode));

    // Read number of block pointers and block pointers
    uint32_t pointersCount;
    in.read(reinterpret_cast<char*>(&pointersCount), sizeof(pointersCount));
    blockPointers.resize(pointersCount);
    in.read(reinterpret_cast<char*>(blockPointers.data()), pointersCount * sizeof(uint32_t));

    // Read data blocks
    dataBlocks.clear();
    StorageBlock block;
    while (in.read(reinterpret_cast<char*>(&block), sizeof(StorageBlock))) {
        dataBlocks.push_back(block);
    }

    in.close();
    return true;
}

// Save the current memory state back to the binary file
bool FileSystem::createStorage() {
    std::ofstream out(storageFile, std::ios::binary | std::ios::trunc);
    if (!out) return false;

    // Write the header
    out.write(reinterpret_cast<const char*>(&header), sizeof(StorageHeader));

    // Write number of entries and entries
    uint32_t entriesCount = fileIndex.size();
    out.write(reinterpret_cast<const char*>(&entriesCount), sizeof(entriesCount));
    for (const StorageEntry& entry : fileIndex) {
        out.write(reinterpret_cast<const char*>(&entry), sizeof(StorageEntry));
    }

    // Write number of inodes and inodes
    uint32_t inodesCount = inodes.size();
    out.write(reinterpret_cast<const char*>(&inodesCount), sizeof(inodesCount));
    for (const StorageInode& inode : inodes) {
        out.write(reinterpret_cast<const char*>(&inode), sizeof(StorageInode));
    }

    // Write number of block pointers and block pointers
    uint32_t pointersCount = blockPointers.size();
    out.write(reinterpret_cast<const char*>(&pointersCount), sizeof(pointersCount));
    for (const uint32_t& ptr : blockPointers) {
        out.write(reinterpret_cast<const char*>(&ptr), sizeof(uint32_t));
    }

    // Write each data block
    for (const StorageBlock& block : dataBlocks) {
        out.write(reinterpret_cast<const char*>(&block), sizeof(StorageBlock));
    }

    out.close();
    return true;
}

// Store a new drawing in the system
bool FileSystem::storeDrawing(const std::string& filename, const std::string& data) {
    if (drawingExists(filename)) return false; // Check duplicates

    int inodeIdx = findFreeInode(); // Get a free inode
    int entryIdx = findFreeEntry(); // Get a free entry
    if (inodeIdx == -1 || entryIdx == -1) return false; // Fail if no space

    int neededBlocks = std::ceil((double)data.size() / BLOCK_SIZE); // Calculate how many blocks are needed

    std::vector<int> allocated; // Store allocated blocks
    for (int i = 0; i < neededBlocks; ++i) {
        int block = allocateBlocks(1); // Find a free block
        if (block == -1) return false; // Fail if no free block found
        allocated.push_back(block); // Save the allocated block
    }

    StorageInode& inode = inodes[inodeIdx]; // Get the inode
    inode.size = data.size(); // Set file size
    inode.numBlocks = neededBlocks; // Set number of blocks
    inode.blockPointersStart = blockPointers.size(); // Start index of block pointers for this file

    // Save block pointers
    for (int i = 0; i < neededBlocks; ++i) {
        blockPointers.push_back(allocated[i]);
    }

    for (int i = 0; i < neededBlocks; ++i) {
        StorageBlock block; // Prepare a temporary block
        std::memset(block.content, 0, BLOCK_SIZE); // Clear the block
        std::memcpy(block.content, data.data() + i * BLOCK_SIZE, // Copy data into block
                    std::min(BLOCK_SIZE, (int)data.size() - i * BLOCK_SIZE));

        if (allocated[i] >= dataBlocks.size()) {
            dataBlocks.resize(allocated[i] + 1); // Resize if needed
        }
        dataBlocks[allocated[i]] = block; // Save block in memory
    }

    StorageEntry& entry = fileIndex[entryIdx]; // Get entry
    std::memset(entry.name, 0, sizeof(entry.name)); // Clear name
    std::strncpy(entry.name, filename.c_str(), sizeof(entry.name) - 1); // Set name
    entry.inodeNumber = inodeIdx; // Link to inode
    entry.used = true; // Mark as used

    return true;
}

// Retrieve a drawing by its name
std::string FileSystem::retrieveDrawing(const std::string& filename) {
    int idx = findFileEntry(filename);
    if (idx == -1) return filename + " not found.";

    // Get the entry and inode
    const StorageEntry& entry = fileIndex[idx];
    const StorageInode& inode = inodes[entry.inodeNumber];

    // Check if the inode is valid
    std::string content;
    for (uint32_t i = 0; i < inode.numBlocks; ++i) {
        uint32_t ptrIndex = inode.blockPointersStart + i;
        if (ptrIndex < blockPointers.size()) {
            uint32_t blockIndex = blockPointers[ptrIndex];
            content.append(dataBlocks[blockIndex].content, BLOCK_SIZE);
        }
    }
    return content.substr(0, inode.size);
}

// Delete a drawing and release its blocks
bool FileSystem::deleteDrawing(const std::string& filename) {
    int idx = findFileEntry(filename); // Find entry
    if (idx == -1) return false; // Not found

    StorageEntry& entry = fileIndex[idx]; // Get entry
    StorageInode& inode = inodes[entry.inodeNumber]; // Get inode

    for (uint32_t i = 0; i < inode.numBlocks; ++i) {
        uint32_t ptrIndex = inode.blockPointersStart + i;
        if (ptrIndex < blockPointers.size()) {
            uint32_t block = blockPointers[ptrIndex];
            if (block < dataBlocks.size()) {
                updateBitmap(block, false); // Mark block as free
            }
        }
    }

    // Clear inode
    inode.size = 0;
    inode.numBlocks = 0;
    inode.blockPointersStart = 0;
    entry.used = false;
    return true;
}

// Check if a drawing with the given name exists
bool FileSystem::drawingExists(const std::string& filename) {
    return findFileEntry(filename) != -1; // Return true if found
}

// Show all stored drawings names and sizes
void FileSystem::showStoredDrawings() {
    std::cout << "\nStored drawings:\n";
    for (const auto& entry : fileIndex) {
        if (entry.used) {
            const StorageInode& inode = inodes[entry.inodeNumber]; // Get inode
            std::cout << "- " << entry.name << " (" << inode.size << " bytes)\n"; // Print name and size
        }
    }
}

// List all stored drawings names
std::vector<std::string> FileSystem::listDrawings() const {
    std::vector<std::string> drawings;
    for (const auto& entry : fileIndex) {
        if (entry.used) {
            drawings.push_back(entry.name);
        }
    }
    return drawings;
}

// Return the index of a free inode
int FileSystem::findFreeInode() {
    for (size_t i = 0; i < inodes.size(); ++i) {
        if (inodes[i].size == 0) return i; // Free if size is 0
    }
    // If no free inode exists, create a new one
    inodes.push_back(StorageInode{0, 0, 0});
    return inodes.size() - 1;
}

// Return the index of a free entry
int FileSystem::findFreeEntry() {
    for (size_t i = 0; i < fileIndex.size(); ++i) {
        if (!fileIndex[i].used) return i; // Free if not used
    }
    // If no free entry exists, create a new one
    fileIndex.push_back(StorageEntry{});
    return fileIndex.size() - 1;
}

// Return the index of an entry by its name
int FileSystem::findFileEntry(const std::string& filename) {
    for (size_t i = 0; i < fileIndex.size(); ++i) {
        if (fileIndex[i].used && filename == fileIndex[i].name) {
            return i; // Found
        }
    }
    return -1; // Not found
}

// Find and mark the next free block in the bitmap
int FileSystem::allocateBlocks(int needed) {
    for (int i = header.nextFreeBlock; i < TOTAL_BLOCKS; ++i) {
        int byteIndex = i / 8; // Byte in bitmap
        int bitIndex = i % 8; // Bit in byte
        if (!(header.bitmap[byteIndex] & (1 << bitIndex))) { // If bit is 0 (free)
            updateBitmap(i, true); // Mark as used
            header.nextFreeBlock = i + 1; // Move pointer
            return i; // Return allocated block
        }
    }
    return -1; // No space
}

// Update the bitmap: mark a block as used or free
void FileSystem::updateBitmap(int blockIndex, bool value) {
    int byteIndex = blockIndex / 8; // Byte position
    int bitIndex = blockIndex % 8; // Bit position
    if (value)
        header.bitmap[byteIndex] |= (1 << bitIndex); // Set bit
    else
        header.bitmap[byteIndex] &= ~(1 << bitIndex); // Clear bit
}
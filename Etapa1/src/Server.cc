#include <iostream>
#include <fstream>
#include <string>
#include <dirent.h>
#include <thread>
#include <chrono>
#include <filesystem>

#define RED "\033[1;31m"
#define RESET "\033[0m"

bool folderExists(const std::string& path) {
    DIR* dir = opendir(path.c_str());
    if (dir) {
        closedir(dir);
        return true;
    }
    return false;
}

// Searches files in the img/ directory
std::string listDrawingFiles() {
    if (!folderExists("img")) {
        return "0";
    }

    DIR* dir = opendir("img");
    int count = 0;
    std::string file_list;
    dirent* entry;

    while ((entry = readdir(dir)) != nullptr) {
        // Ignore "." and ".."
        if (entry->d_name[0] != '.') {
            if (count > 0) file_list += ", ";
            file_list += entry->d_name;
            count++;
        }
    }
    closedir(dir);

    if (count == 0) {
        return "0";
    }

    return std::to_string(count) + " " + file_list;
}

// Reads the drawing content from a file in the img/ directory
std::string readDrawingFile(const std::string& filename) {
    if (!folderExists("img")) {
        return "";
    }

    std::string path = "img/" + filename;
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return "";
    }

    size_t fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return std::to_string(fileSize) + " bytes\n" + content;
}

// Simulates a response from the Server using Procotol
void simulateResponse(const std::string& drawingName) {
    std::cout << RED << "[Server] Incoming (simulated SSL) connection from Fork" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));

    std::cout << RED << "[Server] Received request:\n";
    std::cout << "LIST_DRAWINGS" << RESET << std::endl;

    std::this_thread::sleep_for(std::chrono::seconds(2));

    std::string list = listDrawingFiles();
    std::cout << RED << "[Server] Sending response back to Fork\n";
    std::cout << "DRAWING_LIST " << list << RESET << std::endl;

    std::this_thread::sleep_for(std::chrono::seconds(2));

    std::cout << RED << "[Server] Received request:\n";
    std::cout << "FIND_DRAWING " << drawingName << RESET << std::endl;

    std::this_thread::sleep_for(std::chrono::seconds(2));

    std::string content = readDrawingFile(drawingName);
    std::cout << RED << "Server] Sending response back to Fork\n";
    if (content.empty()) {
        std::cout << "DRAWING_NOT_FOUND " << drawingName << RESET << std::endl;
    } else {
        std::cout << "DRAWING_FOUND " << drawingName << " " << content << RESET << std::endl;
    }
}

int main() {
    std::cout << RED << "SERVER STARTED" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(2));

    std::string requestedDrawing = "Mimikyu.txt";
    simulateResponse(requestedDrawing);

    return 0;
}
#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <string>
#include <dirent.h>
#include <fstream>

#define RED "\033[1;31m"
#define YELLOW "\033[1;33m"
#define GREEN "\033[1;32m"
#define RESET "\033[0m"

std::mutex mtx;
std::condition_variable cvPhase;
int phase = 0;
std::string drawingName = "Aardvark.txt";
std::string drawingContent;

void waitForPhase(int target) {
    std::unique_lock<std::mutex> lock(mtx);
    cvPhase.wait(lock, [&] { return phase == target; });
}

void nextPhase() {
    std::unique_lock<std::mutex> lock(mtx);
    phase++;
    cvPhase.notify_all();
}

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

    return file_list;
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
    //return std::to_string(fileSize) + " bytes\n" + content;
    return content;
}

void serverTask() {

    std::cout << RED << "SERVER STARTED" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    waitForPhase(1);
    // Simulated sending broadcast message
    std::string list = listDrawingFiles();
    std::cout << RED << "[Server] Sending broadcast message using Port 5353:\n";
    std::cout << "Server2 | 172.16.123.33 | " << list << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    nextPhase(); // 2

    waitForPhase(7);
    std::cout << RED << "[Server] Incoming simulated connection from Fork using Port 8081" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    nextPhase(); // 8

    waitForPhase(9);
    std::cout << RED << "[Server] Received request from Fork\n";
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    std::string content = readDrawingFile(drawingName);
    std::cout << RED << "[Server] Sending response back to Fork\n";
    if (content.empty()) {
        std::cout << "404 Not Found" << RESET << std::endl;
    } else {
        drawingContent = content;
        std::cout << drawingContent << RESET << std::endl;
    }
    nextPhase(); // 10

    waitForPhase(12);
    // Simulated sending broadcast message
    std::cout << RED << "[Server] Sending broadcast message using Port 5353:\n";
    std::cout << "Shutdownn Server2" << RESET << std::endl;
    nextPhase(); // 13
}

void forkTask() {

    std::cout << YELLOW << "FORK STARTED" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    // Simulated broadcast message to discover Servers
    std::cout << YELLOW << "[Fork] Sending broadcast message using Port 5353:\n";
    std::cout << "GET /servers" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    nextPhase(); //1

    waitForPhase(2);
    // Simulated saving response to a list
    std::cout << YELLOW << "[Fork] Saving server details to a list" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    nextPhase(); // 3

    waitForPhase(4);
    std::cout << YELLOW << "[Fork] Incoming simulated connection from Client using Port 8080" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    nextPhase(); // 5

    waitForPhase(6);
    std::cout << YELLOW << "[Fork] Received request from Client\n";
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    // Simulated connection to Server
    std::cout << YELLOW << "[Fork] Starting simulated connection to Server using Port 8081" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    nextPhase(); // 7

    waitForPhase(8);
    // Simulated Protocol request drawing
    std::cout << YELLOW << "[Fork] Sending request drawing to Server:\n";
    std::cout << "GET /figure " << drawingName << RESET << std::endl;
    nextPhase(); // 9

    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    waitForPhase(10);
    // Wait for the response from Server
    std::cout << YELLOW << "[Fork] Sending response to Client" << RESET << std::endl;
    std::cout << YELLOW << "HTTP/1.1 200 OK\nContent-Length: " << drawingContent.size() << "\nContent-Type: text/plain\nConnection: Closed\n\n"<< drawingContent << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    nextPhase(); // 11

    waitForPhase(13);
    // Simulated broadcast message received
    std::cout << YELLOW << "[Fork] Removing Server from the list" << RESET << std::endl;
    //14
}

void clientTask() {

    std::cout << GREEN << "CLIENT STARTED" << RESET << std::endl;

    waitForPhase(3);
    // Simulated connection to Fork
    std::cout << GREEN << "[Client] Starting simulated connection to Fork using Port 8080" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    nextPhase(); // 4

    waitForPhase(5);
    // Simulated Protocol request drawing
    std::cout << GREEN << "[Client] Sending request drawing to Fork:\n";
    std::cout << "GET /" << drawingName << " HTTP/1.1\nHost: 10.1.35.11\n" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    nextPhase(); // 6

    // Simulated received response
    waitForPhase(11);
    std::cout << GREEN << "[Client] Received response from Fork" << RESET << std::endl;
    std::cout << GREEN << drawingContent << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    nextPhase(); // 12
}

int main() {
    std::cout << "STARTING SIMULATION" << std::endl;

    std::thread server(serverTask);
    std::thread fork(forkTask);
    std::thread client(clientTask);

    server.join();
    fork.join();
    client.join();

    std::cout << "SIMULATION ENDED" << std::endl;
    return 0;
}
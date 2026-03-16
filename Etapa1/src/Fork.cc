#include <iostream>
#include <string>
#include <thread>
#include <chrono>

#define YELLOW "\033[1;33m"
#define RESET  "\033[0m"

// Simulates sending a drawing request to the Server
void simulateRequestToServer(const std::string& drawingName) {

    std::cout << YELLOW << "[Fork] Starting simulated secure (SSL) connection to Server" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // Simulated Protocol request list
    std::cout << YELLOW << "[Fork] Sending request drawing list to Server:\n";
    std::cout << "LIST_DRAWINGS" << RESET << std::endl;

    std::this_thread::sleep_for(std::chrono::seconds(2));

    // Wait for the response from Server
    std::cout << YELLOW << "[Fork] Waiting for response from Server" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(2));

    // Simulated Protocol request drawing
    std::cout << YELLOW << "[Fork] Sending request drawing to Server:\n";
    std::cout << "REQUEST_DRAWING " << drawingName << RESET << std::endl;

    std::this_thread::sleep_for(std::chrono::seconds(2));

    // Wait for the response from Server
    std::cout << YELLOW << "[Fork] Waiting for response from Server" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(2));
}

int main() {
    std::cout << YELLOW << "FORK STARTED" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(2));

    std::string requestedDrawing = "Mimikyu.txt";
    simulateRequestToServer(requestedDrawing);

    return 0;
}
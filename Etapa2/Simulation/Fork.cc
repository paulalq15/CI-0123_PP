#include <iostream>
#include <string>
#include <thread>
#include <chrono>

#define YELLOW "\033[1;33m"
#define RESET  "\033[0m"

// Simulates sending a drawing request to the Server
void simulateRequestToServer(const std::string& drawingName) {
    // Simulated broadcast message to discover Servers
    std::cout << YELLOW << "[Fork] Sending broadcast message:\n";
    std::cout << "GET /servers" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(2));

    // Simulated saving response to a list
    std::cout << YELLOW << "[Fork] Saving server details to a list" << RESET << std::endl;

    // Simulated secure connection to Server
    std::cout << YELLOW << "[Fork] Starting simulated secure (SSL) connection to Server" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(2));

    // Simulated Protocol request drawing
    std::cout << YELLOW << "[Fork] Sending request drawing to Server:\n";
    std::cout << "GET /figure " << drawingName << RESET << std::endl;

    std::this_thread::sleep_for(std::chrono::seconds(2));

    // Wait for the response from Server
    std::cout << YELLOW << "[Fork] Waiting for response from Server" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(5));

    // Simulated broadcast message received
    std::cout << YELLOW << "[Fork] Removing Server from the list" << RESET << std::endl;
}

int main() {
    std::cout << YELLOW << "FORK STARTED" << RESET << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(2));

    std::string requestedDrawing = "Mimikyu.txt";
    simulateRequestToServer(requestedDrawing);

    return 0;
}
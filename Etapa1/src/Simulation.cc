#include <iostream>
#include <thread>
#include <chrono>
#include <cstdlib>

void runProcess(const std::string& command) {
    int result = std::system(command.c_str());
    if (result != 0) { // If the command failed, print an error message
        std::cerr << "[Simulation] Command failed: " << command << " with exit code: " << result << std::endl;
    }
}

int main() {
    std::cout << "STARTING SIMULATION" << std::endl;

    // Start Server in a separate thread
    std::thread serverThread([]() {
        std::cout << "[Simulation] Initiating server" << std::endl;
        runProcess("./bin/server");
    });

    // Delay before starting Fork (to simulate wait so Server is ready)
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // Start Fork
    std::thread forkThread([]() {
        std::cout << "[Simulation] Initiating fork" << std::endl;
        runProcess("./bin/fork");
    });

    // Wait for both to finish
    serverThread.join();
    forkThread.join();

    std::cout << "SIMULATION ENDED" << std::endl;
    return 0;
}
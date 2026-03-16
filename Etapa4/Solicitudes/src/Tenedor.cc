#include <iostream>
#include <thread>
#include <vector>
#include <string>
#include <map>
#include <sstream>
#include <cstring>
#include <algorithm>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <mutex>

#include "VSocket.h"
#include "Socket.h"

const char* broadcastIP = "172.16.123.47"; //"192.168.137.255";
const char* broadcastIPs[] = {
    "172.16.123.15",
    "172.16.123.31",
    "172.16.123.47",
    "172.16.123.63",
    "172.16.123.79",
    "172.16.123.95",
    "172.16.123.111"
};

int clientPort = 8080;
int serverPort = 8081;
int broadcastPort = 5353;
int BUFSIZE = 4096;

struct DrawingInfo {
    std::string name;
    std::string serverName;
    std::string serverIP;
};

std::map<std::string, DrawingInfo> drawingsMap;
std::mutex serverConnMutex;

std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, last - first + 1);
}

void sendBroadcasts(VSocket* udpClient) {
    for (const char* ip : broadcastIPs) {
        // Create broadcast address
        struct sockaddr_in broadcastAddr;
        memset(&broadcastAddr, 0, sizeof(broadcastAddr));
        broadcastAddr.sin_family = AF_INET;
        broadcastAddr.sin_port = htons(broadcastPort);
        inet_pton(AF_INET, ip, &broadcastAddr.sin_addr);

        const char* mensaje = "GET /servers";
        udpClient->sendTo((void*)mensaje, strlen(mensaje), &broadcastAddr);
    }
    std::cout << "[Tenedor] Broadcast sent: GET /servers\n";
}

void listenBroadcast() {
    VSocket* udpListener = new Socket('b', false);
    udpListener->Bind(broadcastPort);
    std::cout << "[Tenedor] Listening for broadcast messages on port " << broadcastPort << "\n";

    sendBroadcasts(udpListener);

    char buffer[BUFSIZE];
    struct sockaddr_in srcAddr;

    while (true) {
        int received = udpListener->recvFrom(buffer, BUFSIZE - 1, &srcAddr);
        buffer[received]= {0};
        
        if (received > 0) {
            buffer[received] = '\0';
            std::string msg(buffer);
            msg = trim(msg);

            if (!msg.empty() && msg != "GET /servers") {
                std::cout << "[Tenedor] Received: " << msg << "\n";
                // Process the received message
                if (msg.rfind("Shutdown ", 0) == 0) {
                    std::string name = trim(msg.substr(9));
                    std::cout << "[Tenedor] Removing all drawings from server " << name << " from list.\n";
                    
                    {
                        std::lock_guard<std::mutex> lock(serverConnMutex);
                        for (auto it = drawingsMap.begin(); it != drawingsMap.end(); ) {
                            if (it->second.serverName == name)
                                it = drawingsMap.erase(it);
                            else
                                ++it;
                        }
                    }

                } else if (std::count(msg.begin(), msg.end(), '|') >= 2) {
                    std::istringstream ss(msg);
                    std::string serverName, serverIP, drawingsList;
                    std::getline(ss, serverName, '|');
                    std::getline(ss, serverIP, '|');
                    std::getline(ss, drawingsList);

                    serverName = trim(serverName);
                    serverIP = trim(serverIP);
                    drawingsList = trim(drawingsList);

                    {
                        std::lock_guard<std::mutex> lock(serverConnMutex);
                        // Borrar todos los dibujos del servidor
                        for (auto it = drawingsMap.begin(); it != drawingsMap.end(); ) {
                            if (it->second.serverIP == serverIP)
                                it = drawingsMap.erase(it);
                            else
                                ++it;
                        }
                
                        // Agregar los dibujos del servidor
                        std::istringstream drawings(drawingsList);
                        std::string drawing;
                        while (std::getline(drawings, drawing, ',')) {
                            drawing = trim(drawing);
                            drawingsMap[drawing] = {drawing, serverName, serverIP};
                        }
                    }

                    std::cout << "[Tenedor] Registered server " << serverName << "\n";
                }
            }
        }
        memset(buffer, 0, BUFSIZE);
    }

    udpListener->Close();
    delete udpListener;
}

void periodicDiscovery() {
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(120));
        std::cout << "[Tenedor] Running periodic discovery broadcast\n";
        VSocket* udpClient = new Socket('b', false);
        udpClient->Bind(broadcastPort);

        sendBroadcasts(udpClient);

        udpClient->Close();
        delete udpClient;
    }
}

std::string requestToServer(const std::string& serverIP, const std::string& request) {
    // Attempt to establish a connection
    try {
        VSocket* sock = new Socket('s', false);
        sock->MakeConnection(serverIP.c_str(), serverPort);

        sock->Write(request.c_str());

        // 5 seconds timeout for reading
        int fd = sock->getFD();
        struct timeval tv;
        tv.tv_sec = 5;
        tv.tv_usec = 0;
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

        char buf[BUFSIZE] = {0};
        int bytesRead = sock->Read(buf, BUFSIZE - 1);
        std::string result;
        if (bytesRead > 0) {
            buf[bytesRead] = '\0';
            result = std::string(buf);
        } else {
            std::cerr << "[Tenedor] Error, Server did not reply.\n";
            result = "No data received from server.\n";
        }

        sock->Close();
        delete sock;
        return result;

    } catch (const std::exception& e) {
        std::cerr << "[Tenedor] Connection failed to " << serverIP << ", " << e.what() << "\n";
        return "Error communicating with server.\n";
    }
}

void clientTask(VSocket* client) {
    try {
        char buffer[BUFSIZE] = {0};

        // Read request from client
        size_t bytes = client->Read(buffer, BUFSIZE);
        if (bytes <= 0) {
            std::cerr << "[Tenedor] Failed to read request\n";
            client->Close();
            delete client;
            return;
        }

        buffer[bytes] = '\0';
        std::string request(buffer);
        std::cout << "[Tenedor] Request received: " << request << "\n";

        // Process request
        std::string response;

        if (request.find("GET") == 0) {
            std::istringstream stream(request);
            std::string firstLine;
            std::getline(stream, firstLine);
            std::string drawingName;
            size_t start = firstLine.find(" ");
            size_t end = firstLine.find(" ", start + 1);
            if (start != std::string::npos && end != std::string::npos) {
                drawingName = firstLine.substr(start + 1, end - start - 1);
                drawingName = trim(drawingName);
                if (!drawingName.empty() && drawingName[0] == '/') {
                    drawingName = drawingName.substr(1);
                }
            }

            if (drawingName == "list") {
                std::ostringstream listResponse;
                listResponse << "Available drawings:\n";
            
                {
                    std::lock_guard<std::mutex> lock(serverConnMutex);
                    for (const auto& entry : drawingsMap) {
                        listResponse << entry.second.name << "\n";
                    }
                }
            
                response = listResponse.str();
            
            } else {
                {
                    std::lock_guard<std::mutex> lock(serverConnMutex);
                    auto it = drawingsMap.find(drawingName);
                    if (it != drawingsMap.end()) {
                        std::string serverIP = it->second.serverIP;

                        std::string request = "GET /figure/" + drawingName;
                        response = requestToServer(serverIP, request);
                    } else {
                        std::cout << "[Tenedor] Drawing not found\n";
                        response = "Drawing not found.\n";
                    }
                }
            }
            
        } else {
            response = "Invalid request.\n";
        }

        // Send HTTP response to client
        std::ostringstream httpResponse;
        httpResponse << "HTTP/1.1 200 OK\r\n";
        httpResponse << "Content-Type: text/plain; charset=utf-8\r\n";
        httpResponse << "Content-Length: " << response.size() << "\r\n";
        httpResponse << "Connection: close\r\n";
        httpResponse << "\r\n";
        httpResponse << response;
        std::cout << "[Tenedor] Sending drawing response:\n" << httpResponse.str() << "\n";
        client->Write(httpResponse.str().c_str());
        
    } catch (const std::exception& e) {
        std::cerr << "[Tenedor] Thread exception: " << e.what() << "\n";
    }

    client->Close();
    delete client;
}

int main() {
    // Initial discovery broadcast
    std::thread listener(listenBroadcast);
    listener.detach();
    std::thread discoveryThread(periodicDiscovery);
    discoveryThread.detach();

    std::thread * worker; 

    // Connect to clients
    VSocket* s = new Socket('s', false);
    s->Bind(clientPort);
    s->MarkPassive(10);
    std::cout << "[Tenedor] Listening for requests on port " << clientPort << "\n";

    for (;;) {
        VSocket* client = s->AcceptConnection();
        if (client != nullptr) {
            worker = new std::thread(clientTask, client);
            worker->detach();
        }
    }

    s->Close();
    delete s;
    return 0;
}
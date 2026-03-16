// BookKeeper.cc
#include <iostream>
#include <thread>
#include <string>
#include <cstring>
#include <map>
#include <vector>
#include <mutex>
#include <sstream>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <algorithm>
#include "Socket.h"

#define BUFSIZE 4096
#define CLIENT_PORT 8080
#define SERVER_PORT 8081
#define UDP_PORT 5353
#define BROADCAST_ADDR "172.16.123.47"
const char* broadcastIPs[] = {
    "172.16.123.15",
    "172.16.123.31",
    "172.16.123.47",
    "172.16.123.63",
    "172.16.123.79",
    "172.16.123.95",
    "172.16.123.111"
};
//#define SERVER_IP "127.0.0.1"

std::mutex mtx;
struct ServerInfo {
    std::string ip;
    std::vector<std::string> drawings;
};
std::map<std::string, ServerInfo> serverMap;  // ServerName -> {ip, drawings}
std::map<std::string, std::string> figureToServer; // figura -> server ip

std::string trim(const std::string& s) {
   size_t start = s.find_first_not_of(" \t\r\n");
   size_t end = s.find_last_not_of(" \t\r\n");
   return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
}

// Inicialización: obtener la lista de figuras del FigureServer
void discoverServers(Socket* udpSock) {
    for (const char* ip : broadcastIPs) {
        int enable = 1;
        setsockopt(udpSock->getSocketId(), SOL_SOCKET, SO_BROADCAST, &enable, sizeof(enable));

        struct sockaddr_in bcastAddr{};
        bcastAddr.sin_family = AF_INET;
        bcastAddr.sin_port = htons(UDP_PORT);
        inet_pton(AF_INET, ip, &bcastAddr.sin_addr);

        const char* broadcastMsg = "GET /servers";
        udpSock->sendTo(broadcastMsg, strlen(broadcastMsg), &bcastAddr);        
    }

    std::cout << "[BookKeeper] Broadcast send to Servers" << std::endl;
}

void udpListener() {
    std::cout << "[BookKeeper] udpListener"  << std::endl;
    Socket listener('d', false);
    listener.Bind(UDP_PORT);

    // Habilitar broadcast
    int enable = 1;
    setsockopt(listener.getSocketId(), SOL_SOCKET, SO_BROADCAST, &enable, sizeof(enable));

    // Llamar discoverServers con el MISMO socket
    discoverServers(&listener);

    char buffer[BUFSIZE];
    struct sockaddr_in srcAddr;

    while (true) {
        size_t bytes = listener.recvFrom(buffer, BUFSIZE, &srcAddr);
        buffer[bytes] = '\0';
        std::string msg(buffer);

        std::cout << "[BookKeeper] Broadcast detected: " << msg << std::endl;

        if (msg.rfind("Shutdown ", 0) == 0) {
            std::string serverName = msg.substr(9);
            std::lock_guard<std::mutex> lock(mtx);
            if (serverMap.count(serverName)) {
                std::cout << "[BookKeeper] Server shutdown detected: " << serverName << std::endl;
                // Eliminar sus figuras
                for (const std::string& fig : serverMap[serverName].drawings) {
                    figureToServer.erase(fig);
                }
                serverMap.erase(serverName);
            }
        } else {
            // Discovery normal
            std::istringstream iss(msg);
            std::string serverName, ip, list;
            getline(iss, serverName, '|');
            getline(iss, ip, '|');
            getline(iss, list);

            serverName = trim(serverName);
            ip = trim(ip);
            list = trim(list);

            std::istringstream figs(list);
            std::string fig;
            std::vector<std::string> drawingList;
            while (getline(figs, fig, ',')) {
                fig = trim(fig);
                drawingList.push_back(fig);
            }

            {
                std::lock_guard<std::mutex> lock(mtx);
                serverMap[serverName] = {ip, drawingList};
                for (const std::string& f : drawingList) {
                    figureToServer[f] = ip;
                }
            }
            std::cout << "[BookKeeper] Discovered " << serverName << " at " << ip << " with drawings: " << list << std::endl;

            /*
            std::cout << "[BookKeeper] figureToServer filled: ";
            for (auto& p : figureToServer)
                std::cout << p.first << "->" << p.second << ", ";
            std::cout << std::endl;
            */

        }
    }
}

// Manejo de cada cliente
void clientHandler(VSocket* client) {
        char buffer[BUFSIZE];
    while (true) {
        memset(buffer, 0, BUFSIZE);
        size_t bytes = client->Read(buffer, BUFSIZE);
        if (bytes <= 0) {
            client->Close();
            delete client;
            return;
        }

        std::string request(buffer);

        // Parsear la primera línea
        std::istringstream reqStream(request);
        std::string requestLine;
        std::getline(reqStream, requestLine);
        std::istringstream lineStream(requestLine);
        std::string method, path, httpVersion;
        lineStream >> method >> path >> httpVersion;
        path.erase(std::remove(path.begin(), path.end(), '\r'), path.end());

        std::string body;
        std::string response;

        if (method == "GET") {
            if (path == "/list") {
                std::lock_guard<std::mutex> lock(mtx);
                for (auto& entry : figureToServer) {
                    body += "-  " + entry.first + "\n";
                }
            }
            else if (path == "/exit") {
                response = "HTTP/1.1 200 OK\r\n"
                        "Content-Type: text/plain\r\n"
                        "Content-Length: 7\r\n"
                        "\r\n"
                        "Goodbye";
                client->Write(response.c_str());
                client->Close();
                delete client;
                return;
            }
            else {
                // Interpretar cualquier otro path como nombre de figura
                std::string figName = path;
                if (!figName.empty() && figName[0] == '/') {
                    figName = figName.substr(1); // quitar "/"
                }
                
                //std::string serverIP = figureToServer[figName];
                std::cout << "[BookKeeper] show server ip" << figureToServer[figName] << std::endl;

                std::lock_guard<std::mutex> lock(mtx);
                if (figureToServer.count(figName)) {
                    std::cout << "[BookKeeper] Get Figure" << figName << std::endl;
                    std::string serverIP = figureToServer[figName];
                    try {
                        Socket* s = new Socket('s', false);
                        s->MakeConnection(serverIP.c_str(), SERVER_PORT);

                        std::string req = "GET /figure/" + figName;
                        s->Write(req.c_str());

                        char recvbuf[BUFSIZE] = {0};
                        size_t n = s->Read(recvbuf, BUFSIZE);
                        recvbuf[n] = '\0';

                        body = std::string(recvbuf);

                        s->Close();
                        delete s;
                    } catch (const std::exception& e) {
                        body = "Error retrieving figure";
                    }
                } else {
                    response = "HTTP/1.1 404 Not Found\r\n"
                            "Content-Type: text/plain\r\n"
                            "Content-Length: 13\r\n"
                            "\r\n"
                            "404 Not Found";
                    client->Write(response.c_str());
                    continue;
                }
            }

            // Si llegamos aquí, hay un body válido
            std::ostringstream respStream;
            respStream << "HTTP/1.1 200 OK\r\n"
                    << "Content-Type: text/plain\r\n"
                    << "Content-Length: " << body.size() << "\r\n"
                    << "\r\n"
                    << body;
            response = respStream.str();
            client->Write(response.c_str());
        }
        else {
            // 405 Method Not Allowed
            response = "HTTP/1.1 405 Method Not Allowed\r\n"
                       "Content-Type: text/plain\r\n"
                       "Content-Length: 18\r\n"
                       "\r\n"
                       "Method Not Allowed";
            client->Write(response.c_str());
        }
    }
}

int main() {
    std::thread udpThread(udpListener);
    udpThread.detach();

    //discoverServers();

    VSocket* clientSocket = new Socket('s', false);
    clientSocket->Bind(CLIENT_PORT);
    clientSocket->MarkPassive(10);
    std::cout << "[BookKeeper] Listening on port " << CLIENT_PORT << "...\n";

    while (true) {
        VSocket* client = clientSocket->AcceptConnection();
        if (client != nullptr) {
            std::thread t(clientHandler, client);
            t.detach();
        }
    }
    delete clientSocket;
    return 0;
}

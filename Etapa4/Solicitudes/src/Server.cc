#include <iostream>
#include <thread>
#include <string>
#include <fstream>
#include <sstream>
#include <netinet/in.h>
#include <cstring>
#include <arpa/inet.h>
#include <csignal>

#include "Storage.h" 
#include "VSocket.h" 
#include "Socket.h"    

std::string serverName = "Server2";              // Nombre de este servidor
const char* serverIP = "172.16.123.35";          // Dirección IP del servidor
const char* broadcastIP = "172.16.123.47";       // Dirección de broadcast local
const char* broadcastIPs[] = {                   // Lista de direcciones de broadcast conocidas
   "172.16.123.15",
   "172.16.123.31",
   "172.16.123.47",
   "172.16.123.63",
   "172.16.123.79",
   "172.16.123.95",
   "172.16.123.111"
};
int broadcastPort = 5353;                        // Puerto UDP para descubrimiento
int tenedorPort = 8081;                          // Puerto TCP para peticiones de figuras
int BUFSIZE = 4096;                              // Tamaño del búfer de comunicación


std::string trim(const std::string& s) {
   size_t start = s.find_first_not_of(" \t\r\n");
   size_t end = s.find_last_not_of(" \t\r\n");
   return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
}

// ------------------------ FUNCIÓN PARA ATENDER PETICIONES TCP ------------------------

void task(VSocket* tenedor, FileSystem* fs) {
   try {
      char buffer[BUFSIZE] = {0};

      while (true) {
         int bytes = tenedor->Read(buffer, BUFSIZE);
         if (bytes <= 0) break;

         buffer[bytes] = '\0';
         std::string request(buffer);
         std::cout << "[DrawingServer] Request received: " << request << "\n";
         std::string response;

         if (request.rfind("GET /figure/", 0) == 0) {
            std::string drawingName = request.substr(12);
            drawingName = trim(drawingName);

            if (fs->drawingExists(drawingName)) {
               response = fs->retrieveDrawing(drawingName);
            } else {
               response = "404 Not Found\n";
            }
         } else {
            response = "Invalid request\n";
         }

         std::cout << "[DrawingServer] Sending response:\n" << response << "\n";
         tenedor->Write(response.c_str());
         memset(buffer, 0, BUFSIZE);
      }

   } catch (const std::exception& e) {
      std::cerr << "[DrawingServer] Thread exception " << e.what() << "\n";
   }

   tenedor->Close();
   delete tenedor;
}



std::string serverInfo(FileSystem* fs) {
   std::ostringstream response;
   response << serverName << "|" << serverIP << "|";
   const auto& drawings = fs->listDrawings();
   for (size_t i = 0; i < drawings.size(); ++i) {
      response << drawings[i];
      if (i < drawings.size() - 1)
         response << ", ";
   }
   return response.str();
}

// ------------------------ ENVÍA BROADCAST A TODOS LOS SERVIDORES ------------------------
void sendBroadcasts(std::string message) {
   for (const char* ip : broadcastIPs) {
      VSocket* udpClient = new Socket('b', false);

      struct sockaddr_in broadcastAddr;
      memset(&broadcastAddr, 0, sizeof(broadcastAddr));
      broadcastAddr.sin_family = AF_INET;
      broadcastAddr.sin_port = htons(broadcastPort);
      inet_pton(AF_INET, ip, &broadcastAddr.sin_addr);

      udpClient->sendTo((void*)message.c_str(), message.size(), &broadcastAddr);
      udpClient->Close();
      delete udpClient;
   }
}



void handleShutdown(int) {
   std::string shutdownMsg = "Shutdown " + serverName;
   sendBroadcasts(shutdownMsg);
   std::cout << "\n[DrawingServer] Sent shutdown broadcast.\n";
   std::exit(0);
}


void listenBroadcast(std::string message) {
   VSocket* udpSocket = new Socket('b', false);
   udpSocket->Bind(broadcastPort);
   std::cout << "[DrawingServer] Listening for broadcast messages on port " << broadcastPort << "\n";

   while (true) {
      char buffer[BUFSIZE] = {0};
      struct sockaddr_in sourceAddr;

      int received = udpSocket->recvFrom(buffer, BUFSIZE - 1, &sourceAddr);
      if (received > 0) {
         buffer[received] = '\0';
         std::string msg(buffer);

         if (msg == "GET /servers") {
            std::cout << "[DrawingServer] Received: " << msg << "\n";
            udpSocket->sendTo((void*)message.c_str(), message.size(), &sourceAddr);
            std::cout << "[DrawingServer] Replied: " << message << "\n";
         }
      }
   }

   udpSocket->Close();
   delete udpSocket;
}



int main(int argc, char** argv) {
   // Registra el manejador de apagado con Ctrl+C
   signal(SIGINT, handleShutdown);

   // Carga sistema de almacenamiento de figuras
   FileSystem* fs = new FileSystem("../FileSystem/drawings.img");
   fs->loadStorage();

   std::thread* worker;

   // Inicia socket TCP para aceptar conexiones de clientes
   VSocket* s1 = new Socket('s', false);
   s1->Bind(tenedorPort);
   s1->MarkPassive(5);
   std::cout << "[DrawingServer] Listening for requests on port " << tenedorPort << "\n";

   // Anuncia el servidor con un mensaje de broadcast
   std::string serverInformation = serverInfo(fs);
   sendBroadcasts(serverInformation);

   // Crea un hilo para escuchar mensajes UDP de descubrimiento
   std::thread udpThread(listenBroadcast, serverInformation);
   udpThread.detach();

   // Bucle principal: acepta conexiones y crea un hilo por cliente
   for (;;) {
      VSocket* tenedor = s1->AcceptConnection();
      if (tenedor != nullptr) {
         std::cout << "[DrawingServer] New connection detected\n";
         worker = new std::thread(task, tenedor, fs);
         worker->detach();
      }
   }

   // Nunca se alcanza, pero se limpia por buena práctica
   s1->Close();
   delete s1;
   return 0;
}

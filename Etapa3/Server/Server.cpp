#include <iostream>
#include <thread>
#include <string>
#include <fstream>
#include <sstream>

#include "Storage.h"
#include "VSocket.h"
#include "Socket.h"

#define PORT 8080
#define BUFSIZE 512

/**
 *   Task each new thread will run
 *      Read string from socket
 *      Write it back to client
 *
 **/
void task(VSocket* client, FileSystem* fs) {
   try {
      std::cout << "[DrawingServer] New client detected.\n";
      char buffer[BUFSIZE] = {0};

      int bytes = client->Read(buffer, BUFSIZE);
      if (bytes <= 0) {
         std::cerr << "[DrawingServer] Failed to read request\n";
         client->Close();
         delete client;
         return;
      }

      buffer[bytes] = '\0';
      std::string request(buffer);
      std::cout << "[DrawingServer] Client request: " << request << "\n";
      std::string responseBody;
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
            if (drawingName[0] == '/') {
               drawingName = drawingName.substr(1);
            }
         }

         if (drawingName == "list") {
            for (const auto& name : fs->listDrawings()) {
               responseBody += "- " + name + "\n";
            }
            response = responseBody;
         } else if (fs->drawingExists(drawingName)) {
            response = fs->retrieveDrawing(drawingName);
         } else {
            response = "Drawing not found.\n";
         }
      } else {
         response = "Invalid request.\n";
      }

      std::cout << "[DrawingServer] Sending response:\n" << response << "\n";

      std::ostringstream httpResponse;
      httpResponse << "HTTP/1.1 200 OK\r\n";
      httpResponse << "Content-Type: text/plain; charset=utf-8\r\n";
      httpResponse << "Content-Length: " << response.size() << "\r\n";
      httpResponse << "Connection: close\r\n";
      httpResponse << "\r\n";
      httpResponse << response;
         
      client->Write(httpResponse.str().c_str()); // Write it back to client

   } catch (const std::exception& e) {
      std::cerr << "[DrawingServer] Client thread exception " << e.what() << "\n";
   }

   client->Close();
   delete client;
   std::cout << "[DrawingServer] Client thread finished.\n";
}

/**
 *   Create server code
 *      Infinite for
 *         Wait for client conection
 *         Spawn a new thread to handle client request
 *
 **/
int main( int argc, char ** argv ) {
   FileSystem* fs = new FileSystem("../FileSystem/drawings.img");
   fs->loadStorage();

   std::thread * worker;
   VSocket* s1 = new Socket('s', false ); // no SSL
   s1->Bind(PORT);
   s1->MarkPassive(5);

   std::cout << "\n[DrawingServer] Listening on port " << PORT << "...\n";

   for (;;) {
      VSocket* client = s1->AcceptConnection();
      if (client != nullptr) {
         worker = new std::thread(task, client, fs);
         worker->detach();
      }
      
   }

}


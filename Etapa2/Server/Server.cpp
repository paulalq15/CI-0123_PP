#include <iostream>
#include <thread>
#include <string>
#include <fstream>

#include "Storage.h"
#include "SSLSocket.h"

#define PORT 1234
#define BUFSIZE 512

const char* CERT_FILE = "ci0123.pem";
const char* KEY_FILE  = "ci0123.pem";

/**
 *   Task each new thread will run
 *      Read string from socket
 *      Write it back to client
 *
 **/
void task(VSocket* client, FileSystem* fs) {
   char buffer[BUFSIZE] = {0};

   while (true) {
      int bytes = client->Read(buffer, BUFSIZE);
      if (bytes <= 0) {
         std::cerr << "[DrawingServer] Failed to read request or client disconnected.\n";
         client->Close();
         delete client;
         return;
      }
   
      buffer[bytes] = '\0';
      std::string request(buffer);
      std::cout << "[DrawingServer] Client request: " << request << "\n";
      std::string responseBody;
      std::string response;
   
      if (request.find("LIST") != std::string::npos) {
         for (const auto& name : fs->listDrawings()) {
            responseBody += "- " + name + "\n";
         }
         response = responseBody;
   
      } else if (request.find("GET") != std::string::npos) {
         std::string drawingName = request.substr(4);
   
         if (fs->drawingExists(drawingName)) {
            responseBody = fs->retrieveDrawing(drawingName);
            response = responseBody;
         } else {
            response = "Drawing not found.\n";
         }
      } else if (request.find("EXIT") != std::string::npos) {
         std::cout << "[DrawingServer] Client requested disconnection.\n";
         client->Close();
         delete client;
         return;
      }
      else {
         response = "Invalid request.\n";
      }
      
      std::cout << "[DrawingServer] Sending response:\n" << response << "\n";
   
      client->Write(response.c_str()); // Write it back to client
   }

   client->Close();
   delete client;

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
   SSLSocket* s1 = new SSLSocket(false); // IPv4

   s1->Bind(PORT);
   s1->MarkPassive(5);
   s1->InitServer(CERT_FILE, KEY_FILE);

   std::cout << "\n[DrawingServer] Listening on port " << PORT << "...\n";

   for (;;) {
      SSLSocket* client = s1->Accept();
      if (client != nullptr) {
         worker = new std::thread(task, client, fs);
         worker->detach();
      }
   }

}


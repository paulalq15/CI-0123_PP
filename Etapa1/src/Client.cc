

#include <iostream>
#include <string>
#include <cstring>
#include <cstdlib>
#include <sys/socket.h> 
#include <arpa/inet.h> 
#include <sstream>
#include <netinet/in.h>

#include "VSocket.h"
#include "Socket.h"
#include "SSLSocket.h"

#define PORT 80
#define MAXLINE 1024


#define GREEN "\033[1;32m"
#define RESET "\033[0m"


int main() {
    SSLSocket * client;
    char buffer[MAXLINE];
    char *serverIP = (char*) "163.178.104.62"; // IP como char*
    char container[100];
    char drawing[1000]; 
    std::string host="os.ecci.ucr.ac.cr";
    std::string path="/aArt/index.php?disk=Disk-01&fig=";
    try{
        //create socket
        client = new SSLSocket();

        //connect to server
        std::cout << "Connecting to draw server" << std::endl;
        if(client->MakeConnection(serverIP, 443)<0){
            std::cerr << "Error connecting to the server"<<std::endl;
            delete client;
            return 1;
        }
       
        std::cout << "\n=== ASCII Draw Clients ===" << std::endl;
       
        std::cout << "Enter the drawing name:  ";
        std::cin.getline(drawing, sizeof(drawing));

        //create the request http 

        std::ostringstream oss;
        oss << "GET " << path + drawing << " HTTP/1.1\r\n"
            << "Host: " << host << "\r\n"
            << "Connection: close\r\n"
            << "Accept: text/plain\r\n"
            << "\r\n";
        std::string request = oss.str();
        std::cout << "Sending HTTP request to server" << std::endl;
        client->Write(request.c_str());

        //recieve response
        std::string response;
        int bytes;
        std::cout << "Recieving response" << std::endl;
         
        while((bytes = client->Read(buffer, MAXLINE - 1)) > 0){
            buffer[bytes] = '\0';
            response += buffer;
            
        } 
        printf(response.c_str());

        //extract answer
      

        //delete client
        client->Close();
        delete client;
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        if (client) {
            client->Close();
            delete client;
        }
        return 1;
 } 
}
 
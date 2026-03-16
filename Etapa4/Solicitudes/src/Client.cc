#include <stdio.h>
#include <cstring>
#include <iostream>
#include <string>
#include <limits>
#include "VSocket.h"
#include "Socket.h"

#define PORT 8080
#define BUFSIZE 4096    
const char* HOST = "127.0.0.1"; 

int main() {
    char buffer[BUFSIZE];        // Búfer para almacenar la respuesta del servidor
    int option;                  // No se usa, puedes eliminarlo si no lo necesitas
    std::string figureName;      // Nombre de la figura a solicitar

    // Solicita al usuario el nombre de la figura
    std::cout << "Ingrese el nombre de la figura: ";
    std::getline(std::cin, figureName);  // Lee el nombre completo (con espacios)

    VSocket* s = nullptr; // Puntero a socket virtual (permite polimorfismo)
    try {
        s = new Socket('s', false);      // Crea un socket TCP (según la implementación de Socket)
        s->MakeConnection(HOST, PORT);   // Conecta con el servidor en el host y puerto especificado
    } catch (const std::exception& e) {
        std::cerr << "Error al conectar al servidor\n"; // Si falla la conexión, muestra error
        delete s;   // Libera memoria si fue asignada
        return 1;
    }

    // Construye una petición HTTP GET básica
    std::string httpRequest = "GET /" + figureName + " HTTP/1.1\r\nHost: " + HOST + "\r\n\r\n";
    
    // Envía la solicitud al servidor
    s->Write(httpRequest.c_str());

    // Limpia el búfer antes de leer
    memset(buffer, 0, BUFSIZE);
    s->Read(buffer, BUFSIZE); // Lee la respuesta del servidor

    std::string fullResponse(buffer); // Convierte el búfer en un string para procesarlo
    size_t headerEnd = fullResponse.find("\r\n\r\n"); // Busca el final de los encabezados HTTP

    if (headerEnd != std::string::npos) {
        // Extrae el cuerpo del mensaje (contenido real)
        std::string body = fullResponse.substr(headerEnd + 4);
        std::cout << body << std::endl; // Muestra la figura (u otro contenido) al usuario
    } else {
        std::cerr << "Error: respuesta HTTP inválida.\n";
    }

    // Cierra y limpia el socket
    s->Close();
    delete s;

    return 0;
}

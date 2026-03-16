#include <stdio.h>
#include <cstring>
#include <iostream>
#include <string>
#include <limits>
#include "SSLSocket.h"

#define PORT 1234
#define BUFSIZE 4096

void showMenu() {
    std::cout << "\n=== Cliente de Dibujos ASCII ===" << std::endl;
    std::cout << "1. Listar figuras disponibles" << std::endl;
    std::cout << "2. Obtener una figura" << std::endl;
    std::cout << "3. Salir" << std::endl;
    std::cout << "Seleccione una opción: ";
}

int main() {
    SSLSocket* s = nullptr;
    char buffer[BUFSIZE];
    int option;
    std::string figureName;

    try {
        s = new SSLSocket(false); // IPv4
        memset(buffer, 0, BUFSIZE);

        if (s->MakeConnection("127.0.0.1", PORT) < 0) {
            std::cerr << "Failed to connect to 127.0.0.1:" << PORT << "\n";
            delete s;
            return 0;
        }

        std::cout << "Connected with " << s->GetCipher() << " encryption\n";
        s->ShowCerts(); // Mostrar el certificado

        while (true) {
            showMenu();
            
            while (!(std::cin >> option)) {
                std::cin.clear(); 
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); 
                std::cout << "Entrada no válida. Por favor ingrese un número (1-3): ";
            }
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); 

            switch (option) {
                case 1:
                    s->Write("LIST");
                    memset(buffer, 0, BUFSIZE); 
                    s->Read(buffer, BUFSIZE);
                    std::cout << "\nFiguras disponibles:\n" << buffer << std::endl;
                    break;
                    
                case 2: 
                    std::cout << "Ingrese el nombre de la figura: ";
                    std::getline(std::cin, figureName);
                    
                    if (!figureName.empty()) {
                        s->Write(("GET " + figureName).c_str());
                        memset(buffer, 0, BUFSIZE);
                        s->Read(buffer, BUFSIZE);
                        std::cout << "\nFigura '" << figureName << "':\n" << buffer << std::endl;
                    } else {
                        std::cout << "Nombre de figura no válido." << std::endl;
                    }
                    break;
                    
                case 3:
                    s->Write("EXIT");
                    if (s) {
                        s->Close();
                        delete s;
                    }
                    return 0;
                    
                default:
                    std::cout << "Opción no válida. Intente nuevamente." << std::endl;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        if (s) {
            s->Close();
            delete s;
        }
        return 1;
    }

    if (s) {
        s->Close();
        delete s;
    }
    return 0;
}
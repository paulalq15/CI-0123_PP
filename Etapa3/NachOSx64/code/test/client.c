#include "syscall.h"

#define BUFFER_SIZE 512
#define MSG_SIZE 128
#define FIGURE_SIZE 32
#define HOST "10.1.35.8" //"127.0.0.1"
#define PORT 8080


void append(char *buf, int *index, const char *text) {
    int j;
    for (j = 0; text[j] != '\0'; j++) {
        buf[*index] = text[j];
        (*index)++;
    }
}


int findHeaderEnd(char *buf, int len) {
    int i;
    for (i = 0; i < len - 3; i++) {
        if (buf[i] == '\r' && buf[i+1] == '\n' && buf[i+2] == '\r' && buf[i+3] == '\n') {
            return i + 4;
        }
    }
    return -1; // No se encontró el final del encabezado
}

int main() {
    int socketId;
    int msgLen = 0;
    char msg[MSG_SIZE];
    char buffer[BUFFER_SIZE];
    char figure[FIGURE_SIZE];

    Write("Ingrese el nombre de la figura o 'list' para obtener la lista de todas las figuras: ", 88, 1);
    Read(figure, FIGURE_SIZE - 1, 0);  
    int i;
    for (i = 0; i < FIGURE_SIZE; i++) {
        if (figure[i] == '\n' || figure[i] == '\0') {
            figure[i] = '\0';
            break;
        }
    }

 
    append(msg, &msgLen, "GET /");
    append(msg, &msgLen, figure);
    append(msg, &msgLen, " HTTP/1.1\r\n");
    append(msg, &msgLen, "Host: ");
    append(msg, &msgLen, HOST);
    append(msg, &msgLen, "\r\n\r\n"); 
    socketId = Socket(AF_INET_NachOS, SOCK_STREAM_NachOS);
    if (Connect(socketId, HOST, PORT) < 0) {
        Write("Conexión fallida\n", 18, 1);
        Exit(-1);
    }


    Write(msg, msgLen, socketId);
    Read(buffer, BUFFER_SIZE, socketId);

    int start = findHeaderEnd(buffer, BUFFER_SIZE);
    if (start < 0) {
        Write(buffer, BUFFER_SIZE, 1);
    } else {
        int i;
        for (i = start; i < BUFFER_SIZE; i++) {
            Write(&buffer[i], 1, 1);
        }
    }

    Exit(0);
}

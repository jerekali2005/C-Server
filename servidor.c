#include <stdio.h>
#include <winsock2.h>
#include <string.h>
#include <stdlib.h>

#pragma comment(lib, "ws2_32.lib")

// Funcion para leer un archivo del disco y devolverlo en memoria
char* leer_archivo(const char* nombre_archivo, int* largo) {
    FILE *f = fopen(nombre_archivo, "rb"); // "rb" es lectura binaria
    if (!f) return NULL;

    fseek(f, 0, SEEK_END); // Ir al final para saber el peso
    *largo = ftell(f);
    fseek(f, 0, SEEK_SET); // Volver al principio

    char *buffer = malloc(*largo + 1); // Reservar memoria dinamica
    if (buffer) {
        fread(buffer, 1, *largo, f);
        buffer[*largo] = '\0';
    }
    fclose(f);
    return buffer;
}

int main() {
    WSADATA wsa;
    SOCKET servidor_fd, nuevo_socket;
    struct sockaddr_in direccion;
    int addrlen = sizeof(direccion);
    char buffer_lectura[3072] = {0};

    // Inicializar Winsock
    WSAStartup(MAKEWORD(2,2), &wsa);
    servidor_fd = socket(AF_INET, SOCK_STREAM, 0);

    direccion.sin_family = AF_INET;
    direccion.sin_addr.s_addr = INADDR_ANY;
    direccion.sin_port = htons(8080);

    bind(servidor_fd, (struct sockaddr *)&direccion, sizeof(direccion));
    listen(servidor_fd, 3);

    printf("--- SERVIDOR DE ARCHIVOS LISTO EN PUERTO 8080 ---\n");

    while(1) {
        nuevo_socket = accept(servidor_fd, (struct sockaddr *)&direccion, &addrlen);
        
        if (nuevo_socket != INVALID_SOCKET) {
            recv(nuevo_socket, buffer_lectura, 3072, 0);
            printf(">> Solicitud recibida.\n");

            // LEER EL ARCHIVO index.html
            int largo_archivo = 0;
            char *contenido = leer_archivo("index.html", &largo_archivo);

            if (contenido) {
                // Si el archivo existe, mandamos 200 OK
                char header[1024];
                sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: %d\r\n\r\n", largo_archivo);
                
                send(nuevo_socket, header, strlen(header), 0); // Mandar cabeceras
                send(nuevo_socket, contenido, largo_archivo, 0); // Mandar el archivo
                
                free(contenido); // Liberar memoria (muy importante en C)
            } else {
                // Si no existe, mandamos error 404
                char *error = "HTTP/1.1 404 Not Found\r\n\r\n<h1>404 Error: No encontre index.html</h1>";
                send(nuevo_socket, error, strlen(error), 0);
            }

            closesocket(nuevo_socket);
        }
    }

    return 0;
}
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define MAX_KEYS 100

char keys[MAX_KEYS][100];
char values[MAX_KEYS][100];
int kv_count = 0;

int find_key(const char *key) {
    for (int i = 0; i < kv_count; i++) {
        if (strcmp(keys[i], key) == 0) {
            return i;
        }
    }
    return -1;
}

int main() {
    int server_fd, client_fd;                // this is the filedescriptor i.e. the socket integer
    struct sockaddr_in server_addr, client_addr;// this is the address box of the servers, client
    socklen_t client_len;         
    char buffer[BUFFER_SIZE];            //this is where the incoming user command will be stored, we will parse it later.

    // Create socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0); //af_inet is addressFamily internet i.e IPtype. Sock_stream is stream of bytes i.e tcp.
    if (server_fd < 0) {
        perror("socket failed");
        exit(1);
    }

    // Setup server address
    server_addr.sin_family = AF_INET;           // ip version 4
    server_addr.sin_addr.s_addr = INADDR_ANY;    //inaddr_any means any ip e.g 0.0.0.0
    server_addr.sin_port = htons(PORT);

    // Bind socket to port
    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(server_fd);
        exit(1);
    }

    // Listen
    if (listen(server_fd, 5) < 0) {
        perror("listen failed");
        close(server_fd);
        exit(1);
    }

    printf("Server listening on port %d...\n", PORT);

    while (1) {
        // Accept client
        client_len = sizeof(client_addr);
        client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) {
            perror("accept failed");
            continue;
        }

        printf("Client connected\n");

        // 6. Read & echo
        while (1) {
            memset(buffer, 0, BUFFER_SIZE);   // helps to clear the buffer with initializing all elems to 0 
            int bytes = recv(client_fd, buffer, BUFFER_SIZE, 0);

            if (bytes <= 0) {
                printf("Client disconnected\n");
                break;
            }

            printf("Received: %s", buffer);
            char command[10], key[100], value[100];
            memset(command, 0, sizeof(command));
            memset(key, 0, sizeof(key));
            memset(value, 0, sizeof(value));

            sscanf(buffer, "%s %s %s", command, key, value);  // if SET a 10 then this fn => command = SET, key = a, value = 10

            if (strcmp(command, "SET") == 0) {
                int idx = find_key(key);
                if (idx == -1) {
                    strcpy(keys[kv_count], key);
                    strcpy(values[kv_count], value);
                    kv_count++;
                } else {
                    strcpy(values[idx], value);
                }
                send(client_fd, "OK\n", 3, 0);

            } else if (strcmp(command, "GET") == 0) {
                int idx = find_key(key);
                if (idx == -1) {
                    send(client_fd, "NOT_FOUND\n", 10, 0);
                } else {
                    send(client_fd, values[idx], strlen(values[idx]), 0);
                    send(client_fd, "\n", 1, 0);
                }

            } else {
                send(client_fd, "UNKNOWN_CMD\n", 12, 0);
            }

        }

        close(client_fd);
    }

    close(server_fd);
    return 0;
}

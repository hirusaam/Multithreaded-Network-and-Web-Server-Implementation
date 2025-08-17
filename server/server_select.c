#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/select.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define BACKLOG 64
#define PORT 8081
#define MAX_CLIENT 1024
#define BUFFSIZE 1024

int main() {
    int server_fd, max_fd;
    struct sockaddr_in address;
    fd_set read_fds;
    socklen_t addrlen = sizeof(address);
    int client_sockets[MAX_CLIENT] = {0};
    char buff[BUFFSIZE];

    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = INADDR_ANY;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    bind(server_fd, (struct sockaddr *)&address, sizeof(address));
    listen(server_fd, BACKLOG);

    while (1) {
        FD_ZERO(&read_fds);
        FD_SET(server_fd, &read_fds);
        max_fd = server_fd;

        // Adding client sockets to read set for checking readiness
        for (int i = 0; i < MAX_CLIENT; i++) {
            if (client_sockets[i] > 0) { // only allocate valid clients
                FD_SET(client_sockets[i], &read_fds);
                if (client_sockets[i] > max_fd) {
                    max_fd = client_sockets[i];
                }
            }
        }

        int ready_fds = select(max_fd + 1, &read_fds, NULL, NULL, NULL); // will block until some fds are ready

        // Check if there is a new connection
        if (FD_ISSET(server_fd, &read_fds)) {
            int client_fd = accept(server_fd, (struct sockaddr *)&address, &addrlen);

            for (int i = 0; i < MAX_CLIENT; i++) {
                if (client_sockets[i] == 0) {
                    client_sockets[i] = client_fd;
                    break;
                }
            }
        }

        // Check if any client has sent a message
        for (int i = 0; i < MAX_CLIENT; i++) {
            if (FD_ISSET(client_sockets[i], &read_fds)) {
                memset(buff, 0, BUFFSIZE);
                int bytes_read = read(client_sockets[i], buff, sizeof(buff) - 1);
                if (bytes_read <= 0) {
                    
                    printf("Client disconnected.\n");
                    close(client_sockets[i]);
                    client_sockets[i] = 0;

                } else {

                    // Null-terminate the received message
                    buff[bytes_read] = '\0';
                    printf("Received msg from client: %s\n", buff);

                    if (strcmp(buff, "hello") == 0) {
                        send(client_sockets[i], "World", 5, 0);
                    } else {
                        char response[] = "Unknown command";
                        send(client_sockets[i], response, strlen(response), 0);
                    }
                    
                }
            }
        }
    }

    close(server_fd);
    return 0;
}

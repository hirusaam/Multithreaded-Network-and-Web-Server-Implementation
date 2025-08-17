#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/epoll.h>

#define PORT 8080
#define BACKLOG 100000
#define MAX_EVENT 10000
#define BUFFSIZE 1024

int main() {
    int server_fd, epoll_fd;
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);
    int optval = 1;
    char buff[BUFFSIZE];
    struct epoll_event event, return_events[MAX_EVENT];

    // Create server socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = INADDR_ANY;

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));
    bind(server_fd, (struct sockaddr *)&address, sizeof(address));
    listen(server_fd, BACKLOG);

    epoll_fd = epoll_create1(0);
    if (epoll_fd < 0) {
        perror("Epoll creation failed");
        exit(EXIT_FAILURE);
    }

    // Add server socket to epoll
    event.events = EPOLLIN;
    event.data.fd = server_fd;
    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &event);

    while (1) {
        int num_ready_events = epoll_wait(epoll_fd, return_events, MAX_EVENT, -1);

        for (int i = 0; i < num_ready_events; i++) {
            if (return_events[i].data.fd == server_fd) {
                // Accept new client connection
                int client_fd = accept(server_fd, (struct sockaddr *)&address, &addrlen);
                if (client_fd < 0) {
                    perror("Accept failed");
                    continue;
                }

                // Add client socket to epoll    
                event.events = EPOLLIN;
                event.data.fd = client_fd;
                epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &event);
            } else {
                // Read message from client
                memset(buff, 0, BUFFSIZE);  // Clear buffer
                int bytes_read = read(return_events[i].data.fd, buff, BUFFSIZE);
                if (bytes_read <= 0) {
                    // Close the connection if there's an error or client disconnects
                    close(return_events[i].data.fd);
                    continue;
                }

                printf("Received msg: %s\n", buff);

                // Respond only if the message is "hello"
                if (strcmp(buff, "hello") == 0) {
                    send(return_events[i].data.fd, "World", strlen("World"), 0);
                    printf("sent the word \"world\" \n");
                } else {
                    char response[] = "Unknown command";
                    send(return_events[i].data.fd, response, strlen(response), 0);
                }

                // Close the client connection
                close(return_events[i].data.fd);
            }
        }
    }

    return 0;
}

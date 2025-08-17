#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/epoll.h>

#define BUF_SIZE 1024
#define MAX_EVENTS 128

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        printf("Usage: %s <server_port>\n", argv[0]);
        return -1;
    }

    int port = atoi(argv[1]);

    int sock, ret;
    struct sockaddr_in serv_addr, client_addr;
    char *message = "world";
    char buffer[BUF_SIZE] = {0};

    // For epoll()
    int epoll_fd, event_count;
    struct epoll_event ev, events[MAX_EVENTS];

    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        printf("Socket creation error\n");
        return -1;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    serv_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
    {
        printf("Error binding socket to local address\n");
        return -1;
    }

    if (listen(sock, 5) < 0)
    {
        printf("Error listening on socket\n");
        return -1;
    }

    epoll_fd = epoll_create1(0);
    if (epoll_fd == -1)
    {
        printf("Error creating epoll file descriptor\n");
        return -1;
    }

    // Add server socket to epoll
    ev.events = EPOLLIN;
    ev.data.fd = sock;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, sock, &ev) < 0)
    {
        printf("Error adding server socket to epoll\n");
        close(sock);
        return -1;
    }

    printf("Waiting for a client to connect...\n");

    while (1)
    {
        // Wait for events
        event_count = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
        if (event_count == -1)
        {
            printf("Error during epoll_wait\n");
            close(sock);
            return -1;
        }

        for (int i = 0; i < event_count; i++)
        {
            // Handle incoming connection activity
            if (events[i].data.fd == sock)
            {
                socklen_t client_addr_len = sizeof(client_addr);
                int client_sock = accept(sock, (struct sockaddr *)&client_addr, &client_addr_len);
                if (client_sock < 0)
                {
                    printf("Error accepting request from client!\n");
                    continue;
                }

                // Add new client socket to epoll
                ev.events = EPOLLIN;
                ev.data.fd = client_sock;
                if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_sock, &ev) < 0)
                {
                    printf("Error adding client socket to epoll\n");
                    close(client_sock);
                    continue;
                }
            }
            else
            {
                // IO operations on clients
                int client_sock = events[i].data.fd;
                memset(buffer, 0, BUF_SIZE);

                // Receiving data
                ret = recv(client_sock, buffer, BUF_SIZE, 0);
                if (ret == -1)
                {
                    printf("Failed to receive message\n");
                    goto CLOSE;
                }
                else if (ret == 0)
                {
                    printf("Client disconnected\n");
                    goto CLOSE;
                }

                printf("Received: %s\n", buffer);

                // Sending data
                ret = send(client_sock, message, strlen(message), 0);
                if (ret == -1)
                {
                    printf("Failed to send message\n");
                    goto CLOSE;
                }
                printf("Sent: %s\n", message);

            CLOSE:
                // Removing client socket from epoll
                if (epoll_ctl(epoll_fd, EPOLL_CTL_DEL, client_sock, NULL) < 0)
                {
                    printf("Error removing client socket from epoll\n");
                }
                close(client_sock);

            }
        }
    }

    close(sock);
    return 0;
}
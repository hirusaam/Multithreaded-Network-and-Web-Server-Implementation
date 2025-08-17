#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define BUF_SIZE 1024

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

    printf("Waiting for a client to connect...\n");

    while (1)
    {
        socklen_t client_addr_len = sizeof(client_addr);

        // Accepting connection
        int client_sock = accept(sock, (struct sockaddr *)&client_addr, &client_addr_len);
        if (client_sock < 0)
        {
            printf("Error accepting request from client!\n");
            continue;
        }

        // Receiving data
        ret = recv(client_sock, buffer, BUF_SIZE, 0);
        if (ret == -1)
        {
            printf("Failed to receive message\n");
            close(client_sock);
            continue;
        }
        else if (ret == 0)
        {
            printf("Client disconnected\n");
            close(client_sock);
            continue;
        }

        printf("Received: %s\n", buffer);

        // Sending data
        ret = send(client_sock, message, strlen(message), 0);
        if (ret == -1)
        {
            printf("Failed to send message\n");
            close(client_sock);
            continue;
        }
        printf("Sent: %s\n", message);

        close(client_sock);
    }

    close(sock);
    return 0;
}
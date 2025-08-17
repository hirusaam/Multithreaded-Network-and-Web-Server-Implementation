#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>

#define BUF_SIZE 1024
#define MAX_CLIENTS 128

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

    // For select()
    fd_set rfds;
    int client_sockets[MAX_CLIENTS] = {0};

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
        // Reinitializing socket set
        FD_ZERO(&rfds);
        FD_SET(sock, &rfds);

        for (int i = 0; i < MAX_CLIENTS; i++)
        {
            int sd = client_sockets[i];

            if (sd > 0)
            {
                FD_SET(sd, &rfds);
            }
        }

        ret = select(MAX_CLIENTS, &rfds, NULL, NULL, NULL);
        if (ret < 0)
        {
            printf("Error with select()\n");
            close(sock);
            return -1;
        }

        // Incoming connection activity
        if (FD_ISSET(sock, &rfds))
        {
            socklen_t client_addr_len = sizeof(client_addr);
            memset(&client_addr, 0, sizeof(client_addr));

            // Accepting connection
            int client_sock = accept(sock, (struct sockaddr *)&client_addr, &client_addr_len);
            if (client_sock < 0)
            {
                printf("Error accepting request from client!\n");
                continue;
            }

            // Add socket to the array
            for (int i = 0; i < MAX_CLIENTS; i++)
            {
                if (client_sockets[i] == 0)
                {
                    client_sockets[i] = client_sock;
                    break;
                }
            }
        }

        // IO operations on clients
        for (int i = 0; i < MAX_CLIENTS; i++)
        {
            int sd = client_sockets[i];

            if (FD_ISSET(sd, &rfds))
            {
                memset(buffer, 0, BUF_SIZE);

                // Receiving data
                ret = recv(sd, buffer, BUF_SIZE, 0);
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
                ret = send(sd, message, strlen(message), 0);
                if (ret == -1)
                {
                    printf("Failed to send message\n");
                    goto CLOSE;
                }
                printf("Sent: %s\n", message);

            CLOSE:
                close(sd);
                client_sockets[i] = 0;
            }
        }
    }

    close(sock);
    return 0;
}
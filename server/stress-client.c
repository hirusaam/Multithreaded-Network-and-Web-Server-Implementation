#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/time.h>

#define BUF_SIZE 1024
#define NUM_ITERATIONS 32

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        printf("Usage: %s <server_ip> <server_port> <seed>\n", argv[0]);
        return -1;
    }

    char *ip = argv[1];
    int port = atoi(argv[2]);
    int seed = atoi(argv[3]);

    srand(seed);

    int sock, ret;
    struct sockaddr_in serv_addr;
    char *message = "hello";
    char buffer[BUF_SIZE] = {0};
    struct timeval start, end;

    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        printf("Socket creation error\n");
        return -1;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);

    // Convert IPv4 and IPv6 addresses from text to binary form
    if (inet_pton(AF_INET, ip, &serv_addr.sin_addr) <= 0)
    {
        printf("Invalid address/ Address not supported\n");
        return -1;
    }

    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
    {
        printf("Connection Failed\n");
        return -1;
    }

    double total_time = 0;

    for (int i = 0; i < NUM_ITERATIONS; i++)
    {
        sleep(rand() % 3);
        gettimeofday(&start, NULL); // Start time for performance measurement

        ret = send(sock, message, strlen(message), 0);
        if (ret == -1)
        {
            printf("Failed to send message\n");
            return -1;
        }
        printf("Sent: %s\n", message);

        ret = recv(sock, buffer, BUF_SIZE, 0);
        if (ret == -1)
        {
            printf("Failed to receive message\n");
            return -1;
        }
        printf("Received: %s\n", buffer);

        gettimeofday(&end, NULL); // End time for performance measurement
        double time_taken = (end.tv_sec - start.tv_sec) * 1000.0;
        time_taken += (end.tv_usec - start.tv_usec) / 1000.0;
        total_time += time_taken;
    }

    printf("Total Time: %.6f milliseconds\n", total_time);
    close(sock);

    return 0;
}

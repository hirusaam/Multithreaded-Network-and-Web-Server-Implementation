#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define BUFFSIZE 1024
#define BACKLOG 64

int main() {
    int server_fd, client_fd;
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);
    char buff[BUFFSIZE];
    char sended_word[] = "World";

    address.sin_family = AF_INET; 
    address.sin_addr.s_addr = INADDR_ANY; 
    address.sin_port = htons(8080); 

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    bind(server_fd, (struct sockaddr*)&address, sizeof(address)); // sockaddr_in -> sockaddr

    listen(server_fd, BACKLOG);

    printf("Serevr is now listening for incoming connections.... \n");

    while (1) {
        client_fd = accept(server_fd, (struct sockaddr*)&address, &addrlen);

        // Clear buffer
        memset(buff, 0, BUFFSIZE);
        
        read(client_fd, buff, BUFFSIZE);
        printf("Received msg: %s\n", buff);

        // Check if the received message is "hello"
        if (strcmp(buff, "hello") == 0) {
            send(client_fd, sended_word, strlen(sended_word), 0);
            printf("sent teh word \"world\" \n");
        } else {
            char response[] = "Unknown command";
            send(client_fd, response, strlen(response), 0);
        }
        
        close(client_fd);
    }

    return 0;
}

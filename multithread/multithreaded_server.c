#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>

#define BUFFSIZE 1024

// Structure to hold client connection data
typedef struct {
    int client_fd;
} ClientData;

// Node structure for linked list
typedef struct Node {
    ClientData data;
    struct Node* next;
} Node;

// Queue structure
typedef struct {
    Node* front;
    Node* rear;
    int size;
    pthread_mutex_t lock;
    pthread_cond_t cond;
} Queue;

// Function to create a new queue
Queue* create_queue() {
    Queue* q = malloc(sizeof(Queue));
    if (!q) {
        perror("Failed to create queue");
        exit(EXIT_FAILURE);
    }
    q->front = q->rear = NULL;
    q->size = 0;
    pthread_mutex_init(&q->lock, NULL);
    pthread_cond_init(&q->cond, NULL);
    return q;
}

// Function to add a task to the queue
void enqueue(Queue* q, ClientData data) {
    Node* new_node = malloc(sizeof(Node));
    if (!new_node) {
        perror("Failed to allocate memory for new node");
        exit(EXIT_FAILURE);
    }
    new_node->data = data;
    new_node->next = NULL;

    pthread_mutex_lock(&q->lock);
    if (q->rear) {
        q->rear->next = new_node; // Link new node at the end
    } else {
        q->front = new_node; // If queue is empty, front is the new node
    }
    q->rear = new_node; // Update rear
    q->size++;
    pthread_cond_signal(&q->cond); // Signal that new data is available
    pthread_mutex_unlock(&q->lock);
}

// Function to remove a task from the queue
ClientData dequeue(Queue* q) {
    pthread_mutex_lock(&q->lock);
    while (q->size == 0) {
        pthread_cond_wait(&q->cond, &q->lock); // Wait for an item
    }

    Node* temp = q->front;
    ClientData data = temp->data;
    q->front = q->front->next;
    if (!q->front) {
        q->rear = NULL; // Queue is empty now
    }
    q->size--;
    free(temp); // Free the old node
    pthread_mutex_unlock(&q->lock);
    return data;
}

// Function to handle client requests
void* handle_client(void* arg) {
    Queue* q = (Queue*)arg;
    while (1) {
        ClientData data = dequeue(q);

        // Handle the client
        char buff[BUFFSIZE];
        char response[] = "World";

        // Read from the client
        read(data.client_fd, buff, BUFFSIZE);
        printf("Received msg: %s\n", buff);

        // Send response to the client
        send(data.client_fd, response, strlen(response), 0);
        close(data.client_fd);
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <port> <thread_pool_size>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int port = atoi(argv[1]);
    int thread_pool_size = atoi(argv[2]);

    int server_fd;
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);

    address.sin_family = AF_INET; // IPv4
    address.sin_addr.s_addr = INADDR_ANY; // 0.0.0.0
    address.sin_port = htons(port); // Port number

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    bind(server_fd, (struct sockaddr*)&address, sizeof(address));
    listen(server_fd, 5);

    // Create the task queue
    Queue* task_queue = create_queue();

    // Create worker threads
    pthread_t threads[thread_pool_size];
    for (int i = 0; i < thread_pool_size; i++) {
        pthread_create(&threads[i], NULL, handle_client, (void*)task_queue);
    }

    while (1) {
        int client_fd = accept(server_fd, (struct sockaddr*)&address, &addrlen);
        ClientData new_task = { client_fd };
        enqueue(task_queue, new_task); // Add the client to the queue
    }

    // Cleanup (this will never be reached in this example)
    for (int i = 0; i < thread_pool_size; i++) {
        pthread_join(threads[i], NULL);
    }

    // Free the queue (not reachable in this code)
    free(task_queue);
    close(server_fd);

    return 0;
}

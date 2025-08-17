#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>

// Global variables
long sum = 0;
long odd = 0;
long even = 0;
long min = INT_MAX;
long max = INT_MIN;
bool done = false;

pthread_mutex_t lock;

// Task queue structure
typedef struct Task {
    char type;
    long num;
    struct Task *next;
} Task;

// Queue Variables
Task *head = NULL;
Task *tail = NULL;
pthread_mutex_t lock;
pthread_cond_t cond;

void processtask(long number);

void processtask(long number)
{
    // simulate burst time
    sleep(number);

    // update global variables
    pthread_mutex_lock(&lock);
    sum += number;
    if (number % 2 == 1)
    {
        odd++;
    }
    else
    {
        even++;
    }
    if (number < min)
    {
        min = number;
    }
    if (number > max)
    {
        max = number;
    }
    pthread_mutex_unlock(&lock);
}

// Worker threads
void *worker_thread(void *arg) {
    while (1) {
        Task *task;

        pthread_mutex_lock(&lock);

        // Wait
        while (head == NULL && !done) {
            pthread_cond_wait(&cond, &lock);
        }

        //Completed : exit thread
        if (head == NULL && done) {
            pthread_mutex_unlock(&lock);
            break;
        }

        // Fetch
        task = head;
        head = head->next;
        if (head == NULL) {
            tail = NULL;
        }

        pthread_mutex_unlock(&lock);

        // processing task
        if (task->type == 'p') {
            processtask(task->num);
            printf("Task completed\n");
        } 
        // waiting period
        else if (task->type == 'w') {
            sleep(task->num);
            printf("Wait Over\n");
        } else {
            printf("ERROR: Type Unrecognizable: '%c'\n", task->type);
        }

        // Free memory
        free(task);
    }

    return NULL;
}

// Add tasks to queue
void enque(char type, long num)
{
    Task *newTask = (Task *)malloc(sizeof(Task));

    newTask->type = type;
    newTask->num = num;
    newTask->next = NULL;

    pthread_mutex_lock(&lock);

    if (tail == NULL) 
    {
        head = newTask;
        tail = newTask;
    } 
    else 
    {
        tail->next = newTask;
        tail = newTask;
    }

    pthread_cond_signal(&cond);
    pthread_mutex_unlock(&lock);
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        printf("Usage: %s <infile> <threadNum>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    pthread_mutex_init(&lock, NULL);
    pthread_cond_init(&cond, NULL);

    char *fn = argv[1];
    int threadNum = atoi(argv[2]);

    // Create thread pool
    pthread_t threads[threadNum];
    for (int i = 0; i < threadNum; i++) 
    {
        pthread_create(&threads[i], NULL, worker_thread, NULL);
    }

    // Read from file
    FILE *fin = fopen(fn, "r");
    long t;
    fscanf(fin, "%ld\n", &t);
    printf("The number of tasks are : %ld \n", t);
    char type;
    long num;
    while (fscanf(fin, "%c %ld\n", &type, &num) == 2) 
    {
        enque(type, num);
    }

    fclose(fin);

    // Signal : no more tasks are coming
    pthread_mutex_lock(&lock);
    done = true;
    pthread_cond_broadcast(&cond);
    pthread_mutex_unlock(&lock);

    // Join all worker threads
    for (int i = 0; i < threadNum; i++) 
    {
        pthread_join(threads[i], NULL);
    }

    // Destroy mutexes
    pthread_mutex_destroy(&lock);
    pthread_cond_destroy(&cond);

    // Print global variables
    printf("%ld %ld %ld %ld %ld\n", sum, odd, even, min, max);

    return (EXIT_SUCCESS);
}
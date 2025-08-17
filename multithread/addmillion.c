#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <sys/time.h>

int account_balance = 0;
pthread_mutex_t lock;

void *increment(void *arg)
{
    
    int million = *(int *)arg;
    for (int i = 0; i < million * 1000000; i++)
    {
        pthread_mutex_lock(&lock);
        account_balance++;
        pthread_mutex_unlock(&lock);
    }
    
    return NULL;
}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <number_of_threads>\n", argv[0]);
        return 1;
    }

    int threadNum = atoi(argv[1]);
    if (threadNum <= 0 || (threadNum & (threadNum - 1)) != 0) {
        fprintf(stderr, "Please enter a positive power of 2 for threads.\n");
        return 1;
    }

    pthread_t th[threadNum];
    int million_per_thread = 2048 / threadNum;
    
    // Initialize the mutex
    pthread_mutex_init(&lock, NULL);

    struct timeval start, end;
    gettimeofday(&start, NULL);

    for (int i = 0; i < threadNum; i++)
    {
        if (pthread_create(&th[i], NULL, &increment, &million_per_thread) != 0)
        {
            perror("Failed to create thread");
            return 1;
        }
        // printf("Transaction %d has started\n", i);
    }
    
    for (int i = 0; i < threadNum; i++)
    {
        if (pthread_join(th[i], NULL) != 0)
        {
            return 2;
        }
        // printf("Transaction %d has finished\n", i);
    }

    gettimeofday(&end, NULL);
    long time_taken = ((end.tv_sec - start.tv_sec) * 1000) + ((end.tv_usec - start.tv_usec) / 1000);

    printf("Account Balance is: %d\n", account_balance);
    printf("Time spent: %ld ms\n", time_taken);

    // Destroy the mutex
    pthread_mutex_destroy(&lock);
    
    return 0;
}

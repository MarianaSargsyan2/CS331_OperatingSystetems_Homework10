#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <errno.h>

#define K 3
#define N 8

sem_t printers;
pthread_mutex_t counter_mutex;
int active = 0;
int max_active = 0;

void *print_job(void *arg)
{
    int id = *(int *)arg;

    while (sem_wait(&printers) == -1) {
        if (errno != EINTR) {
            perror("sem_wait");
            exit(EXIT_FAILURE);
        }
    }

    pthread_mutex_lock(&counter_mutex);
    active++;
    if (active > max_active)
        max_active = active;
    printf("Thread %d is printing (active: %d)\n", id, active);
    pthread_mutex_unlock(&counter_mutex);

    usleep(100000); // Simulate printing for 100 ms.

    pthread_mutex_lock(&counter_mutex);
    active--;
    printf("Thread %d finished    (active: %d)\n", id, active);
    pthread_mutex_unlock(&counter_mutex);

    sem_post(&printers);
    return NULL;
}

int main(void)
{
    pthread_t threads[N];
    int ids[N];

    if (sem_init(&printers, 0, K) == -1 ||
        pthread_mutex_init(&counter_mutex, NULL) != 0) {
        fprintf(stderr, "Synchronization initialization failed.\n");
        return 1;
    }

    printf("Available printers: %d\n", K);

    for (int i = 0; i < N; i++) {
        ids[i] = i + 1;
        if (pthread_create(&threads[i], NULL, print_job, &ids[i]) != 0)
            exit(EXIT_FAILURE);
    }

    for (int i = 0; i < N; i++)
        pthread_join(threads[i], NULL);

    printf("Maximum simultaneous jobs: %d\n", max_active);
    printf("Final active jobs: %d\n", active);
    printf("Printer limit respected: %s\n", max_active <= K ? "yes" : "no");

    sem_destroy(&printers);
    pthread_mutex_destroy(&counter_mutex);

    return 0;
}

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#define N 4
#define M 1000000

long long counter = 0;
pthread_mutex_t mutex;
pthread_spinlock_t spinlock;

enum Mode { NONE, MUTEX, SPIN };
enum Mode mode;

void *increment(void *arg)
{
    (void)arg;

    for (int i = 0; i < M; i++) {
        if (mode == MUTEX) {
            pthread_mutex_lock(&mutex);
            counter++;
            pthread_mutex_unlock(&mutex);
        } else if (mode == SPIN) {
            pthread_spin_lock(&spinlock);
            counter++;
            pthread_spin_unlock(&spinlock);
        } else {
            counter++;
        }
    }

    return NULL;
}

int main(int argc, char *argv[])
{
    pthread_t threads[N];

    if (argc != 2) {
        fprintf(stderr, "Usage: %s none|mutex|spin\n", argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "none") == 0) {
        mode = NONE;
    } else if (strcmp(argv[1], "mutex") == 0) {
        mode = MUTEX;
        if (pthread_mutex_init(&mutex, NULL) != 0)
            return 1;
    } else if (strcmp(argv[1], "spin") == 0) {
        mode = SPIN;
        if (pthread_spin_init(&spinlock, PTHREAD_PROCESS_PRIVATE) != 0)
            return 1;
    } else {
        fprintf(stderr, "Invalid mode. Use none, mutex or spin.\n");
        return 1;
    }

    for (int i = 0; i < N; i++) {
        if (pthread_create(&threads[i], NULL, increment, NULL) != 0) {
            fprintf(stderr, "Could not create thread.\n");
            exit(EXIT_FAILURE);
        }
    }

    for (int i = 0; i < N; i++)
        pthread_join(threads[i], NULL);

    printf("Mode: %s\n", argv[1]);
    printf("Expected value: %lld\n", (long long)N * M);
    printf("Actual value:   %lld\n", counter);

    if (mode == MUTEX)
        pthread_mutex_destroy(&mutex);
    else if (mode == SPIN)
        pthread_spin_destroy(&spinlock);

    return 0;
}

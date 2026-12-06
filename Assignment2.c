#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

#define DEPOSIT_THREADS 2
#define WITHDRAW_THREADS 2
#define N (DEPOSIT_THREADS + WITHDRAW_THREADS)
#define M 4000

long long balance = 0;
pthread_mutex_t mutex;
pthread_spinlock_t spinlock;
int use_spin;
int long_cs;

void *transaction(void *arg)
{
    int deposit = *(int *)arg;

    for (int i = 0; i < M; i++) {
        if (use_spin)
            pthread_spin_lock(&spinlock);
        else
            pthread_mutex_lock(&mutex);

        if (deposit)
            balance++;
        else
            balance--;

        // The delay is inside the critical section.
        if (long_cs)
            usleep(100);

        if (use_spin)
            pthread_spin_unlock(&spinlock);
        else
            pthread_mutex_unlock(&mutex);
    }

    return NULL;
}

int main(int argc, char *argv[])
{
    pthread_t threads[N];
    int types[N];

    if (argc != 3 ||
        (strcmp(argv[1], "mutex") != 0 && strcmp(argv[1], "spin") != 0) ||
        (strcmp(argv[2], "short") != 0 && strcmp(argv[2], "long") != 0)) {
        fprintf(stderr, "Usage: %s mutex|spin short|long\n", argv[0]);
        return 1;
    }

    use_spin = strcmp(argv[1], "spin") == 0;
    long_cs = strcmp(argv[2], "long") == 0;

    if (use_spin) {
        if (pthread_spin_init(&spinlock, PTHREAD_PROCESS_PRIVATE) != 0)
            return 1;
    } else {
        if (pthread_mutex_init(&mutex, NULL) != 0)
            return 1;
    }

    for (int i = 0; i < N; i++) {
        types[i] = i < DEPOSIT_THREADS;
        if (pthread_create(&threads[i], NULL, transaction, &types[i]) != 0) {
            fprintf(stderr, "Could not create thread.\n");
            exit(EXIT_FAILURE);
        }
    }

    for (int i = 0; i < N; i++)
        pthread_join(threads[i], NULL);

    printf("Mode: %s, critical section: %s\n", argv[1], argv[2]);
    printf("Final balance: %lld\n", balance);

    if (use_spin)
        pthread_spin_destroy(&spinlock);
    else
        pthread_mutex_destroy(&mutex);

    return 0;
}

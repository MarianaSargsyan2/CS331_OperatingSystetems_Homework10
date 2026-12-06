#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <errno.h>

#define N 5

sem_t semA, semB, semC;

void wait_sem(sem_t *sem)
{
    while (sem_wait(sem) == -1) {
        if (errno != EINTR) {
            perror("sem_wait");
            exit(EXIT_FAILURE);
        }
    }
}

void *thread_A(void *arg)
{
    (void)arg;
    for (int i = 0; i < N; i++) {
        wait_sem(&semA);
        printf("A %d\n", i);
        sem_post(&semB);
    }
    return NULL;
}

void *thread_B(void *arg)
{
    (void)arg;
    for (int i = 0; i < N; i++) {
        wait_sem(&semB);
        printf("B %d\n", i);
        sem_post(&semC);
    }
    return NULL;
}

void *thread_C(void *arg)
{
    (void)arg;
    for (int i = 0; i < N; i++) {
        wait_sem(&semC);
        printf("C %d\n", i);
        sem_post(&semA);
    }
    return NULL;
}

int main(void)
{
    pthread_t a, b, c;

    // Only A can proceed initially.
    if (sem_init(&semA, 0, 1) == -1 ||
        sem_init(&semB, 0, 0) == -1 ||
        sem_init(&semC, 0, 0) == -1) {
        perror("sem_init");
        return 1;
    }

    if (pthread_create(&a, NULL, thread_A, NULL) != 0 ||
        pthread_create(&b, NULL, thread_B, NULL) != 0 ||
        pthread_create(&c, NULL, thread_C, NULL) != 0)
        exit(EXIT_FAILURE);

    pthread_join(a, NULL);
    pthread_join(b, NULL);
    pthread_join(c, NULL);

    sem_destroy(&semA);
    sem_destroy(&semB);
    sem_destroy(&semC);

    return 0;
}

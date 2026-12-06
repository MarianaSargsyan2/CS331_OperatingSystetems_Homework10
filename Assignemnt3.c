#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <errno.h>

#define BUFFER_SIZE 8
#define P 2
#define C 2
#define K 6
#define TOTAL_ITEMS (P * K)

int buffer[BUFFER_SIZE];
int in_pos = 0;
int out_pos = 0;

sem_t empty_slots;
sem_t full_slots;
pthread_mutex_t buffer_mutex;
int produced = 0;
int consumed = 0;

void wait_sem(sem_t *sem)
{
    // Retry if the wait was interrupted by a signal.
    while (sem_wait(sem) == -1) {
        if (errno != EINTR) {
            perror("sem_wait");
            exit(EXIT_FAILURE);
        }
    }
}

void *producer(void *arg)
{
    int id = *(int *)arg;

    for (int i = 0; i < K; i++) {
        int item = id * K + i + 1;

        wait_sem(&empty_slots);
        pthread_mutex_lock(&buffer_mutex);

        buffer[in_pos] = item;
        in_pos = (in_pos + 1) % BUFFER_SIZE;
        produced++;
        printf("Producer %d produced %d\n", id + 1, item);

        pthread_mutex_unlock(&buffer_mutex);
        sem_post(&full_slots);
    }

    return NULL;
}

void *consumer(void *arg)
{
    int id = *(int *)arg;
    // Distribute all items among consumers, including any remainder.
    int count = TOTAL_ITEMS / C + (id < TOTAL_ITEMS % C);

    for (int i = 0; i < count; i++) {
        wait_sem(&full_slots);
        pthread_mutex_lock(&buffer_mutex);

        int item = buffer[out_pos];
        out_pos = (out_pos + 1) % BUFFER_SIZE;
        consumed++;
        printf("Consumer %d consumed %d\n", id + 1, item);

        pthread_mutex_unlock(&buffer_mutex);
        sem_post(&empty_slots);
    }

    return NULL;
}

int main(void)
{
    pthread_t producers[P], consumers[C];
    int producer_ids[P], consumer_ids[C];

    if (sem_init(&empty_slots, 0, BUFFER_SIZE) == -1 ||
        sem_init(&full_slots, 0, 0) == -1 ||
        pthread_mutex_init(&buffer_mutex, NULL) != 0) {
        fprintf(stderr, "Synchronization initialization failed.\n");
        return 1;
    }

    for (int i = 0; i < P; i++) {
        producer_ids[i] = i;
        if (pthread_create(&producers[i], NULL, producer, &producer_ids[i]) != 0)
            exit(EXIT_FAILURE);
    }

    for (int i = 0; i < C; i++) {
        consumer_ids[i] = i;
        if (pthread_create(&consumers[i], NULL, consumer, &consumer_ids[i]) != 0)
            exit(EXIT_FAILURE);
    }

    for (int i = 0; i < P; i++)
        pthread_join(producers[i], NULL);
    for (int i = 0; i < C; i++)
        pthread_join(consumers[i], NULL);

    printf("Total produced: %d\n", produced);
    printf("Total consumed: %d\n", consumed);

    sem_destroy(&empty_slots);
    sem_destroy(&full_slots);
    pthread_mutex_destroy(&buffer_mutex);

    return 0;
}

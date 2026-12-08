#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#define BUFFER_SIZE 5
#define NUM_PRODUCERS 2
#define NUM_CONSUMERS 3
#define NUMITEMS 6

typedef struct {
    int item[BUFFER_SIZE];
    int totalitems;
    int in, out;
    pthread_mutex_t mutex;
    pthread_cond_t full;
    pthread_cond_t empty;
} buffer_t;

buffer_t bb = { {0, 0, 0, 0, 0}, 0, 0, 0,
    PTHREAD_MUTEX_INITIALIZER,
    PTHREAD_COND_INITIALIZER,
    PTHREAD_COND_INITIALIZER};

int produce_item(int id)
{
    int item = (int)(100.0 * rand() / (RAND_MAX + 1.0));
    sleep((unsigned long)(3.0 * rand() / (RAND_MAX + 1.0)));
    printf("producer %d: produce_item: item=%d\n", id, item);
    return item;
}

int insert_item(int item)
{
    int status;

    status = pthread_mutex_lock(&bb.mutex);
    if (status != 0)
        return status;

    while (bb.totalitems >= BUFFER_SIZE && status == 0)
        status = pthread_cond_wait(&bb.empty, &bb.mutex);
    if (status != 0) {
        pthread_mutex_unlock(&bb.mutex);
        return status;
    }

    bb.item[bb.in] = item;
    bb.in = (bb.in + 1) % BUFFER_SIZE;
    bb.totalitems++;
    printf("    buffer: %d/%d\n", bb.totalitems, BUFFER_SIZE);

    if ((status = pthread_cond_signal(&bb.full))) {
        pthread_mutex_unlock(&bb.mutex);
        return status;
    }
    return pthread_mutex_unlock(&bb.mutex);
}

void consume_item(int id, int item)
{
    sleep((unsigned long)(3.0 * rand() / (RAND_MAX + 1.0)));
    printf("\t\tconsumer %d: consume_item: item=%d\n", id, item);
}

int remove_item(int *temp)
{
    int status;

    status = pthread_mutex_lock(&bb.mutex);
    if (status != 0)
        return status;

    while (bb.totalitems <= 0 && status == 0)
        status = pthread_cond_wait(&bb.full, &bb.mutex);
    if (status != 0) {
        pthread_mutex_unlock(&bb.mutex);
        return status;
    }

    *temp = bb.item[bb.out];
    bb.out = (bb.out + 1) % BUFFER_SIZE;
    bb.totalitems--;

    if ((status = pthread_cond_signal(&bb.empty))) {
        pthread_mutex_unlock(&bb.mutex);
        return status;
    }
    return pthread_mutex_unlock(&bb.mutex);
}

void *producer(void *arg)
{
    int item, i;
    int id = (long)arg;

    for (i = 0; i < NUMITEMS; i++) {
        item = produce_item(id);
        insert_item(item);
    }
    printf("producer %d 끝\n", id);
    return NULL;
}

void *consumer(void *arg)
{
    int item, i;
    int id = (long)arg;

    for (i = 0; i < NUMITEMS * NUM_PRODUCERS / NUM_CONSUMERS; i++) {
        remove_item(&item);
        consume_item(id, item);
    }
    printf("\t\tconsumer %d 끝\n", id);
    return NULL;
}

int main()
{
    int status;
    long i;
    pthread_t producer_tid[NUM_PRODUCERS], consumer_tid[NUM_CONSUMERS];

    for (i = 0; i < NUM_PRODUCERS; i++) {
        status = pthread_create(&producer_tid[i], NULL, producer, (void *)i);
        if (status != 0)
            perror("Create producer thread");
    }
    for (i = 0; i < NUM_CONSUMERS; i++) {
        status = pthread_create(&consumer_tid[i], NULL, consumer, (void *)i);
        if (status != 0)
            perror("Create consumer thread");
    }

    for (i = 0; i < NUM_PRODUCERS; i++) {
        status = pthread_join(producer_tid[i], NULL);
        if (status != 0)
            perror("Join producer thread");
    }
    for (i = 0; i < NUM_CONSUMERS; i++) {
        status = pthread_join(consumer_tid[i], NULL);
        if (status != 0)
            perror("Join consumer thread");
    }
    printf("모든 쓰레드 종료\n");
    return 0;
}

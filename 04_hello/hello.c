#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#define COUNT 5

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
int flag = 0;

void *child(void *arg)
{
    int i;

    for (i = 0; i < COUNT; i++) {
        pthread_mutex_lock(&mutex);
        while (flag != 1)
            pthread_cond_wait(&cond, &mutex);
        printf("hello child\n");
        sleep(1);
        flag = 0;
        pthread_cond_signal(&cond);
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

int main()
{
    pthread_t tid;
    int i, status;

    status = pthread_create(&tid, NULL, child, NULL);
    if (status != 0) {
        perror("Create thread");
        exit(1);
    }

    for (i = 0; i < COUNT; i++) {
        pthread_mutex_lock(&mutex);
        while (flag != 0)
            pthread_cond_wait(&cond, &mutex);
        printf("hello parent\n");
        sleep(1);
        flag = 1;
        pthread_cond_signal(&cond);
        pthread_mutex_unlock(&mutex);
    }

    pthread_join(tid, NULL);
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&cond);
    return 0;
}

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define NUM_THREADS 5

void *hello_thread(void *arg)
{
    printf("Thread %ld: Hello, World! (tid=%lu)\n", (long)arg, (unsigned long)pthread_self());
    return arg;
}

int main()
{
    pthread_t tid[NUM_THREADS];
    long i;
    int status;

    for (i = 0; i < NUM_THREADS; i++) {
        status = pthread_create(&tid[i], NULL, hello_thread, (void *)i);
        if (status != 0) {
            fprintf(stderr, "Create thread %ld: %d", i, status);
            exit(1);
        }
    }
    pthread_exit(NULL);
}

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

void *join_thread(void *arg)
{
    printf("thread: %ld 받음, %ld 반환\n", (long)arg, (long)arg * 2);
    pthread_exit((void *)((long)arg * 2));
}

int main(int argc, char *argv[])
{
    pthread_t tid;
    long arg;
    int status;
    void *result;

    if (argc < 2) {
        fprintf(stderr, "Usage: jointhread <number>\n");
        exit(1);
    }
    arg = atoi(argv[1]);

    status = pthread_create(&tid, NULL, join_thread, (void *)arg);
    if (status != 0) {
        fprintf(stderr, "Create thread: %d", status);
        exit(1);
    }
    status = pthread_join(tid, &result);
    if (status != 0) {
        fprintf(stderr, "Join thread: %d", status);
        exit(1);
    }
    printf("main: join 결과 = %ld\n", (long)result);
    return (int)(long)result;
}

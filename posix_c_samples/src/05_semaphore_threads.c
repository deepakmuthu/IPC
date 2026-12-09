#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include "common.h"

#define THREAD_COUNT 4

static sem_t resource_slots;

static int semaphore_wait(sem_t *sem)
{
    int rc;
    do { rc = sem_wait(sem); } while (rc == -1 && errno == EINTR);
    return rc;
}

static void *worker(void *argument)
{
    long worker_id = (long)argument;

    if (semaphore_wait(&resource_slots) == -1) {
        perror("sem_wait");
        return (void *)1;
    }

    printf("Worker %ld acquired a resource slot\n", worker_id);
    printf("Worker %ld is using the resource\n", worker_id);

    if (sem_post(&resource_slots) == -1) {
        perror("sem_post");
        return (void *)1;
    }

    printf("Worker %ld released the resource slot\n", worker_id);
    return NULL;
}

int main(void)
{
    pthread_t threads[THREAD_COUNT];
    int created = 0;

    /* pshared=0: semaphore is shared by threads of this process. */
    if (sem_init(&resource_slots, 0, 2) == -1) {
        perror("sem_init");
        return EXIT_FAILURE;
    }

    for (long i = 0; i < THREAD_COUNT; ++i) {
        int rc = pthread_create(&threads[i], NULL, worker, (void *)i);
        if (report_pthread_error(rc, "pthread_create") == -1)
            break;
        ++created;
    }

    int failed = (created != THREAD_COUNT);
    for (int i = 0; i < created; ++i) {
        void *result = NULL;
        int rc = pthread_join(threads[i], &result);
        if (report_pthread_error(rc, "pthread_join") == -1 || result != NULL)
            failed = 1;
    }

    if (sem_destroy(&resource_slots) == -1) {
        perror("sem_destroy");
        failed = 1;
    }

    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}

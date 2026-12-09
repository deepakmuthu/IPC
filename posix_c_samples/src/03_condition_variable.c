#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include "common.h"

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t condition = PTHREAD_COND_INITIALIZER;
static int data_ready = 0;

static void *consumer_thread(void *unused)
{
    (void)unused;

    int rc = pthread_mutex_lock(&mutex);
    if (report_pthread_error(rc, "consumer pthread_mutex_lock") == -1)
        return (void *)1;

    /* Predicate must be checked in a loop because spurious wakeups are allowed. */
    while (!data_ready) {
        rc = pthread_cond_wait(&condition, &mutex);
        if (report_pthread_error(rc, "pthread_cond_wait") == -1) {
            /* POSIX specifies the mutex is reacquired before wait returns. */
            pthread_mutex_unlock(&mutex);
            return (void *)1;
        }
    }

    puts("Consumer: data is ready; processing it");

    rc = pthread_mutex_unlock(&mutex);
    if (report_pthread_error(rc, "consumer pthread_mutex_unlock") == -1)
        return (void *)1;

    return NULL;
}

int main(void)
{
    pthread_t consumer;
    int rc = pthread_create(&consumer, NULL, consumer_thread, NULL);
    if (report_pthread_error(rc, "pthread_create") == -1)
        return EXIT_FAILURE;

    rc = pthread_mutex_lock(&mutex);
    if (report_pthread_error(rc, "producer pthread_mutex_lock") == -1)
        return EXIT_FAILURE;

    data_ready = 1;

    rc = pthread_cond_signal(&condition);
    if (report_pthread_error(rc, "pthread_cond_signal") == -1) {
        pthread_mutex_unlock(&mutex);
        return EXIT_FAILURE;
    }

    rc = pthread_mutex_unlock(&mutex);
    if (report_pthread_error(rc, "producer pthread_mutex_unlock") == -1)
        return EXIT_FAILURE;

    void *thread_result = NULL;
    rc = pthread_join(consumer, &thread_result);
    if (report_pthread_error(rc, "pthread_join") == -1)
        return EXIT_FAILURE;
    if (thread_result != NULL)
        return EXIT_FAILURE;

    rc = pthread_cond_destroy(&condition);
    if (report_pthread_error(rc, "pthread_cond_destroy") == -1)
        return EXIT_FAILURE;
    rc = pthread_mutex_destroy(&mutex);
    if (report_pthread_error(rc, "pthread_mutex_destroy") == -1)
        return EXIT_FAILURE;

    return EXIT_SUCCESS;
}

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include "common.h"

#define ITERATIONS 100000

static pthread_mutex_t counter_mutex = PTHREAD_MUTEX_INITIALIZER;
static long shared_counter = 0;

static void *increment_counter(void *unused)
{
    (void)unused;

    for (int i = 0; i < ITERATIONS; ++i) {
        int rc = pthread_mutex_lock(&counter_mutex);
        if (report_pthread_error(rc, "pthread_mutex_lock") == -1)
            return (void *)1;

        ++shared_counter;

        rc = pthread_mutex_unlock(&counter_mutex);
        if (report_pthread_error(rc, "pthread_mutex_unlock") == -1)
            return (void *)1;
    }

    return NULL;
}

int main(void)
{
    pthread_t first, second;
    int rc = pthread_create(&first, NULL, increment_counter, NULL);
    if (report_pthread_error(rc, "pthread_create(first)") == -1)
        return EXIT_FAILURE;

    rc = pthread_create(&second, NULL, increment_counter, NULL);
    if (report_pthread_error(rc, "pthread_create(second)") == -1) {
        rc = pthread_join(first, NULL);
        report_pthread_error(rc, "pthread_join(first)");
        return EXIT_FAILURE;
    }

    void *first_result = NULL;
    void *second_result = NULL;

    rc = pthread_join(first, &first_result);
    if (report_pthread_error(rc, "pthread_join(first)") == -1)
        return EXIT_FAILURE;

    rc = pthread_join(second, &second_result);
    if (report_pthread_error(rc, "pthread_join(second)") == -1)
        return EXIT_FAILURE;

    if (first_result != NULL || second_result != NULL) {
        fprintf(stderr, "A worker reported an error\n");
        return EXIT_FAILURE;
    }

    printf("Expected counter: %d\n", 2 * ITERATIONS);
    printf("Actual counter:   %ld\n", shared_counter);

    rc = pthread_mutex_destroy(&counter_mutex);
    if (report_pthread_error(rc, "pthread_mutex_destroy") == -1)
        return EXIT_FAILURE;

    return EXIT_SUCCESS;
}

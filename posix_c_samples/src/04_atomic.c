#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include "common.h"

#define ITERATIONS 100000

static atomic_int counter;

static void *increment_counter(void *unused)
{
    (void)unused;

    for (int i = 0; i < ITERATIONS; ++i)
        atomic_fetch_add_explicit(&counter, 1, memory_order_relaxed);

    return NULL;
}

int main(void)
{
    atomic_init(&counter, 0);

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

    rc = pthread_join(first, NULL);
    if (report_pthread_error(rc, "pthread_join(first)") == -1)
        return EXIT_FAILURE;
    rc = pthread_join(second, NULL);
    if (report_pthread_error(rc, "pthread_join(second)") == -1)
        return EXIT_FAILURE;

    printf("Atomic counter: %d\n", atomic_load_explicit(&counter, memory_order_relaxed));
    printf("Lock-free: %s\n", atomic_is_lock_free(&counter) ? "yes" : "no");
    return EXIT_SUCCESS;
}

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include "common.h"

struct thread_argument {
    const char *message;
};

static void *worker(void *argument)
{
    const struct thread_argument *arg = argument;
    printf("Worker thread: %s\n", arg->message);
    return NULL;
}

int main(void)
{
    pthread_t thread;
    struct thread_argument arg = { .message = "Hello from pthread" };

    int rc = pthread_create(&thread, NULL, worker, &arg);
    if (report_pthread_error(rc, "pthread_create") == -1)
        return EXIT_FAILURE;

    rc = pthread_join(thread, NULL);
    if (report_pthread_error(rc, "pthread_join") == -1)
        return EXIT_FAILURE;

    puts("Main thread: worker completed");
    return EXIT_SUCCESS;
}

#include <mqueue.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

#define QUEUE_NAME "/demo_posix_queue_v2"
#define MESSAGE_SIZE 128

int main(void)
{
    mqd_t queue = (mqd_t)-1;
    int exit_status = EXIT_FAILURE;

    struct mq_attr attributes = {0};
    attributes.mq_maxmsg = 10;
    attributes.mq_msgsize = MESSAGE_SIZE;

    /* Remove a stale name from a previous abnormal run. */
    if (mq_unlink(QUEUE_NAME) == -1 && errno != ENOENT) {
        perror("mq_unlink(old)");
        return EXIT_FAILURE;
    }

    queue = mq_open(QUEUE_NAME, O_CREAT | O_EXCL | O_RDWR, 0600, &attributes);
    if (queue == (mqd_t)-1) {
        perror("mq_open");
        goto cleanup;
    }

    const char message[] = "Hello through POSIX message queue";
    if (mq_send(queue, message, sizeof(message), 4) == -1) {
        perror("mq_send");
        goto cleanup;
    }

    char buffer[MESSAGE_SIZE];
    unsigned int priority = 0;
    ssize_t received = mq_receive(queue, buffer, sizeof(buffer), &priority);
    if (received == -1) {
        perror("mq_receive");
        goto cleanup;
    }

    /* mq_receive returns the exact message length; it does not append '\0'. */
    if ((size_t)received < sizeof(buffer))
        buffer[received] = '\0';
    else
        buffer[sizeof(buffer) - 1] = '\0';

    printf("Received %zd bytes, priority %u: %s\n", received, priority, buffer);
    exit_status = EXIT_SUCCESS;

cleanup:
    if (queue != (mqd_t)-1 && mq_close(queue) == -1)
        perror("mq_close");

    if (mq_unlink(QUEUE_NAME) == -1 && errno != ENOENT)
        perror("mq_unlink");

    return exit_status;
}

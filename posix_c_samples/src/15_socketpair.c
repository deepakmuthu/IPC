#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "common.h"

#define BUFFER_SIZE 128

int main(void)
{
    int sockets[2] = {-1, -1};
    pid_t child_pid;
    int status = EXIT_FAILURE;

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == -1) {
        perror("socketpair");
        return EXIT_FAILURE;
    }

    child_pid = fork();
    if (child_pid == -1) {
        perror("fork");
        close(sockets[0]);
        close(sockets[1]);
        return EXIT_FAILURE;
    }

    if (child_pid == 0) {
        close(sockets[0]);

        char request[BUFFER_SIZE];
        ssize_t count;
        do {
            count = read(sockets[1], request, sizeof(request) - 1);
        } while (count == -1 && errno == EINTR);

        if (count == -1) { perror("child read"); close(sockets[1]); _exit(1); }
        request[count] = '\0';
        printf("Child received: %s\n", request);

        const char reply[] = "Response from child";
        if (write_all(sockets[1], reply, sizeof(reply)) == -1) {
            perror("child write");
            close(sockets[1]);
            _exit(1);
        }

        if (close(sockets[1]) == -1) { perror("child close"); _exit(1); }
        _exit(0);
    }

    close(sockets[1]);
    const char request[] = "Request from parent";
    if (write_all(sockets[0], request, sizeof(request)) == -1) {
        perror("parent write");
        goto cleanup;
    }

    char response[BUFFER_SIZE];
    ssize_t count;
    do {
        count = read(sockets[0], response, sizeof(response) - 1);
    } while (count == -1 && errno == EINTR);

    if (count == -1) { perror("parent read"); goto cleanup; }
    response[count] = '\0';
    printf("Parent received: %s\n", response);

    int child_status;
    pid_t waited;
    do {
        waited = waitpid(child_pid, &child_status, 0);
    } while (waited == -1 && errno == EINTR);

    if (waited == -1) { perror("waitpid"); goto cleanup; }
    if (!WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0) {
        fprintf(stderr, "Child failed\n");
        goto cleanup;
    }

    status = EXIT_SUCCESS;

cleanup:
    if (close(sockets[0]) == -1) perror("close(socket)");
    return status;
}

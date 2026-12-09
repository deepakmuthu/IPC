#include <unistd.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "common.h"

int main(void)
{
    int pipe_fd[2] = {-1, -1};
    pid_t child_pid;
    int status = EXIT_FAILURE;

    if (pipe(pipe_fd) == -1) { perror("pipe"); return EXIT_FAILURE; }

    child_pid = fork();
    if (child_pid == -1) {
        perror("fork");
        close(pipe_fd[0]);
        close(pipe_fd[1]);
        return EXIT_FAILURE;
    }

    if (child_pid == 0) {
        /* Child is the reader: close its unused write end. */
        if (close(pipe_fd[1]) == -1) { perror("child close(write end)"); _exit(1); }

        char buffer[128];
        ssize_t count;
        do {
            count = read(pipe_fd[0], buffer, sizeof(buffer) - 1);
        } while (count == -1 && errno == EINTR);

        if (count == -1) {
            perror("child read");
            close(pipe_fd[0]);
            _exit(1);
        }

        buffer[count] = '\0';
        printf("Child received: %s\n", buffer);

        if (close(pipe_fd[0]) == -1) { perror("child close(read end)"); _exit(1); }
        _exit(0);
    }

    /* Parent is the writer: close its unused read end. */
    if (close(pipe_fd[0]) == -1) { perror("parent close(read end)"); goto cleanup; }
    pipe_fd[0] = -1;

    const char message[] = "Message through anonymous pipe";
    if (write_all(pipe_fd[1], message, sizeof(message)) == -1) {
        perror("parent write");
        goto cleanup;
    }

    if (close(pipe_fd[1]) == -1) { perror("parent close(write end)"); goto cleanup; }
    pipe_fd[1] = -1;

    int child_status;
    pid_t waited;
    do {
        waited = waitpid(child_pid, &child_status, 0);
    } while (waited == -1 && errno == EINTR);

    if (waited == -1) { perror("waitpid"); goto cleanup; }
    if (!WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0) {
        fprintf(stderr, "Child process did not exit successfully\n");
        goto cleanup;
    }

    status = EXIT_SUCCESS;

cleanup:
    if (pipe_fd[0] != -1) close(pipe_fd[0]);
    if (pipe_fd[1] != -1) close(pipe_fd[1]);
    return status;
}

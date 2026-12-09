#define _POSIX_C_SOURCE 200809L
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define FIFO_PATH "/tmp/demo_fifo_v2"
#define BUFFER_SIZE 256

int main(int argc, char *argv[])
{
    int fifo_fd = -1;
    int status = EXIT_FAILURE;

    if (argc != 2 || (strcmp(argv[1], "read") != 0 && strcmp(argv[1], "write") != 0)) {
        fprintf(stderr, "Usage: %s read|write\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (mkfifo(FIFO_PATH, 0660) == -1 && errno != EEXIST) {
        perror("mkfifo");
        return EXIT_FAILURE;
    }

    /* Verify an existing path is actually a FIFO, not an unrelated file. */
    struct stat info;
    if (lstat(FIFO_PATH, &info) == -1) {
        perror("lstat");
        goto cleanup;
    }
    if (!S_ISFIFO(info.st_mode)) {
        fprintf(stderr, "%s exists but is not a FIFO\n", FIFO_PATH);
        goto cleanup;
    }

    if (strcmp(argv[1], "write") == 0) {
        fifo_fd = open(FIFO_PATH, O_WRONLY);
        if (fifo_fd == -1) { perror("open(FIFO writer)"); goto cleanup; }

        const char message[] = "Hello through named FIFO";
        if (write(fifo_fd, message, sizeof(message)) == -1) {
            perror("write(FIFO)");
            goto cleanup;
        }
        puts("Writer sent a message");
    } else {
        fifo_fd = open(FIFO_PATH, O_RDONLY);
        if (fifo_fd == -1) { perror("open(FIFO reader)"); goto cleanup; }

        char buffer[BUFFER_SIZE];
        ssize_t count;
        do {
            count = read(fifo_fd, buffer, sizeof(buffer) - 1);
        } while (count == -1 && errno == EINTR);

        if (count == -1) { perror("read(FIFO)"); goto cleanup; }
        buffer[count] = '\0';
        printf("FIFO received: %s\n", buffer);
    }

    status = EXIT_SUCCESS;

cleanup:
    if (fifo_fd != -1 && close(fifo_fd) == -1)
        perror("close(FIFO)");
    return status;
}

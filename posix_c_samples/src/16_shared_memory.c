#define _POSIX_C_SOURCE 200809L
#include <sys/mman.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define SHM_NAME "/demo_posix_shm_v2"
#define SHM_SIZE 4096

int main(void)
{
    int shm_fd = -1;
    void *mapping = MAP_FAILED;
    int status = EXIT_FAILURE;
    int created = 0;

    /* O_EXCL ensures this run owns the object it will unlink. */
    shm_fd = shm_open(SHM_NAME, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (shm_fd == -1 && errno == EEXIST) {
        if (shm_unlink(SHM_NAME) == -1) { perror("shm_unlink(stale)"); goto cleanup; }
        shm_fd = shm_open(SHM_NAME, O_CREAT | O_EXCL | O_RDWR, 0600);
    }
    if (shm_fd == -1) { perror("shm_open"); goto cleanup; }
    created = 1;

    if (ftruncate(shm_fd, SHM_SIZE) == -1) {
        perror("ftruncate");
        goto cleanup;
    }

    mapping = mmap(NULL, SHM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (mapping == MAP_FAILED) {
        perror("mmap");
        goto cleanup;
    }

    if (close(shm_fd) == -1) {
        perror("close(shm fd)");
        shm_fd = -1;
        goto cleanup;
    }
    shm_fd = -1;

    memset(mapping, 0, SHM_SIZE);

    pid_t child_pid = fork();
    if (child_pid == -1) {
        perror("fork");
        goto cleanup;
    }

    if (child_pid == 0) {
        const char child_message[] = "Data written by child process";
        memcpy(mapping, child_message, sizeof(child_message));
        _exit(0);
    }

    int child_status;
    pid_t waited;
    do {
        waited = waitpid(child_pid, &child_status, 0);
    } while (waited == -1 && errno == EINTR);

    if (waited == -1) { perror("waitpid"); goto cleanup; }
    if (!WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0) {
        fprintf(stderr, "Child process failed\n");
        goto cleanup;
    }

    printf("Parent reads shared memory: %s\n", (char *)mapping);
    status = EXIT_SUCCESS;

cleanup:
    if (mapping != MAP_FAILED && munmap(mapping, SHM_SIZE) == -1)
        perror("munmap");
    if (shm_fd != -1 && close(shm_fd) == -1)
        perror("close(shm fd)");
    if (created && shm_unlink(SHM_NAME) == -1 && errno != ENOENT)
        perror("shm_unlink");
    return status;
}

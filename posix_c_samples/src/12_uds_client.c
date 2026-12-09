#include <sys/socket.h>
#include <sys/un.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "common.h"

#define SOCKET_PATH "/tmp/demo_uds_v2.sock"
#define BUFFER_SIZE 256

int main(void)
{
    int socket_fd = -1;
    int status = EXIT_FAILURE;
    struct sockaddr_un address;

    socket_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (socket_fd == -1) { perror("socket"); goto cleanup; }

    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    if (snprintf(address.sun_path, sizeof(address.sun_path), "%s", SOCKET_PATH)
        >= (int)sizeof(address.sun_path)) {
        fprintf(stderr, "Socket path is too long\n");
        goto cleanup;
    }

    if (connect(socket_fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("connect");
        goto cleanup;
    }

    const char request[] = "Hello local UDS server";
    if (send_all(socket_fd, request, sizeof(request)) == -1) {
        perror("send");
        goto cleanup;
    }

    char response[BUFFER_SIZE];
    ssize_t received;
    do {
        received = recv(socket_fd, response, sizeof(response) - 1, 0);
    } while (received == -1 && errno == EINTR);

    if (received == -1) { perror("recv"); goto cleanup; }
    if (received == 0) {
        puts("Server closed connection");
    } else {
        response[received] = '\0';
        printf("UDS server reply: %s\n", response);
    }

    status = EXIT_SUCCESS;

cleanup:
    if (socket_fd != -1 && close(socket_fd) == -1) perror("close");
    return status;
}

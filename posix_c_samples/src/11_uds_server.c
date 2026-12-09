#include <sys/socket.h>
#include <sys/un.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include "common.h"

#define SOCKET_PATH "/tmp/demo_uds_v2.sock"
#define BUFFER_SIZE 256

int main(void)
{
    int server_fd = -1, client_fd = -1;
    int status = EXIT_FAILURE;
    struct sockaddr_un address;

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1) { perror("socket"); goto cleanup; }

    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    if (snprintf(address.sun_path, sizeof(address.sun_path), "%s", SOCKET_PATH)
        >= (int)sizeof(address.sun_path)) {
        fprintf(stderr, "Socket path is too long\n");
        goto cleanup;
    }

    if (unlink(SOCKET_PATH) == -1 && errno != ENOENT) {
        perror("unlink(stale socket)");
        goto cleanup;
    }

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind");
        goto cleanup;
    }

    if (listen(server_fd, 5) == -1) { perror("listen"); goto cleanup; }

    puts("UDS server waiting for a client...");
    do {
        client_fd = accept(server_fd, NULL, NULL);
    } while (client_fd == -1 && errno == EINTR);
    if (client_fd == -1) { perror("accept"); goto cleanup; }

    char buffer[BUFFER_SIZE];
    ssize_t received;
    do {
        received = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    } while (received == -1 && errno == EINTR);

    if (received == -1) { perror("recv"); goto cleanup; }
    if (received > 0) {
        buffer[received] = '\0';
        printf("UDS client says: %s\n", buffer);
        const char response[] = "Reply from UDS server";
        if (send_all(client_fd, response, sizeof(response)) == -1) {
            perror("send");
            goto cleanup;
        }
    } else {
        puts("Client closed connection");
    }

    status = EXIT_SUCCESS;

cleanup:
    if (client_fd != -1 && close(client_fd) == -1) perror("close(client)");
    if (server_fd != -1 && close(server_fd) == -1) perror("close(server)");
    if (unlink(SOCKET_PATH) == -1 && errno != ENOENT) perror("unlink(socket)");
    return status;
}

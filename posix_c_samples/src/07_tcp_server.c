#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "common.h"

#define SERVER_PORT 5050
#define BUFFER_SIZE 256

int main(void)
{
    int server_fd = -1;
    int client_fd = -1;
    int status = EXIT_FAILURE;
    int reuse_address = 1;
    struct sockaddr_in server_address;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) { perror("socket"); goto cleanup; }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
                   &reuse_address, sizeof(reuse_address)) == -1) {
        perror("setsockopt(SO_REUSEADDR)");
        goto cleanup;
    }

    memset(&server_address, 0, sizeof(server_address));
    server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = htonl(INADDR_ANY);
    server_address.sin_port = htons(SERVER_PORT);

    if (bind(server_fd, (struct sockaddr *)&server_address, sizeof(server_address)) == -1) {
        perror("bind");
        goto cleanup;
    }

    if (listen(server_fd, 5) == -1) { perror("listen"); goto cleanup; }

    printf("TCP server listening on port %d\n", SERVER_PORT);

    do {
        client_fd = accept(server_fd, NULL, NULL);
    } while (client_fd == -1 && errno == EINTR);

    if (client_fd == -1) { perror("accept"); goto cleanup; }

    char buffer[BUFFER_SIZE];
    ssize_t received;
    do {
        received = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    } while (received == -1 && errno == EINTR);

    if (received == -1) {
        perror("recv");
        goto cleanup;
    }
    if (received == 0) {
        puts("Client closed connection without sending data");
    } else {
        buffer[received] = '\0';
        printf("Client says: %s\n", buffer);

        const char reply[] = "Hello TCP client";
        if (send_all(client_fd, reply, sizeof(reply)) == -1) {
            perror("send");
            goto cleanup;
        }
    }

    status = EXIT_SUCCESS;

cleanup:
    if (client_fd != -1 && close(client_fd) == -1)
        perror("close(client)");
    if (server_fd != -1 && close(server_fd) == -1)
        perror("close(server)");
    return status;
}

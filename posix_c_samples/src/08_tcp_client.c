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
    int socket_fd = -1;
    int status = EXIT_FAILURE;
    struct sockaddr_in server_address;

    socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd == -1) { perror("socket"); goto cleanup; }

    memset(&server_address, 0, sizeof(server_address));
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(SERVER_PORT);

    int conversion = inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr);
    if (conversion == 0) {
        fprintf(stderr, "inet_pton: invalid IPv4 address\n");
        goto cleanup;
    }
    if (conversion == -1) { perror("inet_pton"); goto cleanup; }

    if (connect(socket_fd, (struct sockaddr *)&server_address, sizeof(server_address)) == -1) {
        perror("connect");
        goto cleanup;
    }

    const char request[] = "Hello TCP server";
    if (send_all(socket_fd, request, sizeof(request)) == -1) {
        perror("send");
        goto cleanup;
    }

    char reply[BUFFER_SIZE];
    ssize_t received;
    do {
        received = recv(socket_fd, reply, sizeof(reply) - 1, 0);
    } while (received == -1 && errno == EINTR);

    if (received == -1) { perror("recv"); goto cleanup; }
    if (received == 0) {
        puts("Server closed the connection");
    } else {
        reply[received] = '\0';
        printf("Server reply: %s\n", reply);
    }

    status = EXIT_SUCCESS;

cleanup:
    if (socket_fd != -1 && close(socket_fd) == -1)
        perror("close");
    return status;
}

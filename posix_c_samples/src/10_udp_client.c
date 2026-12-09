#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SERVER_PORT 5051
#define BUFFER_SIZE 256

int main(void)
{
    int socket_fd = -1;
    int status = EXIT_FAILURE;
    struct sockaddr_in server_address;

    socket_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_fd == -1) { perror("socket"); goto cleanup; }

    memset(&server_address, 0, sizeof(server_address));
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(SERVER_PORT);

    int conversion = inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr);
    if (conversion != 1) {
        if (conversion == 0) fprintf(stderr, "inet_pton: invalid IPv4 address\n");
        else perror("inet_pton");
        goto cleanup;
    }

    const char request[] = "Hello UDP server";
    ssize_t sent;
    do {
        sent = sendto(socket_fd, request, sizeof(request), 0,
                      (struct sockaddr *)&server_address, sizeof(server_address));
    } while (sent == -1 && errno == EINTR);

    if (sent == -1) { perror("sendto"); goto cleanup; }
    if ((size_t)sent != sizeof(request)) {
        fprintf(stderr, "sendto: unexpected partial datagram send\n");
        goto cleanup;
    }

    char reply[BUFFER_SIZE];
    socklen_t address_length = sizeof(server_address);
    ssize_t received;
    do {
        received = recvfrom(socket_fd, reply, sizeof(reply) - 1, 0,
                            (struct sockaddr *)&server_address, &address_length);
    } while (received == -1 && errno == EINTR);

    if (received == -1) { perror("recvfrom"); goto cleanup; }

    reply[received] = '\0';
    printf("UDP server reply: %s\n", reply);
    status = EXIT_SUCCESS;

cleanup:
    if (socket_fd != -1 && close(socket_fd) == -1)
        perror("close");
    return status;
}

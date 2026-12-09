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
    struct sockaddr_in local_address, client_address;

    socket_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_fd == -1) { perror("socket"); goto cleanup; }

    memset(&local_address, 0, sizeof(local_address));
    local_address.sin_family = AF_INET;
    local_address.sin_addr.s_addr = htonl(INADDR_ANY);
    local_address.sin_port = htons(SERVER_PORT);

    if (bind(socket_fd, (struct sockaddr *)&local_address, sizeof(local_address)) == -1) {
        perror("bind");
        goto cleanup;
    }

    char buffer[BUFFER_SIZE];
    socklen_t client_length = sizeof(client_address);
    ssize_t received;
    do {
        received = recvfrom(socket_fd, buffer, sizeof(buffer) - 1, 0,
                            (struct sockaddr *)&client_address, &client_length);
    } while (received == -1 && errno == EINTR);

    if (received == -1) { perror("recvfrom"); goto cleanup; }

    buffer[received] = '\0';
    printf("UDP client sent: %s\n", buffer);

    const char reply[] = "Hello UDP client";
    ssize_t sent;
    do {
        sent = sendto(socket_fd, reply, sizeof(reply), 0,
                      (struct sockaddr *)&client_address, client_length);
    } while (sent == -1 && errno == EINTR);

    if (sent == -1) { perror("sendto"); goto cleanup; }
    if ((size_t)sent != sizeof(reply)) {
        fprintf(stderr, "sendto: unexpected partial datagram send\n");
        goto cleanup;
    }

    status = EXIT_SUCCESS;

cleanup:
    if (socket_fd != -1 && close(socket_fd) == -1)
        perror("close");
    return status;
}

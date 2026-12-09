#ifndef COMMON_H
#define COMMON_H

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>

/* pthread APIs return an error number directly; they do not return -1. */
static inline int report_pthread_error(int rc, const char *api)
{
    if (rc == 0) return 0;
    fprintf(stderr, "%s: %s\n", api, strerror(rc));
    return -1;
}

/* Retry interrupted read/write operations where retry is appropriate. */
static inline ssize_t read_retry(int fd, void *buf, size_t count)
{
    ssize_t rc;
    do { rc = read(fd, buf, count); } while (rc == -1 && errno == EINTR);
    return rc;
}

static inline ssize_t write_retry(int fd, const void *buf, size_t count)
{
    ssize_t rc;
    do { rc = write(fd, buf, count); } while (rc == -1 && errno == EINTR);
    return rc;
}

/* Complete a stream write; a successful write may transfer fewer bytes. */
static inline int write_all(int fd, const void *buffer, size_t length)
{
    const char *p = buffer;
    size_t sent = 0;

    while (sent < length) {
        ssize_t n = write(fd, p + sent, length - sent);
        if (n == -1 && errno == EINTR) continue;
        if (n == -1) return -1;
        if (n == 0) { errno = EIO; return -1; }
        sent += (size_t)n;
    }
    return 0;
}

/* Complete a stream send; MSG_NOSIGNAL avoids process termination on EPIPE. */
static inline int send_all(int fd, const void *buffer, size_t length)
{
    const char *p = buffer;
    size_t sent = 0;

    while (sent < length) {
        ssize_t n = send(fd, p + sent, length - sent, MSG_NOSIGNAL);
        if (n == -1 && errno == EINTR) continue;
        if (n == -1) return -1;
        if (n == 0) { errno = EIO; return -1; }
        sent += (size_t)n;
    }
    return 0;
}

#endif

#define _GNU_SOURCE
#include <sys/socket.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef SO_DETACH_REUSEPORT_BPF
#define SO_DETACH_REUSEPORT_BPF 68      /* Linux 5.3+ */
#endif

int main(int argc, char **argv)
{
    // usage: ./detach <pid> <fd of any one of the sockets>
    if (argc != 3) {
        fprintf(stderr, "usage: %s <pid> <fd>\n", argv[0]);
        return 1;
    }

    int pidfd = syscall(SYS_pidfd_open, atoi(argv[1]), 0);
    if (pidfd < 0) { perror("pidfd_open"); return 1; }

    int sock = syscall(SYS_pidfd_getfd, pidfd, atoi(argv[2]), 0);
    if (sock < 0) { perror("pidfd_getfd"); return 1; }

    int unused = 0;
    if (setsockopt(sock, SOL_SOCKET, SO_DETACH_REUSEPORT_BPF,
                   &unused, sizeof(unused))) {
        perror("detach");
        return 1;
    }
    printf("detached\n");
    return 0;
}


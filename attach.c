#define _GNU_SOURCE
#include <bpf/bpf.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef SO_ATTACH_REUSEPORT_EBPF
#define SO_ATTACH_REUSEPORT_EBPF 52
#endif

int main(int argc, char **argv)
{
    // usage: ./attach <pid> <fd of any one of the sockets>
    int pid = atoi(argv[1]);
    int remote_fd = atoi(argv[2]);

    int prog_fd = bpf_obj_get("/sys/fs/bpf/slot0");
    int pidfd   = syscall(SYS_pidfd_open, pid, 0);
    int sock    = syscall(SYS_pidfd_getfd, pidfd, remote_fd, 0);

    if (setsockopt(sock, SOL_SOCKET, SO_ATTACH_REUSEPORT_EBPF,
                   &prog_fd, sizeof(prog_fd)))
        perror("attach");
    else
        printf("attached\n");
    return 0;
}


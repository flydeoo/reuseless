#define _GNU_SOURCE
#include <bpf/bpf.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    // usage: ./feed_sockets_map <pid> <fd0> <fd1> <fd2>
    int pid = atoi(argv[1]);

    int map_fd = bpf_obj_get("/sys/fs/bpf/sockets");   // 1. open the pinned map
    int pidfd  = syscall(SYS_pidfd_open, pid, 0);      // 2. handle to the app

    for (int slot = 0; slot < argc - 2; slot++) {
        int remote_fd = atoi(argv[slot + 2]);

        // 3. copy the app's socket fd into this process
        int sock = syscall(SYS_pidfd_getfd, pidfd, remote_fd, 0);
        if (sock < 0) {
            perror("pidfd_getfd");
            continue;
        }

        // 4. put it into the map
        unsigned int key = slot;
        unsigned long long val = sock;   // 8 bytes, upper half zero
        if (bpf_map_update_elem(map_fd, &key, &val, BPF_ANY))
            perror("update");

        close(sock);
    }
    return 0;
}


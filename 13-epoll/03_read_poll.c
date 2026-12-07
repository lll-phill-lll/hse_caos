#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <pipe1> <pipe2>\n", argv[0]);
        return 1;
    }

    int fd1 = open(argv[1], O_RDONLY);
    int fd2 = open(argv[2], O_RDONLY);

    struct pollfd fds[2] = {
        { .fd = fd1, .events = POLLIN },
        { .fd = fd2, .events = POLLIN }
    };

    char buf[1024];

    while (fds[0].fd != -1 || fds[1].fd != -1) {
        poll(fds, 2, -1);

        if (fds[0].revents & (POLLIN | POLLHUP)) {
            ssize_t n = read(fds[0].fd, buf, sizeof(buf));

            if (n > 0) {
                printf("[PIPE1]: %.*s", (int)n, buf);
            } else if (n == 0) {
                close(fds[0].fd);
                fds[0].fd = -1;
            }
        }

        if (fds[1].revents & (POLLIN | POLLHUP)) {
            ssize_t n = read(fds[1].fd, buf, sizeof(buf));

            if (n > 0) {
                printf("[PIPE2]: %.*s", (int)n, buf);
            } else if (n == 0) {
                close(fds[1].fd);
                fds[1].fd = -1;
            }
        }
    }

    return 0;
}

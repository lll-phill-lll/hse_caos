#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/epoll.h>

void set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <pipe1> <pipe2>\n", argv[0]);
        return 1;
    }

    int fd1 = open(argv[1], O_RDONLY);
    int fd2 = open(argv[2], O_RDONLY);

    set_nonblocking(fd1);
    set_nonblocking(fd2);

    int epfd = epoll_create1(0);

    struct epoll_event ev1 = {
        .events = EPOLLIN | EPOLLET,
        .data.fd = fd1
    };

    struct epoll_event ev2 = {
        .events = EPOLLIN | EPOLLET,
        .data.fd = fd2
    };

    epoll_ctl(epfd, EPOLL_CTL_ADD, fd1, &ev1);
    epoll_ctl(epfd, EPOLL_CTL_ADD, fd2, &ev2);

    struct epoll_event events[2];
    char buf[1024];

    while (fd1 != -1 || fd2 != -1) {
        int count = epoll_wait(epfd, events, 2, -1);

        for (int i = 0; i < count; ++i) {
            int fd = events[i].data.fd;

            while (1) {
                ssize_t n = read(fd, buf, sizeof(buf));

                if (n > 0) {
                    printf("[PIPE%d]: %.*s",
                           fd == fd1 ? 1 : 2, (int)n, buf);
                } else if (n == 0) {
                    epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
                    close(fd);

                    if (fd == fd1)
                        fd1 = -1;
                    else
                        fd2 = -1;

                    break;
                } else if (errno == EAGAIN) {
                    break;
                } else {
                    perror("read");
                    return 1;
                }
            }
        }
    }

    close(epfd);
    return 0;
}

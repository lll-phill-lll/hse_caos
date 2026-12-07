#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/timerfd.h>
#include <netinet/in.h>
#include <unistd.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>

#define MAX_EVENTS 10
#define PORT 33333

int clients = 0;
size_t bytes = 0;

int create_and_bind_socket() {
    int fd = socket(AF_INET, SOCK_STREAM, 0);

    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = INADDR_ANY,
        .sin_port = htons(PORT)
    };

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        exit(1);
    }

    listen(fd, 128);

    return fd;
}

void set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

void add_fd(int epfd, int fd) {
    struct epoll_event event = {
        .events = EPOLLIN | EPOLLET,
        .data.fd = fd
    };

    epoll_ctl(epfd, EPOLL_CTL_ADD, fd, &event);
}

int create_timer(int seconds) {
    int fd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK);

    struct itimerspec ts = {
        .it_value.tv_sec = seconds,
        .it_interval.tv_sec = seconds
    };

    timerfd_settime(fd, 0, &ts, NULL);

    return fd;
}

void handle_accept(int epfd, int server_fd) {
    while (1) {
        int afd = accept(server_fd, NULL, NULL);

        if (afd == -1) {
            if (errno == EINTR)
                continue;
            break;
        }

        set_nonblocking(afd);
        add_fd(epfd, afd);

        ++clients;
        printf("Connected fd: %d\n", afd);
    }
}

void handle_client(int fd) {
    char buf[1024];

    while (1) {
        ssize_t n = read(fd, buf, sizeof(buf));

        if (n > 0) {
            bytes += n;

            printf("[MSG%d]: %.*s", fd, (int)n, buf);

            if (send(fd, buf, n, MSG_NOSIGNAL) == n)
                continue;

        } else if (n < 0) {
            if (errno == EAGAIN)
                return;
        }

        printf("Disconnected fd: %d\n", fd);

        close(fd);
        --clients;
        return;
    }
}

void handle_timer(int fd) {
    uint64_t ticks;

    if (read(fd, &ticks, sizeof(ticks)) == sizeof(ticks)) {
        printf("[LOG] Clients: %d, received: %zu bytes\n",
               clients, bytes);

        bytes = 0;
    }
}

int main() {
    int server_fd = create_and_bind_socket();
    set_nonblocking(server_fd);

    int timer_fd = create_timer(5);

    int epfd = epoll_create1(0);

    add_fd(epfd, server_fd);
    add_fd(epfd, timer_fd);

    struct epoll_event events[MAX_EVENTS];

    while (1) {
        int count = epoll_wait(epfd, events, MAX_EVENTS, -1);

        for (int i = 0; i < count; ++i) {
            int fd = events[i].data.fd;

            if (fd == server_fd) {
                handle_accept(epfd, fd);
            } else if (fd == timer_fd) {
                handle_timer(fd);
            } else {
                handle_client(fd);
            }
        }
    }
}


#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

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
        
    char buf[1024];

    while (fd1 != -1 || fd2 != -1) {
        if (fd1 != -1) {
            ssize_t n = read(fd1, buf, sizeof(buf));

            if (n > 0) {
                printf("[PIPE1]: %.*s", (int)n, buf);
            } else if (n == 0) {
                close(fd1);
                fd1 = -1;
            }
        }

        if (fd2 != -1) {
            ssize_t n = read(fd2, buf, sizeof(buf));

            if (n > 0) {
                printf("[PIPE2]: %.*s", (int)n, buf);
            } else if (n == 0) {
                close(fd2);
                fd2 = -1;
            }
        }
    }

    return 0;
}

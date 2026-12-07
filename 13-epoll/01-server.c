#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

void* serve(void *arg) {
    int afd = (int)(intptr_t)arg;

    write(afd, "go on\r\n", 7);

    char c;
    while (read(afd, &c, 1) == 1) {
        putchar(c);
        fflush(stdout);
        write(afd, &c, 1);
    }

    printf("client disconnected\n");
    close(afd);
    return NULL;
}

int main() {
    int fd = socket(AF_INET, SOCK_STREAM, 0);

    int val = 1;
    //setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val));
    //setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &val, sizeof(val));

    struct sockaddr_in sa;
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = INADDR_ANY;
    sa.sin_port = htons(55555);
    if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
        perror("bind");
        exit(1);
    }
    listen(fd, 128);

    while (1) {
        struct sockaddr_in ss;
        socklen_t sz = sizeof(ss);
        int afd = accept(fd, (void *)&ss, &sz);

        printf("client: %s, %d\n", inet_ntoa(ss.sin_addr), ntohs(ss.sin_port));

        pthread_t thread;
        pthread_create(&thread, NULL, serve, (void *)(intptr_t)afd);
        pthread_detach(thread);
    }
}

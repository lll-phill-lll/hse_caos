#include <stdio.h>
#include <time.h>
#include <unistd.h>

int main() {
    time_t start = time(NULL);

    sleep(5);

    time_t elapsed = time(NULL) - start;

    printf("Elapsed: %ld seconds\n", (long)elapsed);
}

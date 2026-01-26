#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <pthread.h>

struct args_struct {
    int fd;
};

void *read_buf(void *args) {
    struct args_struct *cur_args = (struct args_struct *)args;
    int fd = cur_args->fd;
    int flag = 1;
    while (flag == 1) {
        char c;
        if ((flag = read(fd, &c, 1)) == 1)
            fprintf(stdout, "%c", c);
    }
    return NULL;
}

int main() {
    int fd1 = open("alphabet.txt", O_RDONLY);
    struct args_struct args1 = { .fd = fd1 };
    pthread_t td;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_create(&td, &attr, read_buf, &args1);
    int fd2 = open("alphabet.txt", O_RDONLY);
    read_buf(&(struct args_struct){ .fd = fd2 });
    usleep(10000);
    close(fd1);
    close(fd2);
    pthread_attr_destroy(&attr);
    puts("");
    return 0;
}

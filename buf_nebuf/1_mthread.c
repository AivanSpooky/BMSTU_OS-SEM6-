#include <stdio.h>
#include <fcntl.h>
#include <pthread.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

struct args_struct {
    FILE* fs;
    char buf[20];
};

void *read_buf(void *args) {
    struct args_struct *cur_args = (struct args_struct *)args;
    FILE *fs = cur_args->fs;
    setvbuf(fs, cur_args->buf, _IOFBF, 20);
    int flag = 1;
    while (flag == 1) {
        char c;
        if ((flag = fscanf(fs, "%c", &c)) == 1)
            fprintf(stdout, "%c", c);
    }
    return NULL;
}

int main(void) {
    int fd = open("alphabet.txt", O_RDONLY);
    FILE *fs1 = fdopen(fd, "r");
    char buff1[20];
    setvbuf(fs1, buff1, _IOFBF, 20);
    struct args_struct args1 = { .fs = fs1 };
    memcpy(args1.buf, buff1, 20);
    pthread_t td;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_create(&td, &attr, read_buf, &args1);
    FILE *fs2 = fdopen(dup(fd), "r");
    char buff2[20];
    setvbuf(fs2, buff2, _IOFBF, 20);
    read_buf(&(struct args_struct){ .fs = fs2 });
    usleep(10000);
    fclose(fs1);
    fclose(fs2);
    pthread_attr_destroy(&attr);
    puts("");
    return 0;
}

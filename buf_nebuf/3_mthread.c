#include <stdio.h>
#include <sys/stat.h>
#include <pthread.h>
#include <unistd.h>

struct file_struct {
    FILE* fs;
    char start;
    char end;
};

void file_info(FILE *fs) {
    struct stat statbuf;
    stat("result.txt", &statbuf);
    printf("st_ino: %ld\n", statbuf.st_ino);
    printf("st_size: %ld\n", statbuf.st_size);
    printf("pos: %ld\n\n", ftell(fs));
}

void* write_odd(void* arg) {
    struct file_struct* f = (struct file_struct*)arg;
    for (char c = f->start; c <= f->end; c += 2)
        fprintf(f->fs, "%c", c);
    return NULL;
}

int main(void) {
    FILE *fs1 = fopen("result.txt", "w");
    FILE *fs2 = fopen("result.txt", "w");
    file_info(fs1);
    file_info(fs2);
    pthread_t td;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_create(&td, &attr, write_odd,
                  &(struct file_struct){fs1, 'a', 'z'});
    for (char c = 'b'; c <= 'z'; c += 2)
        fprintf(fs2, "%c", c);
    usleep(10000);
    file_info(fs1);
    fclose(fs1);
    file_info(fs2);
    fclose(fs2);
    pthread_attr_destroy(&attr);
    return 0;
}

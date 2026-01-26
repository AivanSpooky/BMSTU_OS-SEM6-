#include <bits/time.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <time.h>

#define MSGSIZE 256
#define WRITE_QUEUE 0
#define READ_QUEUE 1
#define ACTIVE_WRITER 2
#define ACTIVE_READERS 3
#define SHADOW_SEM 4
#define READERS_COUNT 3
#define WRITERS_COUNT 3
#define SLEEP_READ_MAX 2
#define SLEEP_WRITE_MAX 2
#define v 1
#define p -1
#define BUFFERSIZE 26
#define SERV_PORT 9877
struct arg
{
    int arg1, arg2;
};
int fl = 1;
char buf[BUFFERSIZE];

struct sembuf start_read[] = {
    {READ_QUEUE, v, 0},
    {WRITE_QUEUE, 0, 0},
    {ACTIVE_WRITER, 0, 0},
    {ACTIVE_READERS, v, 0},
    {READ_QUEUE, p, 0}
};
struct sembuf stop_read[] = {
    {ACTIVE_READERS, p, 0}
};
struct sembuf start_write[] = {
    {WRITE_QUEUE, v, 0},
    {SHADOW_SEM, v, 0},
    {ACTIVE_READERS, 0, 0},
    {ACTIVE_WRITER, v, 0},
    {WRITE_QUEUE, p, 0}
};
struct sembuf stop_write[] = {
    {SHADOW_SEM, p, 0},
    {ACTIVE_WRITER, p, 0}
};
typedef enum type {
    READ,
    WRITE
} type_t;
int semid;
clock_t start, end;
FILE *file;
long long elapsed_time = 0;
long long med = 0;
int counter = 0;
void reader(int semid, int connfd)
{
    int errorcode = 0;
    int e = 0;
    e = semop(semid, start_read, 5);
    if (e == -1)
    {
        if (errno == EINTR)
        {
            printf("Thread %ld caught interrupt on block\n", pthread_self());
            exit(EXIT_FAILURE);
        }
        perror("semop\n");
        exit(EXIT_FAILURE);
    }
    errorcode = 0;
    if (write(connfd, buf, BUFFERSIZE) < 0)
    {
        perror("write_reader");
        exit(EXIT_FAILURE);
    }
    e = semop(semid, stop_read, 1);
    if (e == -1)
    {
        perror("semop\n");
        exit(EXIT_FAILURE);
    }
}
void writer(int semid, int connfd)
{
    int index;
    int err = 0;
    int errorcode = 0;
    if (read(connfd, &index, sizeof(index)) < 0)
    {
        perror("read_handler");
        exit(EXIT_FAILURE);
    }
    err = semop(semid, start_write, 5);
    if (err == -1)
    {
        if (errno == EINTR)
        {
            printf("Thread %ld caught interrupt on block\n", pthread_self());
            exit(EXIT_FAILURE);
        }
        perror("semop\n");
        exit(EXIT_FAILURE);
    }
    if (index >= 0 && index < BUFFERSIZE)
    {
        if (buf[index] == ' ')
        {
            // errorcode = 1;
            buf[index] = 'a' + index;
        }
        else
        {
            buf[index] = ' ';
            // printf("Occupied buf[%d]\n", index);
        }
    }
    else
    {
        // errorcode = -1;
        index = 0;
    }
    if (write(connfd, &errorcode, sizeof(errorcode)) < 0)
    {
        perror("write_writer");
        exit(EXIT_FAILURE);
    }
    err = semop(semid, stop_write, 2);
    if (err == -1)
    {
        perror("semop\n");
        exit(EXIT_FAILURE);
    }
}
void sigint_handler(int signo)
{
    if (semctl(semid, 0, IPC_RMID) == -1)
    {
        perror("semctl");
    }
    exit(EXIT_SUCCESS);
}
void *process_request(void *_arg)
{
    struct arg a = *(struct arg *)_arg;
    free(_arg);
    int connfd = a.arg1;
    int semid = a.arg2;
    int n;
    enum type type;
    int arg;
    sleep(5);
    for (int i = 0; i < 2; i++)
    {
        if ((n = read(connfd, &type, sizeof(type))) != sizeof(type))
        {
            perror("read_handler");
            pthread_exit(NULL);
        }
        switch (type)
        {
            case READ:
                reader(semid, connfd);
                break;
            case WRITE:
                writer(semid, connfd);
                break;
            default:
                printf("Invalid request type %d\n", type);
                break;
        }
    }
    close(connfd);
    // clock_gettime(CLOCK_MONOTONIC, &end);
    // elapsed_time = (end.tv_sec - start.tv_sec) * 1000000 + (end.tv_nsec - start.tv_nsec) / 1000;
    end = clock();
    elapsed_time = end - start;
    med += elapsed_time;
    counter++;
    fprintf(file, "%lld\n", elapsed_time);
    // printf("%lld\n", med);
    pthread_exit(NULL);
}
int main(void)
{
    int listenfd, connfd;
    socklen_t clilen;
    struct sockaddr_in cliaddr, servaddr;
    pthread_t tid;
    pthread_attr_t attr;
    struct sembuf sem_op;
    semid = semget(IPC_PRIVATE, 5, IPC_CREAT | 0666);
    if (semid == -1)
    {
        perror("semget");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < BUFFERSIZE; i++)
    {
        buf[i] = 'a' + i;
    }
    if (semctl(semid, ACTIVE_READERS, SETVAL, 0) == -1)
    {
        perror("semctl");
        exit(EXIT_FAILURE);
    }
    if (semctl(semid, ACTIVE_WRITER, SETVAL, 0) == -1)
    {
        perror("semctl");
        exit(EXIT_FAILURE);
    }
    if (semctl(semid, WRITE_QUEUE, SETVAL, 0) == -1)
    {
        perror("semctl");
        exit(EXIT_FAILURE);
    }
    if (semctl(semid, READ_QUEUE, SETVAL, 0) == -1)
    {
        perror("semctl");
        exit(EXIT_FAILURE);
    }
    if (semctl(semid, SHADOW_SEM, SETVAL, 1) == -1)
    {
        perror("semctl");
        exit(EXIT_FAILURE);
    }
    signal(SIGINT, sigint_handler);
    if ((listenfd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
    {
        perror("socket");
        exit(EXIT_FAILURE);
    }
    bzero(&servaddr, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port = htons(SERV_PORT);
    if (bind(listenfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) == -1)
    {
        perror("bind");
        exit(EXIT_FAILURE);
    }
    if (listen(listenfd, 5) == -1)
    {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    file = fopen("time/thread_time.txt", "a");
    // while (1)
    for (int i = 0; i < 10000; i++)
    {
        // if (buf[BUFFERSIZE - 1] == ' ')
        // {
        //     printf("Buffer is full\n");
        //     break;    
        // }
        clilen = sizeof(cliaddr);
        // clock_gettime(CLOCK_MONOTONIC, &start);
        start = clock();
        if ((connfd = accept(listenfd, (struct sockaddr *)&cliaddr, &clilen)) == -1)
        {
            perror("accept");
            exit(EXIT_FAILURE);
        }
        struct arg *a = malloc(sizeof(struct arg));
        a->arg1 = connfd;
        a->arg2 = semid;
        pthread_attr_init(&attr);
        pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
        if (pthread_create(&tid, &attr, process_request, (void *) a) != 0)
        {
            perror("pthread_create");
            free(a);
            close(connfd);
            exit(EXIT_FAILURE);
        }
    }
    fclose(file);
    pthread_attr_destroy(&attr);
    return 0;
}

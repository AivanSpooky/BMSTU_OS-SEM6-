#include <bits/time.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/ipc.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/wait.h>
#include <sys/epoll.h>
#include <time.h>
#include <fcntl.h>

#define MAX_EVENTS 10
#define MSGSIZE 256
#define BUFFERSIZE 26
#define SERV_PORT 9877

FILE *file;
int counter = 0;
long long elapsed_time = 0;
long long med = 0;
clock_t start, end;

static char buf[BUFFERSIZE] = "abcdefghijklmnopqrstuvwxyz";

void reader(int connfd) {
    if (write(connfd, buf, BUFFERSIZE) < 0) {
        perror("write");
        exit(EXIT_FAILURE);
    }
}

void writer(int connfd) {
    int index;
    int err = 0;

    if (read(connfd, &index, sizeof(index)) < 0) {
        perror("read");
        exit(EXIT_FAILURE);
    }

    if (index >= 0 && index < BUFFERSIZE) {
        if (buf[index] == ' ') {
            buf[index] = 'a' + index;
        } else {
            buf[index] = ' ';
        }
    } else {
        index = 0;
    }

    if (write(connfd, &err, sizeof(err)) < 0) {
        perror("write");
        exit(EXIT_FAILURE);
    }
}

void sigint_handler(int signo) {
    exit(EXIT_SUCCESS);
}

void service(int connfd) {
    char action;

    for (int i = 0; i < 2; i++) {
        if (read(connfd, &action, sizeof(action)) != sizeof(action)) {
            exit(EXIT_SUCCESS);
        }

        switch (action) {
            case 'r':
                reader(connfd);
                break;
            case 'w':
                writer(connfd);
                break;
            default:
                printf("Invalid action %c\n", action);
                break;
        }
    }

    end = clock();
    elapsed_time = end - start;
    med += elapsed_time;
    counter++;
    fprintf(file, "%lld\n", elapsed_time);
}

int main(void) {
    int listenfd, connfd;
    struct sockaddr_in cliaddr, servaddr;
    socklen_t clilen;
    int epollfd, nfds;
    struct epoll_event ev, events[MAX_EVENTS];

    signal(SIGINT, sigint_handler);
    signal(SIGALRM, sigint_handler);

    if ((listenfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    bzero(&servaddr, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port = htons(SERV_PORT);

    int opt = 1;
    if (setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        perror("SO_REUSEADDR");
        close(listenfd);
        exit(EXIT_FAILURE);
    }

    if (bind(listenfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) == -1) {
        perror("bind");
        exit(EXIT_FAILURE);
    }

    if (listen(listenfd, 5) == -1) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    epollfd = epoll_create(10);
    if (epollfd == -1) {
        perror("epoll_create");
        exit(EXIT_FAILURE);
    }

    ev.events = EPOLLIN;
    ev.data.fd = listenfd;
    if (epoll_ctl(epollfd, EPOLL_CTL_ADD, listenfd, &ev) == -1) {
        perror("epoll_ctl: listenfd");
        exit(EXIT_FAILURE);
    }

    file = fopen("time/epoll_time.txt", "w");

    for (int i = 0; i < 10000; i++) {
        nfds = epoll_wait(epollfd, events, MAX_EVENTS, -1);
        if (nfds == -1) {
            perror("epoll_wait");
            exit(EXIT_FAILURE);
        }
        start = clock();
        for (int n = 0; n < nfds; ++n) {
            if (events[n].data.fd == listenfd) {
                clilen = sizeof(cliaddr);
                connfd = accept(listenfd, (struct sockaddr *)&cliaddr, &clilen);
                if (connfd == -1)
                    perror("accept");
                ev.events = EPOLLIN;
                ev.data.fd = connfd;

                if (epoll_ctl(epollfd, EPOLL_CTL_ADD, connfd, &ev) == -1) {
                    perror("epoll_ctl: connfd");
                    close(connfd);
                }
            } else {
                service(events[n].data.fd);
                close(events[n].data.fd);
            }
        }
    }

    fclose(file);
    close(listenfd);
    close(epollfd);
    return 0;
}

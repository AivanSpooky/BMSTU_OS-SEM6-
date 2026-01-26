#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
#include <sys/times.h>
#include "rw.h"

int clntsock;
char buffer[ARRAY_SIZE];

void sigint_handler(int signo) {
    close(clntsock);
    printf("Client terminated\n");
    exit(EXIT_SUCCESS);
}

int find_free_index(char *buf, int size) {
    for (int i = 0; i < size; i++)
        if (buf[i] != ARRAY_ELEMENT_OCCUPIED)
            return i;
    return -1;
}

int sock_create(void) {
    int clntsock;
    if ((clntsock = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("socket");
        exit(EXIT_FAILURE);
    }
    return clntsock;
}

void sock_connect(struct sockaddr_in *servaddr) {
    if (connect(clntsock, (struct sockaddr *)servaddr, sizeof(*servaddr)) == -1) {
        printf("Server is closed\n");
        exit(EXIT_FAILURE);
    }
}

int main(void) {
    struct sockaddr_in servaddr;
    int index;
    int errorcode = 0;
    clock_t start, end;
    int type;  // Теперь используем int, как в rw.h
    int cpid = getpid();  // PID клиента для отправки серверу

    signal(SIGINT, sigint_handler);
    bzero(&servaddr, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(PORT);  // Используем PORT из rw.h (9877)
    srand(time(NULL));

    while (1) {
        start = clock();
        clntsock = sock_create();
        sock_connect(&servaddr);

        // Отправка READ запроса
        type = READ;  // READ из rw.h
        int net_type = htonl(type);
        if (send(clntsock, &net_type, sizeof(net_type), 0) < 0) {
            perror("send_reader");
            close(clntsock);
            continue;
        }
        if (send(clntsock, &cpid, sizeof(cpid), 0) < 0) {
            perror("send_reader_cpid");
            close(clntsock);
            continue;
        }

        // Получение кода возврата
        int rc;
        int n = recv(clntsock, &rc, sizeof(rc), 0);
        if (n <= 0) {
            if (n < 0) perror("recv_reader_rc");
            else printf("Server closed connection\n");
            close(clntsock);
            continue;
        }
        rc = ntohl(rc);
        if (rc != OK) {
            printf("Read error: %d\n", rc);
            close(clntsock);
            continue;
        }

        // Получение буфера
        n = recv(clntsock, buffer, ARRAY_SIZE, 0);  // ARRAY_SIZE из rw.h
        if (n <= 0) {
            if (n < 0) perror("recv_reader_buffer");
            else printf("Server closed connection\n");
            close(clntsock);
            continue;
        }

        sleep(rand() % 3 + 1);
        index = find_free_index(buffer, ARRAY_SIZE);
        printf("received: [");
        for (int i = 0; i < index; i++) {
            printf("%c", ARRAY_ELEMENT_OCCUPIED);  // '*' из rw.h
        }
        for (int i = index; i < ARRAY_SIZE; i++) {
            printf("%c", buffer[i]);
        }
        printf("]\n");
        if (index == -1) {
            printf("No free index available\n");
            break;
        }

        // Отправка WRITE запроса
        type = WRITE;  // WRITE из rw.h
        net_type = htonl(type);
        printf("send to index %d\n", index);
        if (send(clntsock, &net_type, sizeof(net_type), 0) < 0) {
            perror("send_writer");
            close(clntsock);
            continue;
        }
        if (send(clntsock, &cpid, sizeof(cpid), 0) < 0) {
            perror("send_writer_cpid");
            close(clntsock);
            continue;
        }
        if (send(clntsock, &index, sizeof(index), 0) < 0) {
            perror("send_writer_index");
            close(clntsock);
            continue;
        }

        // Получение кода возврата
        n = recv(clntsock, &rc, sizeof(rc), 0);
        if (n <= 0) {
            if (n < 0) perror("recv_writer_rc");
            else printf("Server closed connection\n");
            close(clntsock);
            continue;
        }
        rc = ntohl(rc);
        if (rc == WRITE_OCCUPIED_ERROR) {
            printf("char on index %d is occupied\n", index);
        } else if (rc != OK) {
            printf("Write error: %d\n", rc);
            close(clntsock);
            continue;
        } else {
            char result;
            n = recv(clntsock, &result, sizeof(result), 0);
            if (n <= 0) {
                if (n < 0) perror("recv_writer_result");
                else printf("Server closed connection\n");
                close(clntsock);
                continue;
            }
            printf("element %d: %c\n", index, result);
        }

        close(clntsock);
        end = clock();
        printf("Time: %ld ticks\n", (long)(end - start));
        sleep(rand() % 3 + 1);
    }

    close(clntsock);
    return 0;
}

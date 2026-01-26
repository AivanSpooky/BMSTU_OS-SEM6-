#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <string.h>

#define FILE_SIZE 4096
#define TEST_STR "Hello, mmap test!\n"

int main() {
    // 1. Тест с обычным файлом (должно работать)
    printf("=== Testing mmap with regular file ===\n");
    int fd = open("test_file.txt", O_RDWR | O_CREAT, 0644);
    if (fd == -1) {
        perror("open file failed");
        exit(1);
    }

    if (ftruncate(fd, FILE_SIZE)) {
        perror("ftruncate failed");
        close(fd);
        exit(1);
    }

    // Пробуем mmap
    char *file_map = mmap(NULL, FILE_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (file_map == MAP_FAILED) {
        perror("mmap file failed");
    } else {
        printf("File mmap succeeded!\n");
        strcpy(file_map, TEST_STR);  // Записываем тестовые данные
        printf("File content: %s", file_map);
        munmap(file_map, FILE_SIZE);
    }
    close(fd);

    // 2. Тест с сокетом (должно не работать)
    printf("\n=== Testing mmap with socket ===\n");
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        perror("socket creation failed");
        exit(1);
    }

    // Пробуем mmap для сокета
    char *sock_map = mmap(NULL, FILE_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, sock, 0);
    if (sock_map == MAP_FAILED) {
        perror("mmap socket failed (expected)");  // Ожидаемая ошибка
    } else {
        printf("Socket mmap succeeded (unexpected)!\n");  // Этого не должно случиться
        munmap(sock_map, FILE_SIZE);
    }
    close(sock);

    return 0;
}

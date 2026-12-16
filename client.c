#include "bomb.h"

#include <sys/socket.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

int connect_to_server(const char *ip, int port) {
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) {
        perror("invalid ip");
        return -1;
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        perror("socket");
        return -1;
    }

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("connect");
        close(sock);
        return -1;
    }

    return sock;
}

// 0 -- прочитали до \n, -1 -- что-то не так
int safe_recv(int sock, char *buf, size_t capacity) {
    size_t readed = 0;

    while (readed < capacity) {
        char ch;

        ssize_t r = recv(sock, &ch, 1, 0);

        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) return -1;

        if (ch == '\n') {
            buf[readed] = '\0';
            return 0; 
        }

        buf[readed++] = ch;
    }

    return -1;
}

// 0 -- отправили все, -1 -- что-то не так
int safe_send(int sock, const char *buf, size_t size) {
    size_t written = 0;

    while (written < size) {
        ssize_t w = send(sock, buf + written, size - written, 0);

        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) return -1;

        written += w;
    }

    return 0;
}

// 0 -- игра продолжается, 1 -- игра завершена, -1 -- ошибка
int answer_to_server(int sock, const char *command) {
    const char *reply = command;
    size_t pairs = 1;

    if (strcmp(command, "SIZE") == 0) {
        puts("Введи размер поля и число палуб:");

    } else if (strcmp(command, "TURN") == 0) {
        puts("Введи строку и столбец для выстрела:");

    } else if (strncmp(command, "PLACE ", 6) == 0) { // зачем тут пробел
        size_t ship_size;
        if (sscanf(command + 6, "%zu %zu", &ship_size, &pairs) != 2) {
            return -1;
        }

        printf("Поле %zu на %zu. Введи %zu пар координат:\n", 
                ship_size, ship_size, pairs);
        reply = "PLACE";

    } else if (strcmp(command, "WIN") == 0) {
        puts("Ты победил!");
        return 1;
    
    } else if (strcmp(command, "LOSE") == 0) {
        puts("Твой корабль потоплен.");
        bomb_start(); 

        return 1;

    } else {
        return -1;
    }
    
    if (safe_send(sock, reply, strlen(reply)) < 0) return -1; 

    for (size_t i = 0; i < pairs; ++i) {
        size_t row, col;
        if (scanf("%zu %zu", &row, &col) != 2) return -1;

        char buf[128];
        size_t len = snprintf(buf, sizeof(buf), " %zu %zu", row, col);
        if (safe_send(sock, buf, len) < 0) return -1;
    }

    return safe_send(sock, "\n", 1);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        perror("invalid argc");
        return 1;
    }
    
    int port = atoi(argv[2]);
    if (port < 1 || port > 65535) {
        perror("invalid port");
        return 1;
    }

    int sock = connect_to_server(argv[1], port);
    if (sock == -1) {
        return 1;
    }
    
    char buf[32];

    int result;
    for (;;) {
        result = safe_recv(sock, buf, sizeof(buf));
        if (result != 0) break;

        result = answer_to_server(sock, buf);
        if (result != 0) break;
    }

    close(sock);
    return result < 0;
}

#include "server.h"
#include "field.h"

#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <sys/types.h>
#include <poll.h>
#include <netinet/in.h>

// ===== Commands =====

int ParseCommand(Server* server, const char *response) {
    char name[8];

    if (sscanf(response, "%7s", name) != 1) { // name - имя полученной команды
        return 0;
    }

    if (strcmp(name, "SIZE") == 0) {
        server->cmd.type = kSize;
        server->cmd.argv = 2;
    } 
    else if (strcmp(name, "PLACE") == 0) {
        server->cmd.type = kPlace;
        server->cmd.argv = 0;
    }
    else if (strcmp(name, "TURN") == 0) {
        server->cmd.type = kTurn;
        server->cmd.argv = 2;
    }
    else {
        return 0;
    }

    const char* args = response + strlen(name);
    if (server->cmd.type == kPlace) {
        size_t value;
        int got;

        while (sscanf(args, "%zu%n", &value, &got) == 1) { // собираем аргументы
            if (server->cmd.argv >= 2 * MAX_SHIP_SIZE) {
                return 0;
            }

            server->cmd.args[server->cmd.argv++] = value;
            args += got;
        }

        return server->cmd.argv > 0 && (server->cmd.argv % 2 == 0); // и координаты
    }

    for (size_t i = 0; i < server->cmd.argv; ++i) {
        int got = 0;

        if (sscanf(args, "%zu%n", &server->cmd.args[i], &got) != 1) {
            return 0;
        }

        args += got;
    }

    return 1;
}

// ===== Messages =====

void ClearScreen() {
    printf("\033[2J\033[H");
    fflush(stdout);
}

void SetMessage(Server* server, const char *text) {
    snprintf(server->message, MESSAGE_SIZE, "%s", text);
}

void SendMessage(int fd, const char *message, size_t len) {
    size_t pushed = 0;
    const char *ptr = message;

    while (pushed < len) {
        ssize_t sent = send(fd, ptr + pushed, len - pushed, 0);
        if (sent <= 0) {
            perror("sending message");
            exit(1);
        }
        pushed += (size_t)sent;
    }    
}

void GetMessage(int fd, char* buffer, size_t len) {
    size_t got = 0;

    while (got < len - 1) {
        ssize_t get = recv(fd, buffer + got, 1, 0);
        if (get <= 0) {
            perror("getting message");
            exit(1);
        }

        if (buffer[got++] == '\n') {
            buffer[got] = '\0';
            break;
        }
    }
}

// ===== Preprocessing =====

size_t PickPlayer() {
    return rand() % 2;
}

void InitServer(Server* server) {
    srand((unsigned int)time(NULL) ^ (unsigned int)getpid());

    server->server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server->server_fd < 0) { 
        perror("socket");
        exit(1);
    }

    int val = 1;
    setsockopt(server->server_fd, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val));

    struct sockaddr_in sa = {0};
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = INADDR_ANY;
    sa.sin_port = htons(PORT);

    if (bind(server->server_fd, (struct sockaddr*)&sa, sizeof(sa)) < 0) {
        perror("bind");
        close(server->server_fd);
        exit(1);
    }
    if (listen(server->server_fd, MAX_PLAYERS_COUNT) < 0) {
        perror("listen");
        close(server->server_fd);
        exit(1);
    }
}

void AcceptPlayers(Server* server) {
    int player_count = 0;

    printf("Ожидаем игроков...\n");

    while (player_count < MAX_PLAYERS_COUNT) {
        int client_fd = accept(server->server_fd, NULL, NULL);

        if (client_fd < 0) {
            perror("accept");
            exit(1);
        }

        server->players[player_count++] = client_fd;
        printf("Игрок %d подключился!\n", player_count);
    }
    printf("Оба игрока на месте.. да начнется резня...\n");

    for (size_t i = 0; i < MAX_PLAYERS_COUNT; ++i) {
        server->fds[i].fd = server->players[i];
        server->fds[i].events = POLLIN;
    }
}

// ===== Make game settings =====

void ChooseCaptain(Server* server) {
    printf("Выбираем капитана...\n");
    server->captain = PickPlayer();

    sleep(3); // момент истины...
    ClearScreen();
    printf("Капитаном стал %d-ый игрок!\n", server->captain + 1);
}

void ReceiveSizes(Server* server) {
    SetMessage(server, "SIZE\n");
    SendMessage(server->players[server->captain], server->message, strlen(server->message)); 

    int ret = poll(&server->fds[server->captain], 1, -1);
    if (ret < 0) {
        perror("poll");
        exit(1);
    }

    // получаем размеры поля, кораблей
    if (server->fds[server->captain].revents & POLLIN) {
        GetMessage(server->players[server->captain], server->buffer, sizeof(server->buffer));

        if (ParseCommand(server, server->buffer)) { // SIZE a b
            server->board_size = server->cmd.args[0]; // a
            server->ship_size = server->cmd.args[1]; // b 
        }
    }

    printf("Board size = %zu\tShip size = %zu\n", server->board_size, server->ship_size);
}

void PlaceShips(Server* server) {
    // генерим "PLACE x\n";
    char tmp[16];
    snprintf(tmp, sizeof(tmp), "PLACE %zu %zu\n", server->board_size, server->ship_size);

    // РАССТАВЛЯЕМ КОРАБЛИ
    SetMessage(server, tmp);
    for (size_t i = 0; i < MAX_PLAYERS_COUNT; ++i) {
        SendMessage(server->players[i], server->message, strlen(server->message));
    }

    size_t placed = 0;

    while (placed < MAX_PLAYERS_COUNT) {
        int ret = poll(server->fds, MAX_PLAYERS_COUNT, -1);
        if (ret < 0) {
            perror("poll");
            exit(1);
        }

        for (size_t i = 0; i < MAX_PLAYERS_COUNT; ++i) {
            if (server->fds[i].revents & POLLIN) {
                GetMessage(server->players[i], server->buffer, sizeof(server->buffer));

                if (ParseCommand(server, server->buffer)) { // получили PLACE x1 y1 x2 y2 ... x_{ship_size} y_{ship_size}
                    if (server->cmd.argv == 0 || server->cmd.argv % 2 == 1) {
                        printf("неправильное кол-во аргументов");
                        exit(1);
                    }

                    server->sea[i] = init_field(server->board_size, server->ship_size); // Field*
                    if (server->sea[i] == NULL) {
                        perror("init_field");
                        exit(1);
                    }

                    for (size_t j = 0; j < server->cmd.argv; j += 2) {
                        size_t x = server->cmd.args[j] - 1;
                        size_t y = server->cmd.args[j + 1] - 1;
                        
                        set_cell(server->sea[i], x, y);
                    }

                    if (!check_correct(server->sea[i])) {
                        printf("Игрок %zu некорректно расставил свой корабль!\n", i + 1);
                        exit(1);
                    }

                    server->fds[i].fd = -1;
                    ++placed;
                }
            }
        }
    }
}


// ===== Gameplay =====

void StartGame(Server* server) {
    // Да начнется игра...

    size_t current_player = server->captain;
    size_t health[MAX_PLAYERS_COUNT];
    for (size_t i = 0; i < MAX_PLAYERS_COUNT; ++i) health[i] = server->ship_size;

    // тут все еще целенькие, а теперь начинаем по очереди кидать TURN
    for (size_t i = 0; i < MAX_PLAYERS_COUNT; ++i) {
        server->fds[i].fd = server->players[i];
        server->fds[i].events = POLLIN;
    }

    SetMessage(server, "TURN\n");

    while (health[0] && health[1]) { // пока нет мертвых
        SendMessage(server->players[current_player], server->message, strlen(server->message));
     
        int ret = poll(&server->fds[current_player], 1, -1);
        if (ret < 0) {
            perror("poll");
            exit(1);
        }

        if (server->fds[current_player].revents & POLLIN) {
            GetMessage(server->players[current_player], server->buffer, sizeof(server->buffer));

            if (!ParseCommand(server, server->buffer) || server->cmd.type != kTurn) {
                printf("Игрок %zu прислал что-то некорректное", current_player);
                exit(1);
            }
            // нам прислали TURN x y, в 1-индексации

            size_t x = server->cmd.args[0] - 1;
            size_t y = server->cmd.args[1] - 1;

            char result = try_hit(server->sea[1 - current_player], x, y);
            if (result == HIT) {
                --health[1 - current_player];
                if (health[1 - current_player] == 0) { // fork-bomb moment
                    SetMessage(server, "LOSE\n");
                    
                    SendMessage(server->players[1 - current_player], server->message, strlen(server->message));

                    SetMessage(server, "WIN\n");

                    SendMessage(server->players[current_player], server->message, strlen(server->message));
                    
                    printf("Игрок %zu одержал победу!\n", 2 - current_player);
                    break;
                }
            } else { // мимо (или попал повторно в молоко)
                current_player = 1 - current_player; 
            }
        }
    }
}

// ===== Destroy =====

void DestroyServer(Server* server) {
    // окончание
    sleep(5);
    
    printf("That's end, John Kramer!.. \n");

    for (size_t i = 0; i < MAX_PLAYERS_COUNT; ++i) {
        destroy_field(server->sea[i]);
        close(server->players[i]);
    }
    close(server->server_fd);
}

// ===== Main =====

int main() {
    Server server = {0};

    InitServer(&server);
    AcceptPlayers(&server);

    ChooseCaptain(&server);
    ReceiveSizes(&server);
    PlaceShips(&server);

    StartGame(&server);

    DestroyServer(&server);
    return 0;
}
#pragma once

#include "field.h"

#include <stddef.h>
#include <poll.h>

#define MAX_PLAYERS_COUNT 2
#define PORT 4242
#define MESSAGE_SIZE 2027
#define MAX_SHIP_SIZE 128

// ===== struct Command =====

typedef enum {
    kSize,
    kPlace,
    kTurn
} CommandType;

typedef struct {
    CommandType type;

    size_t args[2 * MAX_SHIP_SIZE];
    size_t argv;
} Command;

// ===== struct Server =====

typedef struct {
    int server_fd;

    int players[MAX_PLAYERS_COUNT];
    struct pollfd fds[MAX_PLAYERS_COUNT];

    int captain;
    size_t board_size;
    size_t ship_size;

    char message[MESSAGE_SIZE];
    Field* sea[MAX_PLAYERS_COUNT];

    Command cmd;
    char buffer[1024]; // Сюда будем ловить сообщения игроков
} Server;


// ===== прочие функции =====

// возвращает 0 при выборе First Player, или же 1 при выборе Second Player, причем случайно.
size_t PickPlayer();

// Отправляем сообщение (arg[1])
// определенной длины (arg[2])
// выбранному игроку (arg[0])
void SendMessage(int, const char*, size_t);

// аналогично SendMessage, но тут получаем сообщение игрока
void GetMessage(int, char*, size_t);

// определяет содержимое переменной message
void SetMessage(Server*, const char*);

// для чистки содержимого на экране
void ClearScreen();

// парсинг ответа игрока
int ParseCommand(Server*, const char*);

// инициализация сервера, создание сокета, fds и тд
void InitServer(Server*);

// начинаем принимать двух игроков
void AcceptPlayers(Server*);

// выбираем из них главного - он первым ходит, выбирает размеры доски и корабля
void ChooseCaptain(Server*);

// выбор размеров
void ReceiveSizes(Server*);

// размещение кораблей
void PlaceShips(Server*);

// главная часть геймплея
void StartGame(Server*);

// подчищаем за собой сервер
void DestroyServer(Server*);

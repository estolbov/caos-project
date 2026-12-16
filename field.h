#pragma once

#include <stddef.h>

#define WATER        0
#define SHIP         1
#define HIT          2
#define MISS         3
#define ALREADY_SHOT 5

typedef struct {
    size_t size;
    size_t ship_size;
    char *arr;
} Field;

Field *init_field(size_t, size_t);

//освобождает все ресурсы, в том числе сам указатель, который передаем
void destroy_field(Field*);

// указатель на клетку
char *get_cell(Field*, size_t, size_t); 

// делает Field[row][col] = SHIP
void set_cell(Field*, size_t, size_t);

// стреляет в клетку
// 1) при попадании вернет HIT
// 2) при промахе вернет MISS
// 3) если в клетку уже был выстрел, то вернет ALREADY_SHOT
char try_hit(Field*, size_t, size_t);

// проверят, что корабль на поле стоит непрерывно
char check_correct(Field*); 


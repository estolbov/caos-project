#pragma once

#include <stddef.h>

#define WATER        0
#define SHIP         1
#define HIT          2
#define MISS         3
#define ALREADY_SHOT 5

struct field {
    size_t size;
    char *arr;
};

struct field *init_field(size_t size);

//освобождает все ресурсы, в том числе сам указатель, который передаем
void destroy_field(struct field *field);

// указатель на клетку
char *get_cell(struct field *field, size_t row, size_t col); 

// делает field[row][col] = SHIP
void set_cell(struct field *field, size_t row, size_t col);

// стреляет в клетку
// 1) при попадании вернет HIT
// 2) при промахе вернет MISS
// 3) если в клетку уже был выстрел, то вернет ALREADY_SHOT
char try_hit(struct field *field, size_t row, size_t col);

// проверят, что корабль на поле стоит непрерывно
char check_correct(struct field *field, size_t number_of_vertices); 


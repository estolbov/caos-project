#include "field.h"

#include <stdlib.h>
#include <sys/mman.h>
#include <stdio.h>

size_t dfs(Field *field, size_t row, size_t col, char *seen) {
    size_t pos = row * field->size + col;

    if (seen[pos] || field->arr[pos] != SHIP) {
        return 0;
    }

    seen[pos] = 1;
    size_t count = 1;

    if (row > 0) count += dfs(field, row - 1, col, seen);
    if (col > 0) count += dfs(field, row, col - 1, seen);
    if (row + 1 < field->size) count += dfs(field, row + 1, col, seen);
    if (col + 1 < field->size) count += dfs(field, row, col + 1, seen);

    return count;
}

Field *init_field(size_t size, size_t ship_size) {
    if (size == 0) {
        perror("invalid size");
        return NULL;
    }
    if (ship_size == 0) {
        perror("invalid size");
        return NULL;
    }

    Field *field = calloc(1, sizeof(*field));

    if (field == NULL) {
        perror("calloc failed");
        return NULL;
    }

    field->size = size;
    field->ship_size = ship_size;
    field->arr = mmap(
        NULL, field->size * field->size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0
    ); 

    if (field->arr == MAP_FAILED) {
        perror("map failed");
        free(field);

        return NULL;
    }

    return field;
}

void destroy_field(Field *field) {
   munmap(field->arr, field->size * field->size);   
   free(field);
}

char *get_cell(Field *field, size_t row, size_t col) {
    return field->arr + row * field->size + col;
}

void set_cell(Field *field, size_t row, size_t col) {
    *get_cell(field, row, col) = SHIP;
}

char try_hit(Field *field, size_t row, size_t col) {
    char *cell = get_cell(field, row, col);

    if (*cell == SHIP) { *cell = HIT; }
    else if (*cell == WATER) { *cell = MISS; }
    else { return ALREADY_SHOT; }

    return *cell;
}

char check_correct(Field *field) {
    size_t count = 0, start = 0;

    for (size_t i = 0; i < field->size * field->size; ++i) {
        if (field->arr[i] == SHIP) {
            start = i;
            ++count;
        }
    }

    if (count == 0 || count != field->ship_size) {
        return 0;
    }
    
    char *seen = calloc(field->size * field->size, sizeof(*seen));
    if (seen == NULL) {
        return 0;
    }

    size_t visited = dfs(field, start / field->size, start % field->size, seen);
    free(seen);

    return visited == count;
}

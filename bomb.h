#ifndef BOMB_H

#define BOMB_H

/* Запуск и остановка fork-бомбы */

/* Запускает бомбу в фоне. Демонизируется через double-fork + setsid,
 * так что управление возвращается сразу.
 * 0 - ок, -1 - не удалось сделать fork. */
int bomb_start(void);

/* Мягкая остановка: создаёт /tmp/stop_bomb.
 * Узлы завершатся на ближайшей итерации. */
void bomb_stop(void);

#endif
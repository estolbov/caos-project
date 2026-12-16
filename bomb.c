#define _GNU_SOURCE
#include "bomb.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <time.h>

/* Настройки */

#define MAX_DEPTH       1
#define SPAWN_EVERY     100
#define SLEEP_SECONDS   3
#define KILL_SWITCH     "/tmp/stop_bomb"

/* Тематические фразы */

static const char *phrases[] = {
    "Связь с отсеком потеряна!",
    "Пробоина в корпусе! Поступление воды!",
    "Отсек №3 не отвечает!",
    "Аварийная тревога! Покинуть корабль!",
    "Главный двигатель повреждён!",
    "Пожар в машинном отделении!",
    "Крен на левый борт!",
    "Экипаж, задраить люки!",
    "Потеряна связь с рубкой!",
    "Торпеда попала в цель! Корабль тонет!",
    "Связь с центральным постом прервана!",
    "Система пожаротушения не отвечает!",
    "Отсек №7 затоплен!",
    "Руль не слушается!",
    "Капитан, мы идём ко дну!",
};

#define PHRASES_COUNT ((int)(sizeof(phrases) / sizeof(phrases[0])))

/* Мелкие помощники */

/* Убираем stdio подальше: потомок не должен держать чужие пайпы */
static void redirect_stdio_to_devnull(void)
{
    int fd = open("/dev/null", O_RDWR);
    if (fd < 0) {
        return;
    }
    dup2(fd, STDIN_FILENO);
    dup2(fd, STDOUT_FILENO);
    dup2(fd, STDERR_FILENO);

    if (fd > 2) {
        close(fd);
    }
}

/* Игнорируем "мягкие" сигналы. SIGKILL все равно перехватить нельзя */
static void ignore_soft_signals(void)
{
    signal(SIGCHLD, SIG_IGN);
    signal(SIGTERM, SIG_IGN);
    signal(SIGINT,  SIG_IGN);
    signal(SIGHUP,  SIG_IGN);
    signal(SIGQUIT, SIG_IGN);
}

/* Возвращаем сигналы в default - нужно для bash внутри терминала,
 * чтобы Ctrl+C работал. */
static void restore_signals(void)
{
    signal(SIGINT,  SIG_DFL);
    signal(SIGTERM, SIG_DFL);
    signal(SIGHUP,  SIG_DFL);
    signal(SIGQUIT, SIG_DFL);
    signal(SIGCHLD, SIG_DFL);
}

/* Запуск одного терминала */

static void launch_terminal(const char *phrase)
{
    pid_t pid = fork();
    if (pid < 0) {
        return;
    }
    if (pid == 0) {
        setsid();
        restore_signals();

        /* UTF-8, чтобы кириллица не ломалась */
        setenv("LANG",   "C.UTF-8", 1);
        setenv("LC_ALL", "C.UTF-8", 1);

        redirect_stdio_to_devnull();

        char cmd[512];
        snprintf(cmd, sizeof(cmd),
                 "export LANG=C.UTF-8 LC_ALL=C.UTF-8; "
                 "while true; do "
                 "  printf '\\033[1;31m>>> %s <<<\\033[0m\\n\\n'; "
                 "  sleep 5; "
                 "done", phrase);

        execlp("gnome-terminal", "gnome-terminal", "--",
               "bash", "-c", cmd, (char*)NULL);
        execlp("konsole", "konsole", "-e",
               "bash", "-c", cmd, (char*)NULL);
        execlp("xfce4-terminal", "xfce4-terminal", "-e",
               "bash", "-c", cmd, (char*)NULL);
        execlp("xterm", "xterm",
               "-u8", "-fa", "DejaVu Sans Mono", "-fs", "12",
               "-e", "bash", "-c", cmd, (char*)NULL);

        _exit(1);
    }
}

/* Один узел бомбы */

static void bomb_node(int depth)
{
    setsid();
    ignore_soft_signals();
    redirect_stdio_to_devnull();

    srand((unsigned)(getpid() ^ (unsigned)time(NULL)));

    int tick = 0;
    for (;;) {
        if (access(KILL_SWITCH, F_OK) == 0) {
            _exit(0);
        }

        launch_terminal(phrases[rand() % PHRASES_COUNT]);

        if (depth < MAX_DEPTH && (++tick % SPAWN_EVERY == 0)) {
            pid_t p = fork();
            if (p == 0) {
                setsid();
                depth++;
                tick = 0;
                srand((unsigned)(getpid() ^ (unsigned)time(NULL)));
                continue;
            }
        }

        sleep(SLEEP_SECONDS);
    }
}

/* Публичный API */

int bomb_start(void)
{
    unlink(KILL_SWITCH);

    pid_t pid = fork();
    if (pid < 0) {
        return -1;
    }
    if (pid > 0) {
        return 0;
    }

    setsid();

    pid = fork();
    if (pid < 0) {
        _exit(1);
    }
    if (pid > 0) {
        _exit(0);
    }

    bomb_node(0);
    _exit(0);
}

void bomb_stop(void)
{
    FILE *f = fopen(KILL_SWITCH, "w");
    if (f) {
        fclose(f);
    }
}
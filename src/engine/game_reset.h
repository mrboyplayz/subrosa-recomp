#pragma once

typedef struct GameResetHooks {
    void (*stage)(const char *);
    void (*log)(const char *, ...);
    void (*check_bodies)(const unsigned *, unsigned, const char *);
} GameResetHooks;

void game_reset(GameResetHooks hooks); /* 0x140127910 */

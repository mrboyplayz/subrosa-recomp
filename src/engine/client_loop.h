#pragma once
#include "menu_launch.h"

typedef struct ClientLoopHooks {
    MenuAutostart autostart;
    MenuMode mode;
    MenuStage stage;
    void (*log)(const char *, ...);
} ClientLoopHooks;

void client_run(ClientLoopHooks hooks); /* 0x140096440 */

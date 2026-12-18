#ifndef SR_MENU_LAUNCH_H
#define SR_MENU_LAUNCH_H
#include <stdint.h>
typedef int (*MenuAutostart)(const char *);
typedef int (*MenuMode)(void);
typedef void (*MenuStage)(const char *);
void menu_main(MenuAutostart start, MenuMode mode, MenuStage stage);
int64_t menu_host(MenuAutostart start, MenuMode mode);
#endif

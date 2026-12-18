#ifndef SR_MENU_SERVERS_H
#define SR_MENU_SERVERS_H
#include <stdint.h>
typedef struct ServerRow {
    uint32_t major, minor, unknown;
    char name[32];
    uint32_t seed, ip, port, relay_ip, relay_port;
    uint32_t players, reserved, capacity, ping, mode, extra, password;
} ServerRow;
_Static_assert(sizeof(ServerRow) == 92, "server row stride");

void menu_servers(void);
int64_t menu_connect(void);
#endif

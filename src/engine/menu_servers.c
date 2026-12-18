#include "menu_servers.h"
#include "menu_screens.h"
#include "menu.h"
#include "net_bits.h"
#include "net_decode.h"
#include "frame.h"
#include <stdio.h>
#include <string.h>

extern unsigned SDL_GetTicks(void);
extern int dword_1402B231C, dword_1402B2658, dword_1402B26C8;
extern int64_t sub_140070200(unsigned char *, int64_t, unsigned);
extern int64_t sub_140050C80(unsigned *, unsigned *, unsigned);
extern void sub_140130350(int64_t, uint16_t, int64_t);
extern int64_t sub_14011C760(void);
extern int64_t sub_140095B00(void);

#define page SR_GLOBAL(int, 0x183EBFAA4ULL)
#define connection SR_GLOBAL(int, 0x16B15FF3CULL)
#define join_password (&SR_GLOBAL(char, 0x16B15FF40ULL))
#define server_count SR_GLOBAL(int, 0x16B15FF00ULL)
#define servers (&SR_GLOBAL(ServerRow, 0x16B0A7F00ULL))
#define last_request SR_GLOBAL(unsigned, 0x16B15FF24ULL)
#define server_page SR_GLOBAL(int, 0x16B15FF28ULL)
#define probe_index SR_GLOBAL(int, 0x16B15FF2CULL)
#define directory_state SR_GLOBAL(int, 0x16B15FF38ULL)
#define auth_state SR_GLOBAL(int, 0x16B165F40ULL)
#define local_count SR_GLOBAL(int, 0x16B0A7EE0ULL)
#define address_count SR_GLOBAL(int, 0x16B0A7EE4ULL)
#define master_ip SR_GLOBAL(unsigned, 0x18329C1E0ULL)
#define master_port SR_GLOBAL(uint16_t, 0x18329C1E4ULL)
#define server_ip SR_GLOBAL(unsigned, 0x1AD04B1D4ULL)
#define server_port SR_GLOBAL(uint16_t, 0x1AD04B1D8ULL)
#define join_relay_ip SR_GLOBAL(unsigned, 0x1AD04B1E8ULL)
#define join_relay_port SR_GLOBAL(uint16_t, 0x1AD04B1ECULL)
#define client_id SR_GLOBAL(unsigned, 0x1603612E4ULL)
#define challenge SR_GLOBAL(unsigned, 0x1603612F8ULL)

typedef struct Endpoint {
    unsigned ip;
    uint16_t port, padding;
} Endpoint;
#define endpoints (&SR_GLOBAL(Endpoint, 0x16B097EE0ULL))

static void begin_packet(unsigned char kind)
{
    memcpy(net_write_buffer, &dword_1402B2658, 4);
    net_write_buffer[4] = kind;
    net_write_position = 5;
    net_write_bit = 0;
}

static void send_join(void)
{
    if (connection == 1) {
        begin_packet(75);
        net_write_bytes(&client_id, 4, 1);
        net_write_bytes(&SR_GLOBAL(unsigned, 0x1603612F4ULL), 4, 1);
        net_write_bytes(&join_relay_ip, 4, 1);
        net_write_bytes(&join_relay_port, 2, 1);
        sub_140130350(master_ip, master_port, 0);
    }
    if (connection == 2) {
        const unsigned *a = &SR_GLOBAL(unsigned, 0x151E461E8ULL);
        unsigned appearance = a[0]+2*(a[1]+16*(a[2]+8*(a[3]+16*(a[4]+16*a[5]))));
        begin_packet(2);
        net_write_bits((unsigned *)&dword_1402B231C, 8);
        net_write_bytes(&client_id, 4, 1);
        net_write_bytes(&challenge, 4, 1);
        net_write_bytes(&SR_GLOBAL(char, 0x151E4594CULL), 32, 1);
        net_write_bytes(&appearance, 4, 1);
        net_write_bytes(join_password, 32, 1);
        net_write_bits((unsigned *)&dword_1402B26C8, 8);
        net_write_bytes(&SR_GLOBAL(unsigned, 0x1603612F0ULL), 4, 1);
        sub_140130350(server_ip, server_port, SR_GLOBAL(int64_t, 0x1AD04B1E0ULL));
    }
}

/* 0x1400FC480 */
int64_t menu_connect(void)
{
    menu_layout->width = 160;
    menu_layout->height = 20;
    menu_layout->next_shortcut = 41;
    if (menu_button((const unsigned char *)"Cancel"))
        page = 1;
    if (!connection) {
        menu_layout->x = 432;
        menu_layout->y = 240;
        menu_layout->width = 160;
        menu_layout->height = 20;
        menu_layout->next_unknown_100 = 1;
        sub_140070200((unsigned char *)"Password", (int64_t)join_password, 24);
        menu_layout->y += 16;
        unsigned hit = menu_button((const unsigned char *)"Connect");
        if (hit)
            connection = 1;
        return hit;
    }
    if (SDL_GetTicks()-last_request > 200) {
        last_request = SDL_GetTicks();
        send_join();
    }
    int64_t result;
    while ((int)(result = sub_14011C760()) > 0) {
        unsigned char kind = 0;
        net_read_bytes(&kind, 1, 1);
        switch (kind) {
        case 75:
            net_read_bytes(&challenge, 4, 1);
            connection = 2;
            break;
        case 6:
            net_read_bytes(&game_unknown_1a4d2dce4, 4, 1);
            net_read_bits((unsigned *)&game_type, 4);
            net_read_bits(&SR_GLOBAL(unsigned, 0x183EBFCB0ULL), 4);
            net_read_bits(&SR_GLOBAL(unsigned, 0x183EBFCC4ULL), 8);
            net_read_bytes(&SR_GLOBAL(char, 0x183EBFAB0ULL), 32, 1);
            net_read_angle(&game_sun_angle, 16);
            net_read_angle(&game_unknown_183ebfd58, 16);
            if (game_type == 7)
                net_read_bits(&SR_GLOBAL(unsigned, 0x183F7A604ULL), 8);
            connection = 3;
            page = 0;
            return sub_140095B00();
        case 3: {
            char *reason = &SR_GLOBAL(char, 0x16B160340ULL);
            unsigned length = 0;
            net_read_bits(&length, 6);
            net_read_bytes(reason, 1, length);
            reason[length] = 0;
            connection = 4;
            break;
        }
        }
    }
    return result;
}

static void choose_server(int index)
{
    last_request = SDL_GetTicks()+200;
    SR_GLOBAL(int, 0x16B15FF30ULL) = index;
    ServerRow *server = servers+index;
    server_ip = server->ip;
    server_port = server->port;
    join_relay_ip = server->relay_ip;
    join_relay_port = server->relay_port;
    SR_GLOBAL(unsigned, 0x16B15FF34ULL) = server->password;
    SR_GLOBAL(unsigned, 0x183F7AED4ULL) = server->seed;
    sub_140050C80(&SR_GLOBAL(unsigned, 0x183F7C520ULL), &SR_GLOBAL(unsigned, 0x183F7C524ULL), server->seed);
    page = 2;
    memset(join_password, 0, 64);
    connection = !server->password;
}

static void probe_servers(void)
{
    unsigned now = last_request = SDL_GetTicks();
    if (address_count > 0) {
        if (probe_index >= 0 && probe_index < address_count) {
            memcpy(net_write_buffer, "7DFP", 5);
            net_write_position = 5;
            net_write_bit = 0;
            net_write_bits((unsigned *)&dword_1402B231C, 8);
            net_write_bytes(&now, 4, 1);
            Endpoint *to = endpoints+probe_index;
            sub_140130350(to->ip, to->port, 0);
        }
        if (++probe_index >= address_count+10)
            probe_index = 0;
    }
    if (directory_state == 1 && master_ip) {
        begin_packet(74);
        sub_140130350(master_ip, master_port, 0);
    }
}

static void server_reply(void)
{
    unsigned ip = __builtin_bswap32(SR_GLOBAL(unsigned, 0x18539D3E8ULL));
    uint16_t port = __builtin_bswap16(SR_GLOBAL(uint16_t, 0x18539D3E6ULL));
    int i = 0;
    while (i < server_count && (servers[i].ip != ip || (uint16_t)servers[i].port != port))
        ++i;
    if (i >= 8192)
        return;
    ServerRow *s = servers+i;
    s->ip = ip;
    memcpy(&s->port, &port, 2);
    net_read_bits(&s->major, 8);
    net_read_bytes(&s->ping, 4, 1);
    s->ping = SDL_GetTicks()-s->ping;
    net_read_bits(&s->mode, 4);
    net_read_bits(&s->players, 8);
    net_read_bits(&s->capacity, 8);
    if (i < server_count)
        return;
    net_read_bytes(s->name, 32, 1);
    net_read_bytes(&s->seed, 4, 1);
    if (s->major >= 27) {
        net_read_bytes(&s->relay_ip, 4, 1);
        net_read_bytes(&s->relay_port, 2, 1);
    }
    if (s->major >= 30)
        net_read_bits(&s->password, 1);
    if (s->major >= 34) {
        net_read_bits(&s->minor, 8);
        net_read_bits(&s->unknown, 8);
    } else
        s->minor = s->unknown = 0;
    ++server_count;
}

static void directory_reply(void)
{
    directory_state = 2;
    unsigned total = 0, first = 0;
    net_read_bytes(&total, 4, 1);
    net_read_bytes(&first, 4, 1);
    unsigned count = total+local_count;
    address_count = count > 8192 ? 8192 : count;
    for (unsigned i = first; i < first+128 && i < total && i < 8192; ++i) {
        net_read_bytes(&endpoints[i].ip, 4, 1);
        net_read_bytes(&endpoints[i].port, 2, 1);
    }
}

/* 0x1400FD300 */
void menu_servers(void)
{
    menu_back();
    menu_layout->width = 880;
    menu_layout->height = 28;
    menu_layout->x = 4;
    menu_layout->y = 56;
    for (int i = 0; i < 16; ++i) {
        int index = 16*server_page+i;
        if (index >= server_count)
            continue;
        char label[48];
        snprintf(label, sizeof label, "Server %d", index);
        menu_layout->next_unknown_10c = 0;
        menu_layout->next_unknown_108 = index;
        menu_layout->next_attachment = (uintptr_t)menu_server_row;
        if (servers[index].major != (unsigned)dword_1402B231C)
            menu_layout->next_disabled = 1;
        if (menu_button((const unsigned char *)label))
            choose_server(index);
        menu_layout->y -= 2;
    }
    menu_layout->width = 128;
    menu_layout->height = 24;
    menu_layout->x = 884;
    menu_layout->y = 56;
    if (server_page > 0) {
        menu_layout->next_shortcut = 75;
        if (menu_button((const unsigned char *)"Page Up"))
            --server_page;
    }
    menu_layout->y = 512;
    if (16*(server_page+1) < server_count) {
        menu_layout->next_shortcut = 78;
        if (menu_button((const unsigned char *)"Page Down"))
            ++server_page;
    }
    if (page != 1)
        return;
    if (!directory_state)
        directory_state = auth_state == 2;
    if (SDL_GetTicks()-last_request > 10)
        probe_servers();
    if (auth_state == 2) {
        while ((int)sub_14011C760() > 0) {
            unsigned char kind = 0;
            net_read_bytes(&kind, 1, 1);
            if (kind == 1)
                server_reply();
            else if (kind == 74)
                directory_reply();
        }
    }
}

#include "game_reset.h"
#include "crt.h"
#include "events.h"
#include "frame.h"
#include "gl.h"
#include "math3d.h"
#include "render_targets.h"
#include "text.h"
#include "world_load.h"
#include "world_block_maintenance.h"
#include "world_streets.h"
#include <emmintrin.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int64_t crt_fclose(int64_t);
extern uint64_t crt_fread(int64_t, int64_t, int64_t, int64_t);
extern int64_t sr_CreateItem(int, float *, unsigned *, float *);
extern int64_t sr_CreateVehicle(int, float *, unsigned *, unsigned *, unsigned);
extern int64_t sr_item_transfer(signed int, signed int, int, int);
extern int64_t sub_140053840(float *, float *, int);
extern __m128i * sub_1400584B0(int, __m128i *);
extern int64_t sub_140061950(void);
extern void sub_14008C030(void);
extern unsigned *sub_14008C310(void);
extern int64_t sub_1400F45A0(signed int, int);
extern unsigned *sub_1401063E0(void);
extern int64_t sub_140117020(int);
extern int64_t sub_14012C480(void);
extern void ** sub_14012E620(signed int, int);
extern int64_t sub_14012E960(int);
extern int64_t sub_140132B00(void);
extern int64_t sub_14014C390(void);
extern int64_t sub_140237448(int64_t *);
extern int64_t sub_140198EF3(void);
extern int64_t crt_fopen(char *, char *);
extern int dword_1402B26C8, dword_1402B2980[8], dword_1402B29A0[8];

#define word(a) SR_GLOBAL(int, a##ULL)
#define scalar(a) SR_GLOBAL(float, a##ULL)
#define player(a,i) SR_GLOBAL(int, a##ULL + 14388LL*(i))
#define human(a,i) SR_GLOBAL(int, a##ULL + 28664LL*(i))
#define item(a,i) SR_GLOBAL(int, a##ULL + 7040LL*(i))
#define map_name ((char *)&word(0x183EBFAB0))
#define round_number game_unknown_183ebfcc8
#define round_timer word(0x183EBFCD4)
#define event_count word(0x189C1DC64)
#define identity {1,0,0,0,1,0,0,0,1}

static void save_replay(void)
{
    if (replay_active || word(0x144CBFAA8) <= 0 || replay_length <= 0) return;
    char path[32];
    for (int i = 1; i <= 1000; ++i) {
        snprintf(path, sizeof path, "replay%03d.srp", i);
        int64_t existing = crt_fopen(path, "rb");
        if (!existing) break;
        crt_fclose(existing);
    }
    int64_t file = crt_fopen(path, "wb");
    if (file) {
        int header[] = {1,dword_1402B26C8};
        /* Keep the recovered client CRT transfer entry used by the writer. */
        crt_fread((intptr_t)header, 4, 1, file);
        crt_fread((intptr_t)(header+1), 4, 1, file);
        crt_fread((intptr_t)&replay_length, 4, 1, file);
        crt_fread(SR_GLOBAL(intptr_t, 0x144CBFAB8ULL), 1, replay_length, file);
        crt_fclose(file);
    }
    --word(0x144CBFAA8);
}

static void loading(const char *message)
{
    glClearColor(9.f/255,16.f/255,21.f/255,0);
    glClear(0x4100);
    camera_begin_2d();
    text_draw(message,512,32,16,1,1,1,1,1,NULL);
    sub_140198EF3();
}

static int uses_lobby(void)
{
    return game_type >= 2 && game_type < 8 && game_type != 4;
}

static void select_map(void)
{
    word(0x1AD04B21C) = game_type;
    if (game_connected) {
        if (game_type == 7)
            strcpy(map_name, (char *)(&word(0x183F7A614)+16*word(0x183F7A610)));
        else if (game_type == 4 || game_type == 8) strcpy(map_name,"test2");
        else if (game_type == 3 || game_type == 5 || game_type == 6) strcpy(map_name,"round");
    }
    word(0x183F7CB60) = !strcmp(map_name,"round");
    if (game_type == 3) word(0x183EBFCB0) = word(0x183F7A5B4) != 0;
    memcpy(&scalar(0x183F7CBC0), (float[]){1504,63,1528,1468,55,1478}, 24);
    word(0x1AD04B214) = -1;
}

static void reset_series(void)
{
    if (!game_connected) return;
    if (game_type == 2 || game_type == 3 || game_type == 7) {
        sub_14012C480();
        sub_140132B00();
    }
    if (!game_connected || ++word(0x183EBFCC4) <= 5) return;
    if (game_type == 7) {
        word(0x183F7AE14) = word(0x183F7AE18) = 0;
    } else if (game_type == 3 && word(0x183EBFCB0) == 1) {
        for (int i = 0; i < 3; ++i) {
            int *stock = &word(0x19021F0C0)+6*i;
            stock[0] = 100;
            ((float *)stock)[1] = 100;
            stock[3] = 1000;
        }
    } else return;
    for (int i = 0; i < 256; ++i) {
        player(0x151620CAC,i) = game_type == 7 ? word(0x183F7A5FC) : word(0x183F7A5B0);
        if (game_type == 3) player(0x151620CEC,i) = 0;
        for (int j = 0; j < 7; ++j) (&player(0x151622454,i))[25*j] = 0;
    }
    word(0x183EBFCC4) = 1;
}

static void reset_teams(void)
{
    if (!round_number) {
        strcpy((char *)&word(0x183EBFCF0),"Buy Stuff");
        word(0x183EBFCEC) = 10000;
    }
    for (int i = 0; i < 6; ++i) {
        int *team = &word(0x183EBFDBC)+5873*i;
        team[-3] = team[-2] = team[0] = team[3] = 0;
        if (!round_number) team[2] = -1;
        for (int j = 0; j < 16; ++j) {
            team[80+279*j] = 0;
            *(char *)(team+103+279*j) = 0;
        }
        for (int j = 0; j < team[4823]; ++j) team[4824+13*j] = 0;
        int *stock = &word(0x19021F0C0)+6*i;
        if (!round_number) {
            ((float *)stock)[1] = 100;
            stock[3] = 1000;
        }
        stock[0] = 100;
        stock[4] = stock[3]/10;
        ((float *)stock)[2] = stock[3]*.1f;
        for (int p = 0; p < 256; ++p)
            if (player(0x151620CE4,p) == i) stock[0] += player(0x151620CEC,p);
    }
}

static void start_round(void)
{
    for (int i = 0; i < 256; ++i) (&word(0x1A6F9E144))[i] = 1;
    word(0x15104AE60) = 0;
    for (int i = 0; i < 64; ++i) {
        int *entry = &word(0x140544AB0)+278720*i;
        if (entry[0] && !entry[1]) entry[1] = 1;
    }
    word(0x18329CC24) = uses_lobby() && !replay_active;
    for (int i = 0; i < 256; ++i) {
        int *m = &word(0x192E8F660)+38*i;
        if (m[0]) m[2] = m[3] = 0;
    }
    word(0x183E93544) = 1;
    reset_series();
    game_state = 1;
    round_timer = game_state_time = 0;
    if (game_type == 3) round_timer = word(0x183EBFCDC) = 7200;
    else if (game_type == 2 || (unsigned)(game_type-5) <= 2) round_timer = 1800;
    else if ((unsigned)game_type <= 1) {
        round_timer = word(0x183EBFCE0);
        game_state = 2;
    }
    word(0x183EBFCE8) = game_type == 7 ? word(0x183F7A60C) : game_type == 3 ? word(0x183F7A5BC) : 0;
    if (!replay_active) word(0x183F79DE4) = -1;
    word(0x183F7A320) = word(0x183F7A570) = 0;
    word(0x183F79DF8) = word(0x183F79DFC) = 0;
    word(0x183F7C588) = -1;
    word(0x183F79DE8) = word(0x1B4657C80) = 0;
    reset_teams();
    word(0x183F79F84) = word(0x183F79F88) = 0;
    word(0x183F7AEE8) = word(0x183F775E0) = 0;
    round_number = game_connected ? round_number+1 : game_unknown_1a4d2dce4;
    game_tick = game_unknown_1a4d2dce0 = word(0x183E93524) = 0;
    if (game_connected) {
        sub_1401063E0();
        if (game_connected) {
            rand();
            game_sun_angle = ((uint8_t)rand()+64)*.003067961575771484;
            game_day_time = 2376000;
            game_unknown_183ebfd58 = rand()*.01227184630308594;
        }
    } else word(0x183E53120) = 0;
}

static void clear_players(void)
{
    for (int i = 0; i < 256; ++i) {
        int *p = &player(0x151620C60,i);
        if (p[2886]) p[0] = 0;
        p[76] = p[26] = p[37] = p[109] = p[110] = 0;
        p[77] = 1;
        p[39] = -1;
        if (game_type == 4 && !round_number) p[35] = 0;
        if (!game_type) p[33] = 0;
        p[18] = 0;
        p[89] = uses_lobby() ? 2 : 0;
        p[92] = -1;
        p[86] = p[87] = p[48] = 0;
        p[29] = p[30] = p[31] = 0;
        p[3410] = -1;
        (&word(0x187BDE860))[32901*i] = 1;
    }
}

static void clear_network(void)
{
    for (int i = 0; i < 257; ++i) {
        int *slot = &word(0x1A8E3DA7C)+47224*i;
        slot[-4] = 0;
        slot[-2] = -1;
        for (int j = 0; j < 8; ++j) slot[10*j] = 0;
        for (int j = 0; j < 1024; ++j) slot[32599+4*j] = 0;
        slot[36695] = slot[36696] = slot[36697] = 0;
        slot[46938] = slot[46940] = 0;
        for (int j = 0; j < 256; ++j) slot[1105+3*j] = slot[1107+3*j] = 0;
        for (int j = 0; j < 512; ++j) slot[82+2*j] = 0;
        memset(slot+1873, 0, 1024*20);
        memset(slot+6993, 0, 1024*12);
        memset(&word(0x1A8E477E0)+47224*i-8, 0, 256*88*4);
    }
    memset(&word(0x160FC4960), 0, 0x4DC0000);
    memset(&word(0x1ABC2D840), 0, 0x2E1E0);
    word(0x1ABC2D894) = -1;
    for (int i = 0; i < 1024; ++i) (&word(0x1A4D2DD14))[4*i] = 0;
    word(0x1A4D31D14) = word(0x1A4D31D18) = word(0x1A4D3BD1C) = 0;
    word(0x144CBFAAC) = 0;
    if (!replay_active) replay_position = replay_length = 0;
    for (int i = 0; i < 8; ++i) (&word(0x189C1DC80))[96401*i] = 0;
}

static void clear_pool(int *base, int count, int stride, int value)
{
    for (int i = 0; i < count; ++i) base[i*stride] = value;
}

static void clear_world(void)
{
    word(0x151E44920) = 0;
    clear_pool(&word(0x1B4287C80), 16384, 61, 0);
    clear_pool(&word(0x1601172A0), 1024, 202, 0);
    clear_players();
    clear_pool(&word(0x1449816E0), 8192, 47, 0);
    clear_pool(&word(0x18329E308), 256, 7166, 0);
    clear_pool(&word(0x15F2D9200), 512, 5210, 0);
    clear_pool(&word(0x15F2DE364), 512, 5210, -1);
    clear_pool(&word(0x182BBB180), 1024, 1760, 0);
    clear_pool(&word(0x182A7D580), 256, 3, 0);
    clear_pool(&word(0x1A796F380), 128, 21, 0);
    clear_pool(&word(0x15FD16268), 1024, 383, -1);
    clear_pool(&word(0x181FEEBC0), 1024, 2570, 0);
    clear_pool(&word(0x1816DEB80), 8192, 290, 0);
    word(0x1816DEB80) = 1;
    word(0x1A4BF08E0) = 0;
    clear_pool(&word(0x17CE4B5F8), 4096, 9, 0);
    word(0x15FE95260) = 0;
    memset(&word(0x15FE95280),0,4096);
    memset(&word(0x18399DAE0),0,1024);
    memset(&word(0x18329B1E0),0,4096);
    clear_pool(&word(0x16B2AAF20), 256, 34653, 0);
    word(0x16B2AAF1C) = 0;
    word(0x1A8E379D4) = word(0x1A7971D80) = word(0x1A724E700) = 0;
    word(0x1A724E720) = word(0x1A729E724) = 0;
    word(0x1A72FE728) = word(0x1A72FE72C) = word(0x1A74FE730) = word(0x1A74FE734) = 0;
    word(0x1A70AE564) = word(0x1A70AE560) = event_count = word(0x189C1DC60) = 0;
    for (int i = 0; i < 16384; ++i)
        memset(&word(0x1857BD740)+39*i, 0, 8);
    clear_network();
    double sine = crt_sin(game_sun_angle);
    scalar(0x18417DE78) = crt_cos(game_unknown_183ebfd58)*sine;
    scalar(0x18417DE7C) = cosf(game_sun_angle);
    scalar(0x18417DE80) = crt_sin(game_unknown_183ebfd58)*sine;
    scalar(0x18417DE84) = 0;
}

static void prepare_map(GameResetHooks hooks)
{
    char *loaded = (char *)&word(0x175FD1404);
    if (strcmp(loaded,map_name)) word(0x175FD1400) = 0;
    if (word(0x175FD1400)) {
        world_reset_block_meshes();
    } else {
        if (hooks.stage) hooks.stage("Generating level: load/build world data (0x056980)");
        world_load(hooks.log);
        if (hooks.log) hooks.log("World data generation returned");
        strcpy(loaded,map_name);
        if (hooks.stage) hooks.stage("Generating level: prepare world render resources (0x124320)");
        renderer_render_practice_map();
        if (hooks.log) hooks.log("World render resource setup returned");
    }
    if (hooks.stage) hooks.stage("Generating level: finalize render state (0x14C390)");
    sub_14014C390();
}

static void camera_origin(const float pos[3])
{
    scalar(0x183F7C37C) = pos[0]+32;
    scalar(0x183F7C380) = pos[1]+16;
    scalar(0x183F7C384) = pos[2];
    scalar(0x183F7C388) = -1.5707964f;
    scalar(0x183F7C38C) = 0;
}

static void appearance(int p, int h, int head, int hair)
{
    int *style = &player(0x151624420,p);
    style[0] = 1;
    style[1] = head;
    style[2] = hair;
    int *body = &human(0x1832A52A0,h);
    memcpy(body, style, 12);
    body[4] = style[5];
}

static void team_events(int n)
{
    for (int i = 0; i < n; ++i) {
        if (game_connected) {
            int *event = &word(0x1873DE460)+32*event_count;
            event_count = (event_count+1)&65535;
            event[0] = 10;
            event[1] = game_tick;
            event[8] = i;
            event[9] = 1;
        }
        (&word(0x183EBFDC0))[5873*i] = 1;
    }
}

static void give_gear(int person, float pos[3], float rotation[9], int practice)
{
    static const int kinds[] = {3,4,4,4,4,4,13,13};
    static const int slots[] = {0,1,3,3,4,4,5,5};
    if (person < 0) return;
    for (int i = 0; i < (practice ? 8 : 4); ++i) {
        int id = sr_CreateItem(kinds[i],pos,NULL,rotation);
        if (id >= 0) sr_item_transfer(id,-1,person,slots[i]);
    }
}

static void spawn_building_preview(void)
{
    float pos[] = {138,26,138}, rotation[9] = identity;
    word(0x151620C60) = 1;
    word(0x151620CE4) = 0;
    math_mat3_rotate_rows(rotation,rotation+3,0x1.921fb6p+1f);
    int person = word(0x151620CFC) = sub_140053840(pos,rotation,0);
    word(0x151620DB8) = 0;
    memcpy(rotation,(float[9])identity,sizeof rotation);
    if (person >= 0) human(0x18329E3A0,person) = 0x40490fdb;
    give_gear(person,pos,rotation,0);
    pos[0] = 140;
    sr_CreateVehicle(0,pos,NULL,(unsigned *)rotation,1);
}

static void restore_persistent_players(void)
{
    int n = word(0x16B2A2EE0);
    int *vehicles = &word(0x16B2A2EE4);
    for (int i = 0; i < n; ++i) {
        int *row = vehicles+16*i;
        row[2] = sr_CreateVehicle(row[0],(float *)(row+4),NULL,(unsigned *)(row+7),row[1]);
    }
    for (int p = 0; p < 256; ++p) {
        int *saved = &player(0x151624484,p);
        if (!player(0x151620C60,p) || !saved[-3]) continue;
        float pos[3], rotation[9] = identity;
        memcpy(pos,saved-2,sizeof pos);
        math_mat3_rotate_rows(rotation,rotation+3,((float *)saved)[1]);
        int h = player(0x151620CFC,p) = sub_140053840(pos,rotation,p);
        if (h < 0) continue;
        human(0x18329E314,h) = player(0x151620C9C,p);
        human(0x18329E3A0,h) = saved[1];
        sub_140117020(p);
        for (int i = 0; saved[2] != -1 && i < n; ++i) {
            int *row = vehicles+16*i;
            if (row[3] != saved[2]) continue;
            human(0x18329E330,h) = row[2];
            human(0x18329E334,h) = saved[3];
        }
    }
    for (int i = 0; i < 6; ++i) {
        int *leader = &word(0x183EBFDC4)+5873*i;
        int p = *leader;
        if (p == -1) continue;
        *leader = -1;
        if (player(0x151620C60,p)) sub_1400F45A0(i,p);
    }
    team_events(6);
}

static void practice_props(float x, float y, float z, float desk_height)
{
    float pos[] = {x+10,y,z-2}, rotation[9] = identity;
    sub_140061950();
    word(0x16A7DBD90) = sr_CreateVehicle(6,pos,NULL,(unsigned *)rotation,3);
    pos[0] = x+2;
    sr_CreateItem(41,pos,NULL,rotation);
    float floor = pos[2];
    float desk[] = {pos[0],desk_height+.25f,floor};
    int computer = sr_CreateItem(39,desk,NULL,rotation);
    for (int i = 0; computer >= 0 && i < 1024; ++i) {
        int *slot = &word(0x181FEEBC0)+2570*i;
        if (slot[0]) continue;
        memset(slot,0,0x2828);
        slot[0] = 1;
        slot[1] = 20000;
        item(0x182BBB4B4,computer) = i;
        slot[1027] = 1;
        strcpy((char *)(slot+1029),"SNAKE.EXE");
        break;
    }
    int message = sr_CreateItem(34,pos,NULL,rotation);
    if (message >= 0) {
        _Alignas(16) char sample[256] = "TEST TEST TEST\n"
            "NEXT LINE\n"
            "LOTS OF STUFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF!\n"
            "LOTS OF STUFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF!\n"
            "\n"
            "END\n"
            "\n";
        sub_1400584B0(message,(__m128i *)sample);
    }
    pos[2] = floor+1;
    message = sr_CreateItem(29,pos,NULL,rotation);
    if (message >= 0) sub_1400584B0(message,(__m128i *)&word(0x183E93124));

    for (int i = 2; i <= 6; ++i) {
        pos[2] = floor+i;
        int id = sr_CreateItem(26,pos,NULL,rotation);
        if (id >= 0 && i >= 4) item(0x182BBB4E8,id) = 1;
    }
    for (int i = 0; i < 3; ++i) {
        pos[2] = floor+7+i;
        int id = sr_CreateItem(25,pos,NULL,rotation);
        if (id >= 0) {
            item(0x182BBB2E0,id) = 1111*(i+1);
            if (i == 1) item(0x182BBB3F8,id) = 1;
        }
    }
    for (int i = 10; i < 15; ++i) {
        pos[2] = floor+i;
        int id = sr_CreateItem(18,pos,NULL,rotation);
        if (id >= 0) {
            item(0x182BBB424,id) = 9;
            item(0x182BBB428,id) = 100671489;
        }
    }
    static const struct { int z, kind; } supplies[] = {
        {15,13},{16,13},{17,13},{19,15},{21,35},{22,17},{23,17},{24,17},
        {25,17},{26,17},{28,21},{29,9},{30,10},{31,10},{32,10},{33,14}
    };
    for (unsigned i = 0; i < sizeof supplies/sizeof *supplies; ++i) {
        pos[2] = floor+supplies[i].z;
        sr_CreateItem(supplies[i].kind,pos,NULL,rotation);
    }
}

static void spawn_practice(void)
{
    for (int p = 0; p < 2; ++p) {
        int *profile = &player(0x15162440C,p);
        player(0x151620C60,p) = 1;
        player(0x151620CE4,p) = p != 0;
        float x = 1508;
        float y = 62;
        float z = p ? 1520+2*p : 1528;
        float desk_height = 62;
        if (p) {
            profile[-669] = 0;
            profile[5] = 2;
            profile[0] = p&1;
            strcpy((char *)profile-14248,"test");
            profile[6] = 1;
        }
        if (!strcmp(map_name,"test2")) {
            y = desk_height = 25.25f;
            x = 1088;
            z = 1120+2*p;
        }
        if (!strcmp(map_name,"test") || !strcmp(map_name,"versus") || !strcmp(map_name,"data"))
            y = desk_height = 26;
        float rotation[9] = identity;
        float pos[] = {x+(p?32:0),y,z-48};
        int h = player(0x151620CFC,p) = sub_140053840(pos,rotation,p);
        if (h >= 0) appearance(p,h,p?dword_1402B2980[p-1]:1,p?dword_1402B29A0[p-1]:1);
        if (p) {
            profile[-670] = profile[-669] = 0;
            profile[-668] = 0x438c8000; /* 281 */
            memcpy(&player(0x15162399C,p),&word(0x18329E52C),12);
            ++profile[-669];
        } else {
            give_gear(h,pos,rotation,1);
            practice_props(x,y,z-48,desk_height);
        }
    }
}

void game_reset(GameResetHooks hooks)
{
    if (hooks.stage) hooks.stage("ResetGame: clear previous game state and prepare generation");
    if (hooks.log) hooks.log("Game mode=%u, local simulation=%u, map=%.31s",game_type,game_connected,map_name);
    save_replay();
    select_map();
    loading("Generating...");
    start_round();
    clear_world();
    if (hooks.stage) hooks.stage("Generating level: prepare map geometry");
    loading("Generating level...");
    prepare_map(hooks);
    if (hooks.stage) hooks.stage("Generating game: spawn humans, vehicles, items and joints");
    loading("Generating game...");
    srand((unsigned)sub_140237448(NULL));
    if (round_number == 1)
        for (int i = 0; i < 3; ++i) (&scalar(0x183F7C360))[i] = (&word(0x16B2A222C))[i];
    if (!replay_active) camera_origin(&scalar(0x16B2A2EC8));

    if (game_connected && game_type == 0 && !strcmp(map_name,"debugtest")) {
        float position[] = {1024,25.25f,1024}, rotation[9] = identity;
        word(0x151620C60) = 1;
        word(0x151620CE4) = 0;
        int h = sub_140053840(position,rotation,0);
        if (h < 0 || h >= 256) {
            word(0x151620C60) = 0;
            if (hooks.log) hooks.log("Test arena: player creation failed (%d)",h);
            return;
        }
        word(0x151620CFC) = h;
        appearance(0,h,1,1);
        memcpy(&scalar(0x16B2A2EC8),position,sizeof position);
        camera_origin(position);
        scalar(0x183F7C574) = 1;
        if (hooks.log) hooks.log("Test arena: player at (1024, 25.25, 1024)");
    } else {
        if (game_connected && game_type == 1) spawn_building_preview();
        if (game_connected && game_type == 4) restore_persistent_players();
        if (!strcmp(map_name,"test2")) {
            world_build_train_route();
            scalar(0x16B2A2EC8) = scalar(0x15B1AC858)+16;
            scalar(0x16B2A2ECC) = scalar(0x15B1AC85C)+1;
            scalar(0x16B2A2ED0) = scalar(0x15B1AC860);
        }
        world_build_street_meshes();
        if (game_connected) {
            if (!game_type) spawn_practice();
            int n = word(0x1760C55F4);
            if (game_type == 2 && n > 0) {
                int i = 0;
                while (i < n && (&word(0x1760C5638))[14019*i] != 4) ++i;
                sub_14012E620(i,24);
            }
            sub_14012E960(128);
            team_events(3);
        }
    }
    if (game_connected) {
        sub_14008C030();
        sub_14008C310();
        event_stock_prices();
        for (int p = 0; p < 256; ++p) {
            if (!player(0x151620C60,p)) continue;
            event_player_update(p);
            event_player_finance(p);
        }
    }
    if (hooks.check_bodies) hooks.check_bodies((const unsigned *)&word(0x1449816E0),8192,"after game spawning");
    if (hooks.stage) hooks.stage("Generating game finished: returning to the client loop");
}

#include "client_bootstrap.h"
#include "camera.h"
#include "frame.h"
#include "gl.h"
#include "math3d.h"
#include "menu.h"
#include "text.h"
#include <stdlib.h>
#include <string.h>

extern void SDL_GetVersion(void *);
extern unsigned SDL_GetTicks(void);
extern int64_t sub_140237448(int64_t *);
extern int64_t sub_140198EF3(void);
extern void sub_140139E90(int64_t, int64_t, double);
extern void sub_14013CDF0(void);
extern int64_t sr_ConnectMasterServer(void);
extern void sub_1400E5F10(void);
extern int64_t sub_140198AF0(int64_t);
extern int64_t sub_140198A50(uint64_t *);
extern int64_t sub_1401988C0(unsigned);
extern void sub_140198820(int64_t *, int64_t, unsigned, unsigned);
extern int64_t crt_chdir(unsigned char *);
extern int64_t sub_14008EAD0(int);
extern void sr_ClientMain(void);
extern int64_t closesocket_sr(int64_t);
extern void sub_1401E0F20(void *);
extern void sub_1401E2C30(void *);

void client_loading_screen(const char *message)
{
    glClearColor(9.f/255, 16.f/255, 21.f/255, 0);
    glClear(0x4100);
    camera_begin_2d();
    text_draw(message, 512, 160, 20, 1, 1, 1, 1, 1, NULL);
    sub_140198EF3();
}

void client_reset_preview(void)
{
    static const float initial[] = {
        32,32,768,576, 160,0,160, 1,0,0,0,1,0,0,0,1, 64,.75f
    };
    memcpy(&SR_GLOBAL(float, 0x175FD13A0ULL), initial, sizeof initial);
    float *rotation = &SR_GLOBAL(float, 0x175FD13BCULL);
    math_mat3_rotate_rows(rotation, rotation, 0x1.921fb6p+0f);
    SR_GLOBAL(int, 0x16E486868ULL) = SR_GLOBAL(int, 0x16E48686CULL) = 3;
    SR_GLOBAL(int, 0x16E486848ULL) = SR_GLOBAL(int, 0x16E486864ULL) = -1;
    sub_14013CDF0();
}

static void load_profile(void)
{
    char name[512];
    if ((unsigned)sub_140198AF0((int64_t)name)) {
        name[63] = 0;
        strcpy(&SR_GLOBAL(char, 0x151E4594CULL), name);
        SR_GLOBAL(char, 0x151E4596BULL) = 0;
    }
    SR_GLOBAL(unsigned, 0x1829F8BC0ULL) = sub_140198A50(&SR_GLOBAL(uint64_t, 0x1829F8BC8ULL));
    int *count = &SR_GLOBAL(int, 0x1829F8FDCULL);
    *count = sub_1401988C0(4);
    for (int i = 0; i < *count; ++i) {
        int64_t *id = &SR_GLOBAL(int64_t, 0x1829F8FE0ULL + 528LL*i);
        char *label = &SR_GLOBAL(char, 0x1829F8FECULL + 528LL*i);
        sub_140198820(id, (int64_t)label, i, 4);
    }
}

/* 0x1400FB0A0. Alternate entry that prepares a local session before ClientMain. */
void client_bootstrap(void)
{
    unsigned char version[3];
    SDL_GetVersion(version);
    SR_GLOBAL(int, 0x16B097ED4ULL) = 39;
    srand((unsigned)sub_140237448(NULL));
    SR_GLOBAL(uint64_t, 0x183F7C2F8ULL) = 0;
    client_loading_screen("generating");
    menu_reset();
    menu_layout->width = 96;
    menu_layout->height = 16;
    menu_layout->font_size = 8;
    menu_layout->unknown_ec = 2;
    sub_140139E90(0, 0, 0);
    client_reset_preview();
    client_loading_screen("connecting");
    if (!(unsigned)sr_ConnectMasterServer()) {
        SR_GLOBAL(unsigned, 0x18329C1E0ULL) = 0x42e248e3;
        SR_GLOBAL(uint16_t, 0x18329C1E4ULL) = 27592;
    }
    sub_1400E5F10();
    load_profile();
    SR_GLOBAL(int, 0x1602E12E0ULL) = 0;
    crt_chdir(&SR_GLOBAL(unsigned char, 0x182A7D340ULL));
    crt_chdir(&SR_GLOBAL(unsigned char, 0x182A7D140ULL));
    sub_14008EAD0(1);
    SR_GLOBAL(int, 0x18539D3A0ULL) = 1;
    SR_GLOBAL(unsigned, 0x16B165F44ULL) = SDL_GetTicks()-1000;
    game_type = 0;
    SR_GLOBAL(int, 0x183EBFCE0ULL) = 25200;
    strcpy(&SR_GLOBAL(char, 0x1AD04ADD4ULL), &SR_GLOBAL(char, 0x151E45B4CULL));
    SR_GLOBAL(int, 0x1AD04B1F4ULL) = 1;
    game_connected = 1;
    SR_GLOBAL(uint64_t, 0x151E4614CULL) = 0;
    sr_ClientMain();
    closesocket_sr(SR_GLOBAL(int, 0x18539D3C8ULL));
    SR_GLOBAL(int, 0x18539D3A8ULL) = 0;
    sub_1401E0F20(SR_GLOBAL(void *, 0x187BDE460ULL));
    for (int i = 0; i < 8; ++i)
        sub_1401E2C30(SR_GLOBAL(void *, 0x187BDE660ULL + 8*i));
}

extern int64_t crt_sprintf(char *, const char *, ...);

static unsigned char *profile_directory(void)
{
    return &SR_GLOBAL(unsigned char, 0x182A7D340ULL);
}

static unsigned char *game_directory(void)
{
    return &SR_GLOBAL(unsigned char, 0x182A7D140ULL);
}

/* 0x1400E5EB0. The original formats the name but never opens the file. */
int64_t client_reset_record_count(void)
{
    char filename[64];
    SR_GLOBAL(uint32_t, 0x1602E12E0ULL) = 0;
    crt_chdir(profile_directory());
    crt_sprintf(filename, "client2.csk");
    return crt_chdir(game_directory());
}

/* 0x14012C450. Always attempt the second change, even if the first failed. */
int64_t client_visit_profile(void)
{
    crt_chdir(profile_directory());
    return crt_chdir(game_directory());
}

#include "client_startup.h"
#include "camera.h"
#include "controller_poll.h"
#include "font_load.h"
#include "gl.h"
#include "gl_loader.h"
#include "gl_proc.h"
#include "shader_program.h"
#include "startup.h"
#include "../rebuild/client_window_mode.h"
#include <stdio.h>
#include <string.h>
#include <wchar.h>
extern int QueryPerformanceCounter(int64_t *);
extern int QueryPerformanceFrequency(int64_t *);
extern int SetProcessDPIAware(void);
extern int SHGetSpecialFolderPathA(void *, char *, int, int);
extern void *LoadLibraryW(const wchar_t *);
extern int64_t GetProcAddress(void *, const char *);
extern int FreeLibrary(void *);
extern void *sub_14024B8D4(char *, int);
extern int64_t crt_chdir(const char *);
extern int mkdir(const char *);
extern size_t fread_sr(void *, size_t, size_t, FILE *);
extern uint64_t crt_fread(int64_t, int64_t, int64_t, int64_t);
extern int64_t player_load_profile_config_candidate(int);
extern int64_t sub_140198BD0(int64_t);
extern int SDL_Init(unsigned);
extern int SDL_ShowCursor(int);
extern int sr_create_startup_window(void);
extern void SDL_GetWindowSize(void *, int *, int *);
extern int SDL_GL_SetSwapInterval(int);
extern int SDL_ShowSimpleMessageBox(unsigned, const char *, const char *, void *);
extern int dword_140404A68;
extern int64_t sr_audio_initialize(void);
extern int64_t sub_140199043(int64_t, int64_t);
extern void sr_ClientMain(void);
extern void SDL_CloseAudioDevice(unsigned);
extern int64_t sub_140199049(void);
extern void SDL_Quit(void);
extern int64_t sub_140198E20(void);

#define window_handle SR_GLOBAL(void *, 0x160FC47C8ULL)
#define fullscreen SR_GLOBAL(int, 0x18329B1C8ULL)
#define gl_library SR_GLOBAL(void *, 0x144980D88ULL)
#define window_width SR_GLOBAL(int, 0x160FC47D8ULL)
#define window_height SR_GLOBAL(int, 0x160FC47DCULL)

static void setup_clock(void)
{
    int64_t frequency;
    if (!QueryPerformanceFrequency(&frequency))
        frequency = 1000000000;
    SR_GLOBAL(int64_t, 0x182A7D548ULL) = frequency;
    SR_GLOBAL(double, 0x182A7D550ULL) = frequency ? 1000.0/(uint64_t)frequency : 0;
    SR_GLOBAL(int, 0x182A7D558ULL) = startup_cpu_has_sse41();
}

static void setup_profile(void)
{
    /* The original populates this mapping in several scattered SIMD stores. */
    static const int ids[] = {
        116,93,94,95,96,97,98,102,99,100,101,103,104,105,106,107,108,109,110,111,112,113,
        69,78,79,80,81,82,83,84,85,86,87,88,89,90,91,70,74,75,76,71,72,73,64,66,65,67,68,77,114,115,92
    };
    memcpy(&SR_GLOBAL(int, 0x16B097E00ULL), ids, sizeof ids);
    SR_GLOBAL(uintptr_t, 0x1862AE000ULL) = (uintptr_t)crt_fread;
    SR_GLOBAL(uintptr_t, 0x1862AE008ULL) = (uintptr_t)fread_sr;
    SR_GLOBAL(int, 0x1862AE010ULL) = 0;
    char *game = &SR_GLOBAL(char, 0x182A7D140ULL);
    char *profile = &SR_GLOBAL(char, 0x182A7D340ULL);
    sub_14024B8D4(game, 512);
    SHGetSpecialFolderPathA(NULL, profile, 5, 0);
    crt_chdir(profile);
    if ((int)crt_chdir("Sub Rosa") == -1) {
        mkdir("Sub Rosa");
        crt_chdir("Sub Rosa");
    }
    strcat(profile, "/Sub Rosa");
    crt_chdir(game);
    player_load_profile_config_candidate(0);
}

static int create_window(void)
{
    int *settings = &SR_GLOBAL(int, 0x182A7D000ULL);
    SR_GLOBAL(int, 0x18329B1C4ULL) = settings[2];
    SR_GLOBAL(int, 0x18329B1BCULL) = SR_GLOBAL(int, 0x160FC4808ULL) = settings[3];
    SR_GLOBAL(int, 0x18329B1C0ULL) = SR_GLOBAL(int, 0x160FC480CULL) = settings[4];
    window_width = SR_GLOBAL(int, 0x18329B1A0ULL) = settings[0];
    window_height = SR_GLOBAL(int, 0x18329B1A4ULL) = settings[1];
    SR_GLOBAL(int, 0x160FC47E8ULL) = SR_GLOBAL(int, 0x182A7D55CULL) = window_width;
    SR_GLOBAL(int, 0x160FC47ECULL) = SR_GLOBAL(int, 0x182A7D560ULL) = window_height;
    SR_GLOBAL(float, 0x18329B1A8ULL) = SR_GLOBAL(float, 0x160FC4814ULL) = (float)window_height/window_width;
    fullscreen = SR_GLOBAL(int, 0x160FC4804ULL) = settings[5];
    sr_recomp_window_load();
    fullscreen = SR_GLOBAL(int, 0x160FC4804ULL) = 0;
    int error = sr_create_startup_window();
    if (error)
        return error;
    sr_recomp_window_set(window_handle, sr_recomp_window_mode, 0);
    fullscreen = SR_GLOBAL(int, 0x160FC4804ULL) = sr_recomp_window_mode != 0;
    SDL_GetWindowSize(window_handle, &window_width, &window_height);
    SR_GLOBAL(int, 0x160FC47E8ULL) = window_width;
    SR_GLOBAL(int, 0x160FC47ECULL) = window_height;
    return 0;
}

static int load_opengl(void)
{
    gl_library = LoadLibraryW(L"opengl32.dll");
    if (!gl_library)
        return 0;
    int64_t proc = GetProcAddress(gl_library, "wglGetProcAddress");
    SR_GLOBAL(int64_t, 0x144980D90ULL) = proc;
    if (!proc)
        return 0;
    int loaded = gl_initialize(gl_proc_resolve);
    if (gl_library) {
        FreeLibrary(gl_library);
        gl_library = NULL;
    }
    return loaded;
}

static void startup_textures(void)
{
    renderer_initialize_ui();
    for (int i = 0; i < 2048; i++)
        glGenTextures(1, &SR_GLOBAL(unsigned, 0x1A8572BC4ULL + 168*i));
    for (int i = 0; i < 2048; i++)
        SR_GLOBAL(unsigned, 0x183F7CC2CULL + 176*i) = SR_GLOBAL(unsigned, 0x1A8572BC4ULL + 168*i);
    SR_GLOBAL(int, 0x182A7CFE8ULL) = 4;
    SR_GLOBAL(int, 0x182A7CFE0ULL) = 5;
    font_load_bitmap(0, "vcr", 0);
    font_load_bitmap(1, "osd-white", 2);
    font_load_bitmap(2, "rockwell", 0);
    font_load_bitmap(3, "fixedsys", 1);
    font_load_bitmap(SR_GLOBAL(unsigned, 0x182A7CFE8ULL), "overpass", 0);
    renderer_canvas_width = 1024;
    renderer_canvas_height = 576;
}

static int startup_error(const char *title, const char *message)
{
    SDL_ShowSimpleMessageBox(16, title, message, NULL);
    return 1;
}

/* 0x140001330 */
int client_startup(int argc, char **argv)
{
    for (int i = 1; i < argc; ++i)
        if (!strcmp(argv[i], "-test1"))
            SR_GLOBAL(int, 0x183F7CBF0ULL) = 1;
    /* The executable forces the second test flag after parsing arguments. */
    SR_GLOBAL(int, 0x183F7CBF4ULL) = 1;
    memcpy(&SR_GLOBAL(char, 0x16B2A21C8ULL), "log.txt", 8);
    setup_clock();
    SetProcessDPIAware();
    setup_profile();
    SR_GLOBAL(unsigned, 0x1829F8BC0ULL) = sub_140198BD0((int64_t)&SR_GLOBAL(char, 0x183F7CB80ULL));
    controller_enabled = 1;
    SDL_Init(0x2231);
    SDL_ShowCursor(0);
    int error = create_window();
    if (error)
        return startup_error("Error", error == 1 ? "Couldn't create window" : "Couldn't create OpenGL context");
    if (!load_opengl())
        return startup_error("OpenGL Error", "Unable to load OpenGL");
    int major = dword_140404A68, minor = SR_GLOBAL(int, 0x140404A6CULL);
    if (major < 3 || (major == 3 && minor < 3)) {
        char message[128];
        snprintf(message, sizeof message, "Version 3.3 or greater required\nVersion: %d.%d", major, minor);
        return startup_error("OpenGL Error", message);
    }
    SDL_GL_SetSwapInterval(fullscreen ? SR_GLOBAL(int, 0x151E461D8ULL) : 0);
    if (QueryPerformanceFrequency(&SR_GLOBAL(int64_t, 0x160FC4830ULL))) {
        QueryPerformanceCounter(&SR_GLOBAL(int64_t, 0x160FC4838ULL));
        SR_GLOBAL(int, 0x160FC4828ULL) = 1;
    }
    startup_textures();
    controller_initialize();
    sr_audio_initialize();
    sub_140199043(257, (int64_t)&SR_GLOBAL(char, 0x15F1D9040ULL));
    sr_ClientMain();
    player_load_profile_config_candidate(1);
    int input = SR_GLOBAL(int, 0x1404C4A98ULL);
    int output = SR_GLOBAL(int, 0x140404A88ULL);
    if (input > 0)
        SDL_CloseAudioDevice(input);
    if (output > 0)
        SDL_CloseAudioDevice(output);
    sub_140199049();
    SDL_Quit();
    sub_140198E20();
    return 0;
}

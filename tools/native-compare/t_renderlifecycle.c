// NC_WRAPPERS: 1400A6670 14011C730
#include "menu_capture.h"
#include "gl_loader.h"
#include "gl_proc.h"
#include "render_targets.h"
#include "shader_bindings.h"

static int scenario;
int SDL_SetRelativeMouseMode(int yes) { nc_line("mouse %d",yes); return 0; }

static int initialize(GlResolver resolve)
{
    nc_line("initialize %d %d",resolve("glBegin") != 0, resolve("sr_test_unknown_gl_symbol") != 0);
    if (scenario & 4) {
        FreeLibrary((HMODULE)(uintptr_t)SR_GLOBAL(uint64_t,0x144980D88ULL));
        SR_GLOBAL(uint64_t,0x144980D88ULL) = 0;
    }
    return scenario+1;
}
static void allocate(void) { nc_line("allocate"); }
static int64_t cache(void) { nc_line("cache"); return 12345; }

int main(void)
{
    /* Keep the system DLL resident while testing the loader's own references. */
    HMODULE resident = LoadLibraryW(L"opengl32.dll");
    if (!resident) return 1;
#ifdef NC_NATIVE
    nc_bind_import("KERNEL32.dll","LoadLibraryW",LoadLibraryW);
    nc_bind_import("KERNEL32.dll","GetProcAddress",GetProcAddress);
    nc_bind_import("KERNEL32.dll","FreeLibrary",FreeLibrary);
    nc_bind_import("SDL2.dll","SDL_SetRelativeMouseMode",SDL_SetRelativeMouseMode);
#endif
    nc_map_image();
    REPLACE(0x1400A6700,gl_initialize,initialize);
    REPLACE(0x14013D1B0,renderer_allocate_targets,allocate);
    REPLACE(0x14014B2A0,renderer_cache_shader_bindings,cache);
    for (scenario=0;scenario<nc_cases(64);++scenario) {
        SR_GLOBAL(uint64_t,0x144980D88ULL) = 99;
        SR_GLOBAL(uint64_t,0x144980D90ULL) = 0;
        SR_GLOBAL(int,0x183EBFD5CULL) = scenario&1;
#ifdef NC_NATIVE
        int init = ((int (*)(void))NC_ADDR(0x1400A6670))();
        int64_t restored = ((int64_t (*)(void))NC_ADDR(0x14011C730))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_1400A6670(void), sub_14011C730(int64_t,int64_t,int64_t);
        int init = sub_1400A6670();
        int64_t restored = sub_14011C730(0,0,0);
#else
        int init = gl_initialize_windows();
        int64_t restored = renderer_restore_targets();
#endif
        nc_line("result %d %lld %u %d",init,(long long)restored,
                SR_GLOBAL(uint64_t,0x144980D88ULL)!=0,SR_GLOBAL(uint64_t,0x144980D90ULL)!=0);
    }
    FreeLibrary(resident);
    return 0;
}

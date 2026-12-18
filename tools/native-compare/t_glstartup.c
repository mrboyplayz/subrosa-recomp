// NC_WRAPPERS: 140091880 140091BA0 14009E070 1400A6700 14010E030
/* Record loader calls, OpenGL state, and the allocation path for extensions. */
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "gl_loader.h"
#include "gl_proc.h"
#include "memory.h"
#include "nc.h"

#define SLOT(type, address) (*(type *)NC_ADDR(address))
#define EXT_COUNT SR_GLOBAL(int, 0x144980DA8ULL)
#define EXT_LIST SR_GLOBAL(char **, 0x144980DB0ULL)
#define EXT_TEXT SR_GLOBAL(const char *, 0x144980DA0ULL)
#define LOADER_MAJOR SR_GLOBAL(int, 0x144980D98ULL)
#define CLIP_FLAG SLOT(int, 0x14040488C)
#define QUERY_SLOT SLOT(uintptr_t, 0x140302FA8)
#define MODULE SR_GLOBAL(uintptr_t, 0x144980D88ULL)
#define HOOK SR_GLOBAL(uintptr_t, 0x144980D90ULL)

#ifdef NC_NATIVE
#define read_version() ((uint32_t (*)(void))NC_ADDR(0x140091880))()
#define find_clip() ((int (*)(void))NC_ADDR(0x140091BA0))()
#define read_extensions() ((int (*)(void))NC_ADDR(0x14009E070))()
#define initialize(r) ((int (*)(GlResolver))NC_ADDR(0x1400A6700))(r)
#define open_module() ((int (*)(void))NC_ADDR(0x14010E030))()
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_140091880(void), sub_140091BA0(void), sub_14009E070(void);
long long sub_1400A6700(long long (*)(char *)), sr_gl_resolve_proc_loader(void);
#define read_version() ((uint32_t)sub_140091880())
#define find_clip() ((int)sub_140091BA0())
#define read_extensions() ((int)sub_14009E070())
#define initialize(r) ((int)sub_1400A6700((long long (*)(char *))(r)))
#define open_module() ((int)sr_gl_resolve_proc_loader())
#else
#define read_version gl_read_version
#define find_clip gl_find_clip_control
#define read_extensions gl_read_extensions
#define initialize gl_initialize
#define open_module gl_proc_open_module
#endif

static char version[64];
static const char *version_text, *legacy_text;
static const char *indexed[4];
static const char *const extension_cases[] = {
    "", "GL_ARB_clip_control", "GL_ARB_clip_control GL_other", "GL_other GL_ARB_clip_control",
    "abcGL_ARB_clip_control GL_other", "GL_ARB_clip_control2", "GL_ARB_clip_control GL_ARB_clip_control2",
    "GL_ARB_clip_control2 GL_ARB_clip_control", "GL_others",
};
static char *table[4];
static char strings[4][100];
static int requested_extensions, alloc_calls, fail_malloc_at, fail_realloc, no_resolver;
static uint64_t call_hash;
static unsigned call_count;
static int recording;

static void record(unsigned kind, uint64_t a, uint64_t b)
{
    if (!recording) return;
    call_count++;
    call_hash = call_hash * 1000003u + kind;
    call_hash = call_hash * 1000003u + a;
    call_hash = call_hash * 1000003u + b;
}

static const char *query(unsigned name)
{
    record(1, name, 0);
    return name == 0x1F02 ? version_text : legacy_text;
}

static const char *query_index(unsigned name, unsigned index)
{
    record(2, name, index);
    return indexed[index];
}

static void query_integer(unsigned name, int *value)
{
    record(3, name, 0);
    *value = requested_extensions;
}

static int pointer_id(const void *ptr)
{
    if (!ptr) return 0;
    if (ptr == table) return 1;
    for (int i = 0; i < 4; i++)
        if (ptr == strings[i]) return i + 2;
    return -1;
}

static long long record_realloc(long long old, long long bytes)
{
    record(4, pointer_id((const void *)(uintptr_t)old), bytes);
    return fail_realloc ? 0 : (long long)(uintptr_t)table;
}

static long long record_malloc(unsigned long long bytes)
{
    int index = alloc_calls++;
    record(5, bytes, 0);
    return index == fail_malloc_at ? 0 : (long long)(uintptr_t)strings[index];
}

static void record_free(void *ptr)
{
    int id = pointer_id(ptr);
    if (id >= 0)
        record(6, id, 0);
}

#ifndef NC_NATIVE
long long j__realloc_base_sr(long long old, long long bytes) { return record_realloc(old, bytes); }
long long sr_path_malloc(unsigned long long bytes) { return record_malloc(bytes); }
void free(void *ptr) { record_free(ptr); }
#endif

static long long resolve(const char *name)
{
    uint64_t hash = nc_hash(name, strlen(name));
    record(9, hash, 0);
    if (!strcmp(name, "glGetString")) return no_resolver ? 0 : (long long)(uintptr_t)query;
    if (!strcmp(name, "glGetStringi")) return (long long)(uintptr_t)query_index;
    if (!strcmp(name, "glGetIntegerv")) return (long long)(uintptr_t)query_integer;
    return hash % 11 ? (long long)(hash & 0x7FFFFFFFu) : 0;
}

static void report(int n, int kind, uint32_t result)
{
    SLOT(uintptr_t, 0x140302FA0) = 0;
    QUERY_SLOT = 0;
    SLOT(uintptr_t, 0x1404046B0) = 0;
    nc_line("case %d kind%d result%u calls%u trace%016llx", n, kind, result, call_count, (unsigned long long)call_hash);
    nc_line("state %d %d %d %d ext%d list%d legacy%d clip%d module%llx hook%llx",
            SLOT(int, 0x140404A68), SR_GLOBAL(int, 0x140404A6CULL), LOADER_MAJOR,
            SR_GLOBAL(int, 0x144980D9CULL), EXT_COUNT, pointer_id(EXT_LIST), EXT_TEXT != NULL,
            CLIP_FLAG, (unsigned long long)MODULE, (unsigned long long)HOOK);
    nc_line("slots %016llx %016llx %016llx bytes %016llx",
            (unsigned long long)nc_hash(NC_ADDR(0x140302F40), 0xC0),
            (unsigned long long)nc_hash(NC_ADDR(0x140404000), 0xA70),
            (unsigned long long)nc_hash(NC_ADDR(0x144980CB0), 0xD8),
            (unsigned long long)nc_hash(strings, sizeof strings));
    nc_line("table %d %d %d %d", pointer_id(table[0]), pointer_id(table[1]),
            pointer_id(table[2]), pointer_id(table[3]));
}

#ifdef NC_NATIVE
static int scan_version(const char *input, const char *format, int *major, int *minor)
{
    return sscanf(input, format, major, minor);
}
#endif

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
#ifdef NC_NATIVE
    nc_bind_import("KERNEL32.dll", "LoadLibraryW", (void *)LoadLibraryW);
    nc_bind_import("KERNEL32.dll", "GetProcAddress", (void *)GetProcAddress);
#endif
    nc_map_image();
#ifdef NC_NATIVE
    nc_redirect(0x14015B0D0, (void *)scan_version);
    nc_redirect(0x14025A0BC, (void *)record_realloc);
    nc_redirect(0x140253F60, (void *)record_malloc);
    nc_redirect(0x14023ACE4, (void *)record_free);
#endif
    nc_save(NC_ADDR(0x140302F40), 0xC0);
    nc_save(NC_ADDR(0x140404000), 0xA70);
    nc_save(NC_ADDR(0x144980CB0), 0x110);
    for (int n = 0; n < nc_cases(1000); n++) {
        static const char *prefixes[] = {"", "OpenGL ES ", "OpenGL ES-CL ", "OpenGL ES-CM "};
        nc_seed(n * 331u + 7);
        nc_restore();
        unsigned k = sizeof extension_cases / sizeof extension_cases[0];
        int kind = n % 5;
        int major = n % 11 == 0 ? -1 : (int)nc_rand_below(6);
        int minor = (int)nc_rand_below(10) - 2;
        snprintf(version, sizeof version, "%s%d.%d Vendor", prefixes[nc_rand_below(4)], major, minor);
        version_text = n % 17 == 0 ? NULL : version;
        legacy_text = n % 13 == 0 ? NULL : extension_cases[nc_rand_below(k)];
        for (int i = 0; i < 4; i++)
            indexed[i] = extension_cases[nc_rand_below(k)];
        requested_extensions = (int)nc_rand_below(5);
        fail_malloc_at = n % 6 == 0 ? (int)nc_rand_below(4) : -1;
        fail_realloc = n % 7 == 0;
        no_resolver = n % 19 == 0;
        alloc_calls = 0;
        memset(table, 0, sizeof table);
        memset(strings, 0x5A, sizeof strings);
        EXT_COUNT = (int)nc_rand_below(5);
        EXT_LIST = n % 3 == 0 ? table : NULL;
        EXT_TEXT = NULL;
        LOADER_MAJOR = n % 2 ? 2 : 3;
        CLIP_FLAG = 42;
        MODULE = 0x403000;
        HOOK = 0x404000;
        QUERY_SLOT = (uintptr_t)query;
        SLOT(uintptr_t, 0x140302FA0) = (uintptr_t)query_integer;
        SLOT(uintptr_t, 0x1404046B0) = (uintptr_t)query_index;
        call_count = 0;
        call_hash = 0;
        recording = 1;
        uint32_t result;
        switch (kind) {
        case 0: result = read_version(); break;
        case 1: result = find_clip(); break;
        case 2: result = read_extensions(); break;
        case 3: result = initialize(resolve); break;
        default:
            result = open_module();
            MODULE = MODULE == (uintptr_t)GetModuleHandleW(L"opengl32.dll");
            HOOK = HOOK == (uintptr_t)GetProcAddress(GetModuleHandleW(L"opengl32.dll"), "wglGetProcAddress");
            break;
        }
        recording = 0;
        report(n, kind, result);
    }
    return 0;
}

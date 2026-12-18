#include "shared_client.h"
#include "../engine/gl_loader.h"
#include "../engine/gl_proc.h"

#include "../engine/area_bounds.h"
#include "../engine/net_bits.h"
#include "../engine/physics_kernels.h"

//----- (00000001400A6700) ----------------------------------------------------
__int64            sub_1400A6700(__int64 (           *a1)(     char *))
{
  return gl_initialize((GlResolver)a1);
}

//----- (00000001400E3BC0) ----------------------------------------------------
void            sub_1400E3BC0(__int64 (           *a1)(     char *))
{
    extern void gl_load_1_0(long long (*resolve)(const char *));
    gl_load_1_0((long long (*)(const char *))a1);
}

//----- (00000001400E3EE0) ----------------------------------------------------
void            sub_1400E3EE0(__int64 (           *a1)(     char *))
{
    extern void gl_load_1_1(long long (*resolve)(const char *));
    gl_load_1_1((long long (*)(const char *))a1);
}

//----- (00000001400E3FD0) ----------------------------------------------------
void            sub_1400E3FD0(__int64 (           *a1)(     char *))
{
    extern void gl_load_1_2(long long (*resolve)(const char *));
    gl_load_1_2((long long (*)(const char *))a1);
}

//----- (00000001400E4030) ----------------------------------------------------
void            sub_1400E4030(__int64 (           *a1)(     char *))
{
    extern void gl_load_1_3(long long (*resolve)(const char *));
    gl_load_1_3((long long (*)(const char *))a1);
}

//----- (00000001400E40E0) ----------------------------------------------------
void            sub_1400E40E0(__int64 (           *a1)(     char *))
{
    extern void gl_load_1_4(long long (*resolve)(const char *));
    gl_load_1_4((long long (*)(const char *))a1);
}

//----- (00000001400E4190) ----------------------------------------------------
void            sub_1400E4190(__int64 (           *a1)(     char *))
{
    extern void gl_load_1_5(long long (*resolve)(const char *));
    gl_load_1_5((long long (*)(const char *))a1);
}

//----- (00000001400E42E0) ----------------------------------------------------
void            sub_1400E42E0(__int64 (           *a1)(     char *))
{
    extern void gl_load_2_0(long long (*resolve)(const char *));
    gl_load_2_0((long long (*)(const char *))a1);
}

//----- (00000001400E48D0) ----------------------------------------------------
void            sub_1400E48D0(__int64 (           *a1)(     char *))
{
    extern void gl_load_2_1(long long (*resolve)(const char *));
    gl_load_2_1((long long (*)(const char *))a1);
}

//----- (00000001400E4950) ----------------------------------------------------
void            sub_1400E4950(__int64 (           *a1)(     char *))
{
    extern void gl_load_3_0(long long (*resolve)(const char *));
    gl_load_3_0((long long (*)(const char *))a1);
}

//----- (00000001400E4EB0) ----------------------------------------------------
void            sub_1400E4EB0(__int64 (           *a1)(     char *))
{
    extern void gl_load_3_1(long long (*resolve)(const char *));
    gl_load_3_1((long long (*)(const char *))a1);
}

//----- (00000001400E4FC0) ----------------------------------------------------
void            sub_1400E4FC0(__int64 (           *a1)(     char *))
{
    extern void gl_load_3_2(long long (*resolve)(const char *));
    gl_load_3_2((long long (*)(const char *))a1);
}

//----- (00000001400E5110) ----------------------------------------------------
void            sub_1400E5110(__int64 (           *a1)(     char *))
{
    extern void gl_load_3_3(long long (*resolve)(const char *));
    gl_load_3_3((long long (*)(const char *))a1);
}

//----- (000000014010E030) ----------------------------------------------------
__int64 sr_gl_resolve_proc_loader()
{
  return gl_proc_open_module();
}

// 14026E2F8: invalid function type 'HMODULE (__stdcall *LoadLibraryW)(LPCWSTR lpLibFileName)' has been ignored
// 14026E300: invalid function type 'FARPROC (__stdcall *GetProcAddress)(HMODULE hModule, LPCSTR lpProcName)' has been ignored


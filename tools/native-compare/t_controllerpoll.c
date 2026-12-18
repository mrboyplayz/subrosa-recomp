// NC_WRAPPERS: 140144700 14003A0F0
#include "nc.h"
#include "controller_poll.h"
#include <string.h>
static int step, updates;

void *SDL_RWFromFile(const char *name,const char *mode) { nc_line("file %s %s",name,mode); return (void *)17; }
int SDL_GameControllerAddMappingsFromRW(void *rw,int close) { nc_line("map %d %d",(int)(uintptr_t)rw,close); return 1; }
int SDL_JoystickEventState(int value) { nc_line("events %d",value); return 0; }
void SDL_JoystickUpdate(void) { updates++; }
int SDL_NumJoysticks(void) { return step%13 ? step%6 : 33; }
int SDL_IsGameController(int i) { return i&1; }
void *SDL_GameControllerOpen(int i) { return step%7 ? (void *)(uintptr_t)(201+i) : NULL; }
void *SDL_GameControllerGetJoystick(void *c) { return (void *)((uintptr_t)c-100); }
void *SDL_JoystickOpen(int i) { return step%9 ? (void *)(uintptr_t)(101+i) : NULL; }
int SDL_JoystickInstanceID(void *p) { return (int)(uintptr_t)p-101 + step%3; }
const char *SDL_JoystickNameForIndex(int i) { return i&1 ? "controller" : "joystick"; }
int SDL_JoystickNumAxes(void *p) { return 4; }
int SDL_JoystickNumButtons(void *p) { return 11; }
int SDL_JoystickNumHats(void *p) { return 2; }
int SDL_JoystickGetAttached(void *p) { return !!p; }
int SDL_GameControllerGetAttached(void *p) { return !!p; }
int16_t SDL_JoystickGetAxis(void *p,int i) { return step*527+i*7153+(int)(uintptr_t)p; }
int16_t SDL_GameControllerGetAxis(void *p,int i) { return -step*971+i*5; }
unsigned char SDL_JoystickGetButton(void *p,int i) { return (i+step)&3; }
unsigned char SDL_GameControllerGetButton(void *p,int i) { return (i^step)&1; }
unsigned char SDL_JoystickGetHat(void *p,int i) { return (step+i)&15; }
static unsigned digest(void *data, int bytes)
{
    unsigned value=0;
    for (int i=0; i<bytes; ++i)
        value=value*33+((unsigned char *)data)[i];
    return value;
}
int main(void)
{
#ifdef NC_NATIVE
#define BIND(name) nc_bind_import("SDL2.dll",#name,name)
    BIND(SDL_RWFromFile);
    BIND(SDL_GameControllerAddMappingsFromRW);
    BIND(SDL_JoystickEventState);
    BIND(SDL_JoystickUpdate);
    BIND(SDL_NumJoysticks);
    BIND(SDL_IsGameController);
    BIND(SDL_GameControllerOpen);
    BIND(SDL_GameControllerGetJoystick);
    BIND(SDL_JoystickOpen);
    BIND(SDL_JoystickInstanceID);
    BIND(SDL_JoystickNameForIndex);
    BIND(SDL_JoystickNumAxes);
    BIND(SDL_JoystickNumButtons);
    BIND(SDL_JoystickNumHats);
    BIND(SDL_JoystickGetAttached);
    BIND(SDL_GameControllerGetAttached);
    BIND(SDL_JoystickGetAxis);
    BIND(SDL_GameControllerGetAxis);
    BIND(SDL_JoystickGetButton);
    BIND(SDL_GameControllerGetButton);
    BIND(SDL_JoystickGetHat);
#endif
    nc_map_image();
    for (step=0; step<nc_cases(1000); ++step) {
        controller_enabled=step%17;
        for (int i=0; i<32; ++i) {
            ControllerState *s=controller_current+i;
            memset(s,(step+i)&255,sizeof *s);
            s->axes=step%7;
            s->buttons=step%17;
            s->hats=step%4;
            joystick_handles[i]=(step+i)%4 ? (void *)(uintptr_t)(101+i) : NULL;
            controller_handles[i]=i&1 ? (void *)(uintptr_t)(201+i) : NULL;
        }
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x14003A0F0))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern void sub_14003A0F0(void);
        sub_14003A0F0();
#else
        controller_poll();
#endif
        if (step%3 == 0) {
#ifdef NC_NATIVE
            ((void (*)(void))NC_ADDR(0x140144700))();
#elif defined(NC_CLIENT_WRAPPERS)
            extern void sub_140144700(void);
            sub_140144700();
#else
            controller_initialize();
#endif
        }
        nc_line("%d %d %x %x %x",updates,joystick_count,digest(controller_previous,32*496),
                digest(controller_current,32*496),digest(controller_handles,512));
    }
    return 0;
}

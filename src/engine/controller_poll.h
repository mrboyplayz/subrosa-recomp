#ifndef SR_CONTROLLER_POLL_H
#define SR_CONTROLLER_POLL_H
#include "memory.h"
#include <stddef.h>

typedef struct ControllerState {
    int present;
    int reserved[5];
    int axes;
    float axis[16];
    int buttons;
    int button[32];
    int hats;
    int direction[8][4];
    char name[140];
} ControllerState;
_Static_assert(sizeof(ControllerState) == 496, "joystick state stride");

#define controller_enabled SR_GLOBAL(int, 0x182A7D020ULL)
#define controller_previous (&SR_GLOBAL(ControllerState, 0x184393D40ULL))
#define controller_current (&SR_GLOBAL(ControllerState, 0x184397B40ULL))
#define controller_handles (&SR_GLOBAL(void *, 0x18439B960ULL))
#define joystick_handles (&SR_GLOBAL(void *, 0x18439BA60ULL))
#define joystick_count SR_GLOBAL(int, 0x18439BB60ULL)

void controller_poll(void);
void controller_initialize(void);
void controller_vehicle_input(int player);
#endif

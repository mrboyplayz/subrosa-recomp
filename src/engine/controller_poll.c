#include "frame.h"
#include <math.h>
#include "controller_poll.h"
#include <string.h>

extern int SDL_NumJoysticks(void);
extern int SDL_IsGameController(int);
extern void * SDL_GameControllerOpen(int);
extern void * SDL_GameControllerGetJoystick(void *);
extern int SDL_JoystickInstanceID(void *);
extern const char * SDL_JoystickNameForIndex(int);
extern void * SDL_JoystickOpen(int);
extern int SDL_JoystickNumAxes(void *);
extern int SDL_JoystickNumButtons(void *);
extern int SDL_JoystickNumHats(void *);
extern int SDL_JoystickGetAttached(void *);
extern void SDL_JoystickUpdate(void);
extern int16_t SDL_JoystickGetAxis(void *, int);
extern unsigned char SDL_JoystickGetHat(void *, int);
extern unsigned char SDL_JoystickGetButton(void *, int);
extern int SDL_GameControllerGetAttached(void *);
extern int16_t SDL_GameControllerGetAxis(void *, int);
extern unsigned char SDL_GameControllerGetButton(void *, int);

static ControllerState *instance_state(void *joystick)
{
    int id = SDL_JoystickInstanceID(joystick);
    return controller_current + (id > 31 ? 31 : id);
}

static void open_device(int index)
{
    int mapped = SDL_IsGameController(index);
    if (mapped) {
        void *controller = controller_handles[index] = SDL_GameControllerOpen(index);
        if (!controller)
            return;
        joystick_handles[index] = SDL_GameControllerGetJoystick(controller);
    } else {
        joystick_handles[index] = SDL_JoystickOpen(index);
        if (!joystick_handles[index])
            return;
    }
    void *joystick = joystick_handles[index];
    ControllerState *state = instance_state(joystick);
    strcpy(state->name, SDL_JoystickNameForIndex(index));
    state->axes = mapped ? 6 : SDL_JoystickNumAxes(joystick);
    state->buttons = mapped ? 16 : SDL_JoystickNumButtons(joystick);
    state->hats = mapped ? 0 : SDL_JoystickNumHats(joystick);
    state->present = 1;
}

static void poll_device(int index)
{
    void *joystick = joystick_handles[index];
    ControllerState *state = instance_state(joystick);
    void *controller = controller_handles[index];
    int mapped = SDL_GameControllerGetAttached(controller);
    for (int i = 0; i < state->axes; ++i) {
        int16_t value = mapped ? SDL_GameControllerGetAxis(controller, i) : SDL_JoystickGetAxis(joystick, i);
        state->axis[i] = value / 32768.f;
    }
    for (int i = 0; i < state->buttons; ++i)
        state->button[i] = mapped ? SDL_GameControllerGetButton(controller, i) : SDL_JoystickGetButton(joystick, i);
    if (mapped)
        return;

    /* The native hat loop uses the enumeration index, even after a reconnect. */
    ControllerState *device = controller_current + index;
    for (int i = 0; i < device->hats; ++i) {
        int value = SDL_JoystickGetHat(joystick, i);
        int *direction = device->direction[i];
        direction[0] = value == 1 || value == 3 || value == 9;
        direction[1] = value == 4 || value == 6 || value == 12;
        direction[2] = value == 8 || value == 9 || value == 12;
        direction[3] = value == 2 || value == 3 || value == 6;
    }
}

/* 0x14003A0F0 */
void controller_poll(void)
{
    if (!controller_enabled)
        return;
    memcpy(controller_previous, controller_current, 32 * sizeof(ControllerState));
    SDL_JoystickUpdate();
    joystick_count = SDL_NumJoysticks();
    for (int index = 0; index < joystick_count && index < 32; ++index) {
        if (SDL_JoystickGetAttached(joystick_handles[index]))
            poll_device(index);
        else
            open_device(index);
    }
}

extern void *SDL_RWFromFile(const char *, const char *);
extern int SDL_GameControllerAddMappingsFromRW(void *, int);
extern int SDL_JoystickEventState(int);

/* 0x140144700 */
void controller_initialize(void)
{
    SDL_GameControllerAddMappingsFromRW(SDL_RWFromFile("gamecontrollerdb.txt", "rb"), 1);
    for (int i = 0; i < 32; ++i)
        controller_current[i].present = 0;
    joystick_count = SDL_NumJoysticks();
    for (int i = 0; i < joystick_count && i < 32; ++i)
        open_device(i);
    SDL_JoystickEventState(0);
}


extern int64_t sub_1400A2C00(int, int);
extern int64_t sub_1400A2DC0(int, unsigned);
extern void sub_14009EA20(int, int);

typedef struct VehicleInput {
    float view_x, steer, view_y, throttle, yaw, pitch;
    unsigned reserved[26];
    unsigned flags, unused[3];
    int view_mode, active;
    float target_zoom, zoom;
} VehicleInput;
_Static_assert(offsetof(VehicleInput, flags) == 128, "vehicle input flags");
#define key_at(address) SR_GLOBAL(unsigned char, address)
#define item_kind(i) SR_GLOBAL(int, 0x182BBB194ULL + 7040LL*(i))

static float clamp_input(float value, float low, float high)
{
    return value < low ? low : value > high ? high : value;
}

static void keyboard_input(VehicleInput *in, int player, int item)
{
    if (key_at(0x183F7C97AULL))
        in->throttle += .03125f;
    else if (key_at(0x183F7C976ULL))
        in->throttle -= .03125f;
    else if (in->throttle <= -.125f)
        in->throttle += .125f;
    else if (in->throttle >= .125f)
        in->throttle -= .125f;
    else
        in->throttle = 0;

    float steer = in->steer;
    if (key_at(0x183F7C964ULL))
        steer = steer <= -.721875f ? -.75f : steer-.028125001f;
    else if (steer < 0)
        steer = steer < -.0375f ? steer+.0375f : 0;
    if (key_at(0x183F7C967ULL))
        steer = steer >= .721875f ? .75f : steer+.028125001f;
    else if (steer > 0)
        steer = steer > .0375f ? steer-.0375f : 0;
    in->steer = steer;
    if (key_at(0x183F7C98CULL)) in->flags |= 4;
    if (key_at(0x183F7CA40ULL)) in->flags |= 8;
    if (key_at(0x183F7CA41ULL)) in->flags |= 16;
    if (item != -1 && item_kind(item) == 25 && SR_GLOBAL(int, 0x182BBB3FCULL + 7040LL*item) == 1)
        sub_1400A2DC0(player, item);
    if (key_at(0x183F7C968ULL)) in->flags |= 0x800;
    if (key_at(0x183F7C975ULL)) in->flags |= 0x1000;
    if (key_at(0x183F7C969ULL)) in->flags |= 0x2000;
    if (key_at(0x183F7C9ACULL)) in->flags |= 0x40000;
}

static void gamepad_input(VehicleInput *in)
{
    ControllerState *pad = controller_current;
    double axis = pad->axis[0];
    in->steer = (float)(fabs(axis)*axis*.75);
    in->throttle = pad->axis[5]-pad->axis[4];
    in->yaw += (pad->axis[2]*2.3561944901925-in->yaw)*.0625;
    in->pitch += (pad->axis[3]*2.3561944901925-in->pitch)*.0625;
    if (pad->button[1])
        in->flags |= 4;
    if (pad->button[2] && !controller_previous->button[2])
        in->view_mode = -1;
    if (pad->button[0] && !controller_previous->button[0])
        in->view_mode = 0;
    if (in->view_mode == 0 || in->view_mode == -1) {
        in->view_x = 2;
        in->view_y = in->view_mode == 0 ? -1 : 1;
    }
}

/* 0x1400A0EB0 */
void controller_vehicle_input(int player)
{
    int64_t base = 14388LL*player;
    VehicleInput *in = &SR_GLOBAL(VehicleInput, 0x151620D00ULL + base);
    in->flags = 0;
    if (SR_GLOBAL(int, 0x18329CC24ULL))
        return;
    int human = SR_GLOBAL(int, 0x151620CFCULL + base);
    if (human == -1 || SR_GLOBAL(int, 0x18329E330ULL + 28664LL*human) == -1)
        return;
    int *hand = &SR_GLOBAL(int, 0x1832A4DD8ULL + 28664LL*human);
    int item = hand[0] > 0 ? hand[1] : -1;
    in->active = 1;
    if (SR_GLOBAL(int, 0x151620DBCULL + base) != 2) {
        in->yaw = in->pitch = 0;
        in->view_x = 2;
        in->view_y = -1;
    }
    if (item != -1 && item_kind(item) == 18)
        sub_1400A2C00(player, item);
    else
        in->target_zoom += SR_GLOBAL(int, 0x160FC481CULL)*.125f;
    in->target_zoom = clamp_input(in->target_zoom, 0, .625f);
    in->zoom += (in->target_zoom-in->zoom)*.0625f;
    float dx = SR_GLOBAL(float, 0x183F7C6C8ULL), dy = SR_GLOBAL(float, 0x183F7C6CCULL);
    if (!SR_GLOBAL(int, 0x183F7C754ULL)) {
        float scale = 1-in->zoom;
        in->yaw += dx*scale/512;
        float delta = dy*scale/512;
        in->pitch += SR_GLOBAL(int, 0x151E46198ULL) ? -delta : delta;
        in->view_x = in->view_x < .5f ? 0 : in->view_x < 1.5f ? 1 : 2;
        in->view_y = in->view_y < -.375f ? -1 : in->view_y > .375f ? 1 : 0;
    } else {
        in->view_x = clamp_input(in->view_x+dx*(1.f/150), -.125f, 2.125f);
        in->view_y = clamp_input(in->view_y+dy*(1.f/150), -1, 1);
        in->flags |= 2;
    }
    in->yaw = clamp_input(in->yaw, -0x1.921fb6p+1f, 0x1.921fb6p+1f);
    in->pitch = clamp_input(in->pitch, -0x1.921fb6p+0f, 0x1.921fb6p+0f);
    if (!SR_GLOBAL(int, 0x18329B180ULL))
        keyboard_input(in, player, item);
    if (toggle_183f7c2fc)
        gamepad_input(in);
    sub_14009EA20(player, human);
    in->throttle = clamp_input(in->throttle, -1, 1);
}

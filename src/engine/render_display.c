#include "memory.h"
#include "gl.h"
#include "render_display.h"

/* SDL 2's display mode layout, including the driver's pointer. */
typedef struct DisplayMode {
    uint32_t format;
    int width, height, refresh_rate;
    void *driver_data;
} DisplayMode;

extern int SDL_GetNumDisplayModes(int display);
extern int SDL_GetDisplayMode(int display, int mode, DisplayMode *out);

#define display_modes (&SR_GLOBAL(int32_t, 0x18416CD00ULL))
#define display_mode_count SR_GLOBAL(int32_t, 0x184393D30ULL)

/* Collect modes by width, updating the height on a match, then append the 1024x640 fallback. 0x1400E3AB0 */
uint32_t render_display_modes_init(void)
{
    int count = SDL_GetNumDisplayModes(0);
    int mode = 0;
    while (mode < count) {
        if (mode < 512) {
            DisplayMode mode_info = {0};
            SDL_GetDisplayMode(0, mode, &mode_info);
            int width = mode_info.width;
            int height = mode_info.height;
            int32_t records = display_mode_count;
            int i = 0;
            while (i < records) {
                int32_t *record = display_modes + 3 * i;
                if (record[0] == width) {
                    record[1] = height;
                    if (height != 0)
                        break;
                }
                ++i;
            }
            if (i == records) {
                display_modes[3 * records] = width;
                display_modes[3 * records + 1] = height;
                display_modes[3 * records + 2] = 32;
                display_mode_count = records + 1;
            }
        }
        ++mode;
        count = SDL_GetNumDisplayModes(0);
    }
    int32_t records = display_mode_count;
    display_modes[3 * records] = 1024;
    display_modes[3 * records + 1] = 640;
    display_modes[3 * records + 2] = 32;
    display_mode_count = records + 1;
    return (uint32_t)count;
}

extern long long crt_fopen(const char *path, const char *mode);
extern long long crt_fclose(long long file);
/* The native entry at 0x14020CE0C writes the header fields. */
extern unsigned long long screenshot_write(const void *data, long long size, long long count, long long file)
    __asm__("crt_fread");
extern long long screenshot_put_byte(int byte, long long file) __asm__("sub_14020BCA8");

/* 0x1400FB4D0. Save a fixed-size capture of the back buffer as a 24-bit TGA. */
void render_display_capture_tga(void)
{
    enum { WIDTH = 512, HEIGHT = 512 };
    static const uint8_t header[] = {
        0, 0, 2,     /* uncompressed true-color image */
        0, 0, 0, 0, 0,
        0, 0, 0, 0, /* origin */
        0, 2, 0, 2, /* width and height */
        24, 0,
    };
    static const uint8_t field_sizes[] = {1, 1, 1, 2, 2, 1, 2, 2, 2, 2, 1, 1};
    uint32_t *pixels = &SR_GLOBAL(uint32_t, 0x1839A3100ULL);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, WIDTH, HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    long long file = crt_fopen("scsht000.tga", "wb");
    if (!file)
        return;
    const uint8_t *field = header;
    for (size_t i = 0; i < sizeof field_sizes; i++) {
        screenshot_write(field, field_sizes[i], 1, file);
        field += field_sizes[i];
    }
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        uint32_t rgba = pixels[i];
        screenshot_put_byte((rgba >> 16) & 255u, file);
        screenshot_put_byte((rgba >> 8) & 255u, file);
        screenshot_put_byte(rgba & 255u, file);
    }
    crt_fclose(file);
}

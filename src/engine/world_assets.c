#include "world_assets.h"
#include "atlas_create.h"
#include "audio_voice.h"
#include "crt.h"
#include "gl.h"
#include "gpu_buffers.h"
#include "model_draw.h"
#include "render_maps.h"
#include "render_targets.h"
#include "render_texture_arrays.h"
#include "shader_bindings.h"
#include "texture_atlas_pack.h"
#include "texture_solid.h"
#include <stdio.h>
#include <string.h>

extern char slot_glGenFramebuffers[] __asm__("glGenFramebuffers");
extern char slot_glGenRenderbuffers[] __asm__("glGenRenderbuffers");
#define glGenFramebuffers SR_GL_SLOT(slot_glGenFramebuffers, void (*)(GLsizei, GLuint *))
#define glGenRenderbuffers SR_GL_SLOT(slot_glGenRenderbuffers, void (*)(GLsizei, GLuint *))
#define glTexParameterf SR_GL_STATE_SLOT(0x144980CF0ULL, void (*)(GLenum, GLenum, GLfloat))
#define word(a) SR_GLOBAL(int, a##ULL)
#define object(a) SR_GLOBAL(unsigned, a##ULL)
#define buffer_count word(0x183E977A0)
#define buffer_objects (&object(0x183E9B0C0))

enum { GL_REPEAT = 0x2901, GL_CLAMP_TO_EDGE = 0x812f, GL_LINEAR = 0x2601,
       GL_NEAREST = 0x2600, GL_LINEAR_MIPMAP_LINEAR = 0x2703 };
extern uint32_t math_seed_random(uint32_t seed);
extern void asset_load_character_cmc_candidate(int, char *);
extern void sr_audio_generate_synth_sound(signed int sound_id, float sound_gain);
extern int64_t sub_140002D00(float *, float, float, float);
extern void sub_14004E6E0(int, float, float, float);
extern double sub_14004EB60(int, int, int);
extern void sub_14004FDB0(int);
extern double sub_140050280(int, float, float, float);
extern double sub_1400504C0(int, float, float, float);
extern double sub_140052240(int, int, double);
extern double sub_1400555C0(int, int64_t, double, float, float);
extern void sub_1400561C0(int);
extern double sub_14005B840(int, int);
extern void sub_140061A60(int, signed int);
extern double sub_1400636E0(int, int);
extern double sub_140064FF0(int, int);
extern double sub_140066EE0(int, float, double, float);
extern void sub_14009B1A0(int);
extern int64_t sub_14009C680(int, int);
extern double sub_14009D7A0(int);
extern void sub_1400E9A60(int, int, char *);
extern int64_t sub_1400ED9D0(int, char *, int, unsigned, unsigned, unsigned, unsigned);
extern int64_t sub_1400EDED0(int, char *, int, unsigned, unsigned, unsigned, unsigned, int);
extern int64_t sub_1400EE400(int, int64_t, float);
extern double sub_1400FF3C0(int64_t, int);
extern double sub_1400FF660(int64_t, int);
extern double sub_1400FFAE0(int, float, float, float);
extern double sub_140102ED0(int, int, char *);
extern void sub_14013C920(int64_t, int64_t, double);
extern int64_t sub_14013DCD0(void);
extern double sub_14013F590(int, int);
extern double sub_14013FCD0(int, int);
extern void sub_14018C340(int);
extern int64_t sub_140237448(int64_t *);


static void create_objects(void)
{
    word(0x151E4618C) = 1;
    for (int i = 0; i < 32; ++i) {
        unsigned *shader = &object(0x1515ACFC0) + 60*i;
        shader[0] = glCreateProgram();
        shader[1] = glCreateShader(0x8B31);
        shader[2] = glCreateShader(0x8B30);
        shader[3] = glCreateShader(0x8DD9);
    }
    for (int i = 0; i < 8192; ++i) {
        glGenBuffers(1, buffer_objects+2*i);
        glGenBuffers(1, buffer_objects+2*i+1);
    }
    for (int i = 0; i < 64; ++i) {
        unsigned *pair = &object(0x183E990C0) + 2*i;
        glGenFramebuffers(1, pair);
        glGenRenderbuffers(1, pair+1);
    }
}

static void voice_buffers(void)
{
    for (int i = 0; i < 8; ++i) {
        int *ring = &word(0x144960AB0) + 8*i;
        ring[0] = 1;
        ring[1] = 0x40000;
        *(float *)(ring+6) = 6;
        crt_free(*(void **)(ring+2));
        void *samples = crt_malloc(0x100000);
        *(void **)(ring+2) = samples;
        memset(samples, 0, 0x100000);
        ring[4] = 3840;
        ring[5] = 0;
    }
    audio_voice_initialize();
}

static void allocate_stream(int id, int bytes)
{
    glBindBuffer(GL_ARRAY_BUFFER, buffer_objects[2*id]);
    glBufferData(GL_ARRAY_BUFFER, bytes, NULL, GL_DYNAMIC_DRAW);
}

static void init_streams(void)
{
    static const int capacities[] = {64,128,128,512,1024,2048,4096};
    int *levels = &word(0x183E9908C);
    for (int i = 0; i < 4; ++i) (&word(0x183E977A4))[i] = i;
    buffer_count = 4;
    for (int i = 0; i < 0x1480/4; ++i) (&word(0x183E977C4))[i] = buffer_count++;
    for (int i = 0; i < 8; ++i) (&word(0x183E98C4C))[i] = buffer_count++;
    for (int i = 0; i < 64; ++i) (&word(0x183E98C8C))[i] = buffer_count++;
    for (int i = 0; i < 7; ++i) {
        int *level = &word(0x1810FF788) + 24582*i;
        int side = (128 >> i) + 3;
        level[0] = capacities[i];
        level[1] = side*side;
        level[2] = level[1]*24;
        levels[i] = buffer_count++;
    }
    word(0x183E98C48) = buffer_count++;
    word(0x183E98C44) = buffer_count++;
    for (int i = 0; i < 3; ++i) (&word(0x183E97744))[i] = i;
    word(0x183E97790) = 3;
    word(0x183E97794) = 4;
    for (int i = 0; i < 10; ++i) (&word(0x183E97750))[i] = 5+i;
    word(0x183E97798) = 15;
    word(0x183E97740) = 16;
    gpu_buffer_pools_init();
    model_build_debug_spheres();
    sub_14013DCD0();
    allocate_stream(word(0x183E98C48), 1572864);
    allocate_stream(word(0x183E98C44), 393216);
    for (int i = 0; i < 7; ++i) {
        int *level = &word(0x1810FF788) + 24582*i;
        allocate_stream(levels[i], level[0]*level[2]);
    }
    allocate_stream(word(0x183E98BC4), 0x200000);
    allocate_stream(word(0x183E98BC8), 0x100000);
    for (int i = 0; i < 256; ++i)
        allocate_stream((&word(0x183E977C4))[(&word(0x183EBBBC4))[i]], 196608);
}

static void vehicle_meshes(void)
{
    for (int i = 0; i < 18; ++i) {
        int a = (&word(0x183EBB0C4))[i], b = (&word(0x183EBB1C4))[i];
        if (i == 8 || i == 12) {
            char *path = i == 8 ? "data/van.tst" : "data/helitest.tst";
            sub_140102ED0(i, a, path);
            sub_140102ED0(i, b, path);
        } else if (i == 17) {
            sub_1400FF660(i, a);
            sub_1400FF660(i, b);
            sub_1400FF3C0((intptr_t)&word(0x1905A2E60), (&word(0x183EBB2C4))[4*i]);
        } else if ((&word(0x192E9A680))[24944*i]) {
            sub_140064FF0(a, i);
            sub_140064FF0(b, i);
        } else {
            sub_140061A60(a, i);
            sub_1400636E0(b, i);
        }
    }
}

static void reset_mesh(void)
{
    word(0x16A7DBDA0) = word(0x16A91BDA8) = 0;
    word(0x16AC43DB0) = word(0x16AD03DB4) = 0;
}

static void finish_mesh(int mesh)
{
    memset(&word(0x16AB13DB0), 0, 24ULL*word(0x16A91BDA8));
    model_finalize_mesh(mesh, 0);
}

/* Some client adapters take the low float lane in a double container. */
static double lane(float value)
{
    double bits = 0;
    memcpy(&bits, &value, sizeof value);
    return bits;
}

static void item_meshes(double context)
{
    sub_1400E9A60(word(0x183EBB6C8), -1, "ak47");
    sub_1400E9A60(word(0x183EBB6D0), -1, "m16");
    sub_1400E9A60(word(0x183EBB6E0), -1, "mp5");
    sub_1400E9A60(word(0x183EBB6CC), -1, "ak47_magazine");
    sub_1400E9A60(word(0x183EBB6D4), -1, "m16_magazine");
    sub_1400E9A60(word(0x183EBB6E4), -1, "mp5_magazine");
    sub_1400E9A60(word(0x183EBB6F4), -1, "9mm_magazine");
    sub_14004EB60(word(0x183EBB6DC), 3, 0);
    sub_140052240(word(0x183EBB6D8), 5, context);
    sub_1400E9A60(word(0x183EBB6F0), -1, "9mm");
    sub_14004E6E0(word(0x183EBB700), 0.3125, 0.09375, 0.25);
    sub_14004E6E0(word(0x183EBB704), 0.3125, 0.09375, 0.25);
    sub_140066EE0(word(0x183EBBAC4), 0.25, lane(0.375f), 0.28125);
    sub_140066EE0(word(0x183EBBAC8), 0.25, lane(0.28125f), 0.28125);
    sub_140066EE0(word(0x183EBBACC), 0.25, lane(0.3125f), 0.234375);
    sub_140066EE0(word(0x183EBBAD0), 0.25, lane(0.234375f), 0.234375);
    for (int i = 0; i < 6; ++i)
        sub_140050280((&word(0x183EBB710))[i], .1171875f, .01953125f, .1171875f);
    sub_140050280(word(0x183EBB6FC), 0.125, 0.0625, 0.125);
    sub_1400561C0(word(0x183EBB730));
    sub_140050280(word(0x183EBB754), 0.03125, 0.28125, 0.03125);
    sub_140050280(word(0x183EBB734), 0.4375, 1.125, 0.03125);
    sub_14013FCD0(39, word(0x183EBB760));
    sub_14013FCD0(39, word(0x183EBB764));
    sub_140050280(
      word(0x183EBB758),
      *(float *)&word(0x182AABF94),
      *(float *)&word(0x182AABF98),
      *(float *)&word(0x182AABF9C));
    sub_140050280(
      word(0x183EBB75C),
      *(float *)&word(0x182AAD364),
      *(float *)&word(0x182AAD368),
      *(float *)&word(0x182AAD36C));
    sub_1400555C0(word(0x183EBB774), 44, lane(0.125f), 0.09375, 0.5);
    reset_mesh();
    sub_140002D00((float[]){0,.4375f,0}, 1,.0625f,.5f);
    for (int i = 0; i < 4; ++i) {
        float x = i == 0 || i == 3 ? -.9375f : .9375f;
        float z = i < 2 ? -.4375f : .4375f;
        sub_140002D00((float[]){x,-.0625f,z}, .0625f,.5f,.0625f);
    }
    finish_mesh(word(0x183EBB768));
    sub_14013FCD0(42, word(0x183EBB76C));
    sub_14013FCD0(43, word(0x183EBB770));
    sub_1400FFAE0(word(0x183EBB708), 0.043945312, 0.03125, 0.10546875);
    sub_1400FFAE0(word(0x183EBB70C), 0.051269531, 0.01171875, 0.12304688);
    sub_140050280(word(0x183EBB738), 0.25, 0.015625, 0.25);
    sub_140050280(word(0x183EBB74C), 0.25, 0.015625, 0.25);
    reset_mesh();
    sub_140002D00((float[]){0,0,-2.5f}, .125f,.03125f,2.5f);
    finish_mesh(word(0x183EBC3DC));
    sub_1400E9A60(word(0x183EBB728), -1, "cellphone");
    sub_1400E9A60(word(0x183EBB72C), -1, "walkietalkie");
    sub_1400E9A60(word(0x183EBB6F8), -1, "grenade");
    sub_1400E9A60(word(0x183EBB750), -1, "soccerball");
    sub_1400504C0(word(0x183EBB748), 0.0625, 0.1875, 0.0625);
    sub_14004FDB0(word(0x183EBB73C));
    sub_14018C340(word(0x183EBC3E4));
    for (int i = 0; i < word(0x1812C2060); ++i)
        sub_14013F590(i, (&word(0x183EBB780))[i]);
    sub_14013FCD0(9, word(0x183EBB6E8));
    sub_14013FCD0(10, word(0x183EBB6EC));
    sub_14013FCD0(45, word(0x183EBB778));
    asset_load_character_cmc_candidate(0, "fcasual1");
    asset_load_character_cmc_candidate(1, "fsuit1");
    asset_load_character_cmc_candidate(2, "fsuit2");
    asset_load_character_cmc_candidate(8, "mcasual1");
    asset_load_character_cmc_candidate(9, "msuit1");
    asset_load_character_cmc_candidate(10, "msuit2");
    asset_load_character_cmc_candidate(16, "fnecktie1");
    asset_load_character_cmc_candidate(18, "mnecktie1");
    asset_load_character_cmc_candidate(20, "fnecklace1");
    asset_load_character_cmc_candidate(21, "fnecklace4");
    asset_load_character_cmc_candidate(22, "mnecklace1");
    asset_load_character_cmc_candidate(23, "mnecklace4");
    reset_mesh();
    for (int i = 0; i < 4; ++i) {
        sub_14004EB60((&word(0x183EBBFC4))[i], i, 0);
        sub_14004EB60((&word(0x183EBC044))[i], i, 1);
    }
    for (int i = 1; i <= 6; ++i)
        sub_14005B840((&word(0x183EBC0C4))[i], i);
    static const char *parts[] = {"fhead","fhair","mhead","mhair"};
    static const int offsets[] = {0,32,16,48};
    for (int group = 0; group < 4; ++group) {
        for (int i = 0; i < (group%2 ? 9 : 5); ++i) {
            char path[32];
            snprintf(path, sizeof path, "%s%d", parts[group], i+1);
            sub_1400E9A60((&word(0x183EBC244))[offsets[group]+i], -1, path);
        }
    }
    reset_mesh();
    sub_140002D00((float[]){0,0,0}, .02f,.02f,.02f);
    finish_mesh(word(0x183EBC350));
}

static uint32_t *new_image(int index, int w, int h)
{
    TextureRecord *t = &texture_records[index];
    t->width = w;
    t->height = h;
    t->levels = 1;
    t->pixel_format = t->internal_format = GL_RGBA;
    t->unknown_28 = 0;
    t->wrap_s = t->wrap_t = GL_CLAMP_TO_EDGE;
    t->filter_mag = t->filter_min = GL_NEAREST;
    crt_free((void *)t->pixels[0]);
    t->pixels[0] = (uintptr_t)crt_malloc(4*w*h);
    return (uint32_t *)t->pixels[0];
}

static void ui_textures(void)
{
    int id = word(0x183EBF170);
    memset(new_image(id, 16, 16), 255, 16*16*4);
    texture_upload(id, 1);

    /* The 32x16 mask starts four bytes before the client float table.
       Read the split data symbols explicitly, with the bottom row first. */
    extern unsigned char unk_1402B2CC4[48], unk_1402B3470[976];
    extern float flt_1402B2CF4[479];
    uint32_t mask[512];
    memcpy(mask, unk_1402B2CC4+44, 4);
    memcpy(mask+1, flt_1402B2CF4, 479*4);
    memcpy(mask+480, unk_1402B3470, 32*4);
    id = word(0x183EBF128);
    uint32_t *pixels = new_image(id, 32, 16);
    for (int i = 0; i < 512; ++i) pixels[i] = mask[i^480] ? UINT32_MAX : 0;
    texture_upload(id, 1);
    renderer_allocate_targets();
    sub_1400ED9D0(word(0x183EBF980), "texture/title.png", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);
    sub_1400ED9D0(word(0x183EBF984), "texture/box.png", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);
    sub_14009B1A0(word(0x183EBFA88));
    atlas_create(2048, 2048);
    word(0x18399EBFC) = texture_atlas_add_image(0, "texture/icon-soccer_ball.png");
    word(0x18399EBC8) = texture_atlas_add_image(0, "texture/icon-disk-white.png");
    word(0x18399EBBC) = texture_atlas_add_image(0, "texture/icon-disk-black.png");
    word(0x18399EBC0) = texture_atlas_add_image(0, "texture/icon-disk-green.png");
    word(0x18399EBC4) = texture_atlas_add_image(0, "texture/icon-disk-blue.png");
    word(0x18399EBCC) = texture_atlas_add_image(0, "texture/icon-disk-gold.png");
    word(0x18399EBD0) = texture_atlas_add_image(0, "texture/icon-disk-red.png");
    word(0x18399EC0C) = texture_atlas_add_image(0, "texture/icon-keyboard.png");
    word(0x18399EBAC) = texture_atlas_add_image(0, "texture/icon-case-empty.png");
    word(0x18399EBB0) = texture_atlas_add_image(0, "texture/icon-case-empty.png");
    word(0x18399EBB4) = texture_atlas_add_image(0, "texture/icon-stack.png");
    word(0x18399EBB8) = word(0x18399EBB4);
    word(0x18399EBA8) = texture_atlas_add_image(0, "texture/icon-bandage.png");
    word(0x18399EB9C) = texture_atlas_add_image(0, "texture/icon-pistol.png");
    word(0x18399EBA0) = texture_atlas_add_image(0, "texture/icon-clip-pistol.png");
    word(0x18399EBD4) = texture_atlas_add_image(0, "texture/icon-phone.png");
    word(0x18399EB74) = texture_atlas_add_image(0, "texture/icon-ak47.png");
    word(0x18399EB78) = texture_atlas_add_image(0, "texture/icon-clip-ak47.png");
    word(0x18399EB7C) = texture_atlas_add_image(0, "texture/icon-m16.png");
    word(0x18399EB80) = texture_atlas_add_image(0, "texture/icon-clip-m16.png");
    word(0x18399EB8C) = texture_atlas_add_image(0, "texture/icon-mp5.png");
    word(0x18399EB90) = texture_atlas_add_image(0, "texture/icon-clip-mp5.png");
    word(0x18399EB94) = texture_atlas_add_image(0, "texture/icon-uzi.png");
    word(0x18399EB98) = texture_atlas_add_image(0, "texture/icon-clip-uzi.png");
    word(0x18399EBDC) = texture_atlas_add_image(0, "texture/icon-key.png");
    word(0x18399EBA4) = texture_atlas_add_image(0, "texture/icon-grenade.png");
    word(0x192E8F444) = texture_atlas_add_image(0, "texture/icon_speaker.png");
    word(0x192E8F448) = texture_atlas_add_image(0, "texture/icon_talking.png");
    word(0x192E8F44C) = texture_atlas_add_image(0, "texture/icon_muted.png");
}

static void procedural(int id)
{
    render_procedural_texture(id, 1, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_NEAREST, GL_NEAREST);
}

static void world_textures(void)
{
    for (int i = 0; i < word(0x1A4CFF8D0); ++i)
        if (i != 1 && i != word(0x1A4CFF7E4))
            render_material_textures(i, 1, GL_REPEAT, GL_REPEAT, GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR);
    for (int i = 0; i < 11; ++i)
        render_painted_material_layer(1, i, GL_REPEAT, GL_REPEAT, GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR);
    procedural(word(0x183EBE438));
    procedural(word(0x183EBE43C));
    procedural(word(0x183EBF050));
    procedural(word(0x183EBF0F0));
    for (int i = 0; i < 6; ++i) procedural((&word(0x183EBF074))[i]);
    for (int i = word(0x183EBF0F4); i <= word(0x183EBF108); ++i) procedural(i);
    sub_1400EDED0(word(0x183EBF10C), "data/model/tex_2.png", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, 0);
    sub_1400EDED0(word(0x183EBF110), "data/model/walkie-talkie1.png", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, 0);
    procedural(word(0x183EBF118));
    int alternate = word(0x1862AE010);
    word(0x1B0037420) = word(0x1B0037424) = 128;
    uint32_t *pixels = &object(0x1B0037428);
    for (int i = 0; i < 128*128; ++i) pixels[i] = alternate ? -16711904 : 553582847;
    pixels[0] = alternate ? 1612720160 : 539500640;
    pixels[1] = alternate ? -425767648 : 541958118;
    int id = word(0x183EBF16C);
    memcpy(new_image(id,128,128), pixels, 128*128*4);
    texture_upload(id, 1);
    glTexParameterf(3553, 34046, 16.0f /* native XMM2 */);
    sub_1400EDED0(word(0x183EBF154), "data/terrain_normal.png", 1, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, 0);
    glTexParameterf(3553, 34046, 16.0f /* native XMM2 */);
    sub_1400ED9D0(word(0x183EBF158), "data/terrain_detail.png", 1, GL_REPEAT, GL_REPEAT, GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameterf(3553, 34046, 16.0f /* native XMM2 */);
    sub_1400EDED0(word(0x183EBF15C), "data/terrain.png", 1, GL_REPEAT, GL_REPEAT, GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR, 0);
    glTexParameterf(3553, 34046, 16.0f /* native XMM2 */);
    sub_1400EDED0(word(0x183EBF160), "data/terrain_reflection.png", 1, GL_REPEAT, GL_REPEAT, GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR, 0);
    sub_14009D7A0(word(0x183EBF130));
    sub_1400ED9D0(word(0x183EBF120), "texture/mic.png", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR);
    sub_1400EDED0(word(0x183EBF134), "texture/cash_one.png", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, 0);
    sub_1400EDED0(word(0x183EBF138), "texture/cash_five.png", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, 0);
    sub_1400EDED0(word(0x183EBF13C), "texture/cash_ten.png", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, 0);
    sub_1400EDED0(word(0x183EBF140), "texture/cash_twenty.png", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, 0);
    sub_1400EDED0(word(0x183EBF144), "texture/cash_fifty.png", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, 0);
    sub_1400EDED0(word(0x183EBF148), "texture/cash_hundred.png", 1, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_NEAREST, 0x2702u, 0);
    sub_1400EDED0(word(0x183EBF14C), "texture/cash_thousand.png", 1, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR, 0);
    sub_1400EDED0(word(0x183EBF174), "data/model/tex_1.png", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, 0);
    sub_1400EDED0(word(0x183EBF178), "data/model/gun_tex.png", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, 0);
    sub_1400EDED0(word(0x183EBF17C), "data/model/tex_1.png", 0, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_NEAREST, GL_NEAREST, 0);
    sub_1400EDED0(word(0x183EBF5B4), "data/model/grenade.png", 1, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, 0);
    sub_1400EDED0(word(0x183EBF60C), "data/model/soccerball.png", 1, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, 0);
    sub_1400EDED0(word(0x183EBF634), "data/model/watermelon.png", 1, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, 0);
    sub_14009C680(-1, word(0x183EBF57C));
}

static void load_series(const int *ids, const char *pattern, int n)
{
    for (int i = 0; i < n; ++i) {
        char file[64];
        snprintf(file, sizeof file, pattern, i+1);
        sub_1400EE400(ids[i], (intptr_t)file, 10);
    }
}

static void sound_effects(void)
{
    load_series(&word(0x183E93778), "ak47_fire%02d.wav", 6);
    load_series(&word(0x183E937F8), "m16_fire%02d.wav", 6);
    load_series(&word(0x183E938F8), "mp5_fire%02d.wav", 6);
    load_series(&word(0x183E93978), "uzi_fire%02d.wav", 6);
    load_series(&word(0x183E939F8), "pistol_fire%02d.wav", 6);
    sub_1400EE400(word(0x183E935C4), (intptr_t)"4cylinder.wav", 10.0);
    sub_1400EE400(word(0x183E935D4), (intptr_t)"tiresqueal.wav", 10.0);
    load_series(&word(0x183E935D8), "ricochet%02d.wav", 8);
    sub_1400EE400(word(0x183E93618), (intptr_t)"carcrash01.wav", 32.0);
    sub_1400EE400(word(0x183E9361C), (intptr_t)"carcrash02.wav", 32.0);
    sub_1400EE400(word(0x183E93628), (intptr_t)"bullethitbody01.wav", 10.0);
    sub_1400EE400(word(0x183E9362C), (intptr_t)"bullethitbody02.wav", 10.0);
    sub_1400EE400(word(0x183E93638), (intptr_t)"bullethitmetal01.wav", 10.0);
    sub_1400EE400(word(0x183E9363C), (intptr_t)"bullethitmetal02.wav", 10.0);
    sub_1400EE400(word(0x183E93658), (intptr_t)"glassbreak01.wav", 10.0);
    sub_1400EE400(word(0x183E93668), (intptr_t)"phonering01.wav", 1.0);
    for (int i = 0; i < 11; ++i)
        sr_audio_generate_synth_sound((&word(0x183E9366C))[i], .25f);
    sub_1400EE400(word(0x183E936AC), (intptr_t)"reload01.wav", 1.0);
    sub_1400EE400(word(0x183E936CC), (intptr_t)"shell_hit_cement.wav", 2.0);
    sub_1400EE400(word(0x183E936D0), (intptr_t)"gearshift01.wav", 1.0);
    sub_1400EE400(word(0x183E936D4), (intptr_t)"helicopter02.wav", 32.0);
    sr_audio_generate_synth_sound(word(0x183E936D8), 32.0);
    sr_audio_generate_synth_sound(word(0x183E936DC), 32.0);
    sr_audio_generate_synth_sound(word(0x183E936E0), 32.0);
    sr_audio_generate_synth_sound(word(0x183E936E4), 32.0);
    sub_1400EE400(word(0x183E936E8), (intptr_t)"factorywhistle.wav", 128.0);
    sub_1400EE400(word(0x183E936EC), (intptr_t)"explosion01.wav", 32.0);
    sub_1400EE400(word(0x183E936F0), (intptr_t)"modem.wav", 1.0);
    sub_1400EE400(word(0x183E936F4), (intptr_t)"floppy.wav", 1.0);
}

static void key_labels(void)
{
    char (*names)[16] = (void *)&word(0x15414F240);
    for (int i = 0; i < 36; ++i) {
        names[i+4][0] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890"[i];
        names[i+4][1] = 0;
    }
    strcpy(names[0], "None");
    strcpy(names[40], "Enter");
    strcpy(names[44], "Space");
    strcpy(names[54], "Comma");
    strcpy(names[55], "Period");
    strcpy(names[79], "Right");
    strcpy(names[80], "Left");
    strcpy(names[81], "Down");
    strcpy(names[82], "Up");
    strcpy(names[95], "Home");
    strcpy(names[224], "Ctrl");
    strcpy(names[225], "Shift");
    strcpy(names[226], "Alt");
    strcpy(names[256], "Ins");
    strcpy(names[257], "End");
    strcpy(names[259], "PgDn");
    strcpy(names[261], "Center");
    strcpy(names[265], "PgUp");
    strcpy(names[266], "Del");
    strcpy(names[269], "Minus");
    strcpy(names[270], "Plus");
}

void world_assets_init(double context)
{
    create_objects();
    voice_buffers();
    math_seed_random((unsigned)sub_140237448(NULL));
    renderer_cache_shader_bindings();
    init_streams();
    vehicle_meshes();
    item_meshes(context);
    world_textures();
    ui_textures();
    sound_effects();
    sub_14013C920(0, 0, 0);
    key_labels();
}

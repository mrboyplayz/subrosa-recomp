#include "world_load.h"
#include "asset_stream.h"
#include "crt.h"
#include "frame.h"
#include "gl.h"
#include "gpu_buffers.h"
#include "math3d.h"
#include "render_generated_text.h"
#include "render_texture_arrays.h"
#include "texture_solid.h"
#include <stdlib.h>
#include <string.h>

extern void asset_load_building_sbb_candidate(char *Buffer, char *, int);
extern int64_t asset_load_city_sbc_candidate(void);
extern int64_t crt_chdir(uint8_t *);
extern int64_t sub_1400038E0(signed int, signed int, signed int, signed int);
extern void sub_140009340(void);
extern int64_t sub_14000C4C0(unsigned);
extern void sub_14000F830(signed int, int, unsigned, int, unsigned, uint16_t *);
extern int64_t sub_140010110(void);
extern void sub_140016F60(signed int, unsigned, unsigned, unsigned, unsigned);
extern int64_t sub_140020130(int);
extern int64_t sub_140020580(int);
extern int64_t sub_140023AC0(int, unsigned, int, unsigned, int, int, int, unsigned, int);
extern int64_t sub_140026E70(void);
extern int64_t sub_140027D00(void);
extern int64_t sub_140028BD0(void);
extern int64_t sub_140029120(void);
extern unsigned * sub_14003FA40(int, int, float);
extern void sub_14004DB20(signed int, float *, unsigned, int, unsigned, float);
extern void sub_140056560(void);
extern unsigned *sub_1400D12E0(void);
extern int64_t sub_1400D4FC0(signed int, int, signed int, int, unsigned);
extern int64_t sub_1400D5950(int, int, int, int);
extern int64_t sub_1400E6960(void);
extern int64_t sub_1400ED9D0(int, char *, int, unsigned, unsigned, unsigned, unsigned);
extern int64_t sub_1400EDED0(int, char *, int, unsigned, unsigned, unsigned, unsigned, int);
extern int64_t sub_1400EE0A0(int, int, int64_t, int, unsigned, unsigned, unsigned, unsigned, int);
extern int64_t sub_140139740(int);
extern void sub_1401941F0(int, int);
extern int64_t sub_140197630(int, int64_t, int);
extern void sub_1401977E0(int);
extern unsigned * sub_1401978F0(int, int64_t, int);
extern void sub_1401979D0(int, int);


#define word(a) SR_GLOBAL(int, a##ULL)
#define scalar(a) SR_GLOBAL(float, a##ULL)
#define map_name ((char *)&word(0x183EBFAB0))
#define archive SR_GLOBAL(FILE *, 0x1863AE140ULL)
#define mask SR_GLOBAL(uint16_t *, 0x181290050ULL)
#define junction_count word(0x175FD145C)
#define street_count word(0x175FF3464)
#define building ((char *)&word(0x1AD2C94A0))
#define pivot (&word(0x1AD2C94EC))
#define dimensions (&word(0x1AE1C94F8))
#define glTexParameterf SR_GL_STATE_SLOT(0x144980CF0ULL, void (*)(GLenum, GLenum, GLfloat))
#define glTexParameteri SR_GL_STATE_SLOT(0x144980D00ULL, void (*)(GLenum, GLenum, GLint))
#define glTexImage2D SR_GL_STATE_SLOT(0x144980D18ULL, void (*)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *))

static void load_materials(void)
{
    const char *files[] = {"concrete2.png","concrete2_material.png","asphalt2.png","asphalt2_material.png"};
    int ids[] = {word(0x183EBC404),word(0x183EBC408),word(0x183EBC414),word(0x183EBC418)};
    for (int i = 0; i < 4; ++i) {
        glTexParameterf(GL_TEXTURE_2D, 34046, 16);
        sub_1400EDED0(ids[i], (char *)files[i], 1, 0x2901, 0x2901, 0x2601, 0x2703, 0);
    }
    word(0x1A4CFF560) = word(0x1A4CFF8D0);
    word(0x1A4CFF8D4) = 0;
    for (int i = 0; i < word(0x1863AE154); ++i) {
        int *entry = &word(0x1863AE158)+16*i;
        if (entry[0] != 1482293252) continue;
        int index = word(0x1A4CFF560);
        char *name = (char *)(entry+3);
        strcpy((char *)(&word(0x1A4CFFCF8)+46*index), name);
        sub_1401978F0(0, (intptr_t)name, 1482293252);
        sub_140197630(index, (intptr_t)archive, 0);
        for (int layer = 0; layer < 2; ++layer) {
            int *image = &word(0x1A4CFFD38)+46*index+4*layer;
            int texture = (&word(0x183EBC404))[4*index+layer];
            if (image[0] <= 0)
                texture_make_solid(texture, 0, 0x2901, 0x2901, 0x2601, 0x2601,
                                   layer ? 32 : 255, layer ? 192 : 64, layer ? 0 : 128, 0);
            else
                sub_1400EE0A0(texture, image[0], *(intptr_t *)(image+2), 1,
                              0x2901, 0x2901, 0x2601, 0x2703, 0);
            glTexParameterf(GL_TEXTURE_2D, 34046, 16);
        }
        (&word(0x1A4CFF8D8))[word(0x1A4CFF8D4)++] = index;
        ++word(0x1A4CFF560);
    }
    sub_1400ED9D0(word(0x183EBF11C), "map.png", 0, 0x812f, 0x812f, 0x2601, 0x2601);
}

static void reset_geometry(void)
{
    gpu_buffer_pools_init();
    sub_140056560();
    if (!mask) mask = crt_malloc(0x200000);
    if (mask) memset(mask, 255, 0x200000);
    word(0x1A4CF0940) = 0;
    sub_14004DB20(0, (float[3]){0}, 64, 8, 64, 4);
    for (int i = 0; i < 4096; ++i) (&word(0x17CE4B5F8))[9*i] = 0;
    junction_count = street_count = 0;
    word(0x1760B9468) = word(0x1760BF46C) = word(0x1760C5470) = 0;
    for (int i = 0; i < 8; ++i) (&word(0x183EC4918))[5873*i] = 0;
    word(0x1760C55F4) = word(0x16B2AAEE4) = 0;
}

static void city_layout(void)
{
    int *bounds = &word(0x175FD1444);
    for (int i = 0; i < word(0x16E486878); ++i) {
        int *xyz = &word(0x16E48687C)+3*i;
        int *j = &word(0x175FD1464)+34*junction_count++;
        for (int axis = 0; axis < 3; ++axis) {
            int v = xyz[axis];
            if (axis != 1) {
                if (v < bounds[axis]) bounds[axis] = v;
                if (v > bounds[axis+3]) bounds[axis+3] = v;
            }
            j[axis] = v-(axis == 1);
            ((float *)j)[axis+3] = v*4.f;
        }
        for (int k = 6; k < 16; ++k) j[k] = k < 10 ? -1 : 0;
    }
    for (int i = 0; i < word(0x16E48987C); ++i) {
        int *edge = &word(0x16E489880)+13*i;
        sub_1400038E0(edge[0], edge[1], edge[3], edge[4]);
    }
    word(0x175FD1460) = 0;
    int *region = &word(0x1760B946C)+12*word(0x1760B9468)++;
    memcpy(region, (int[]){0,0,32,6,32,24,24}, 7*sizeof(int));
}

static void finish_streets(void)
{
    for (int i = 0; i < street_count; ++i) sub_140020580(i);
    for (int i = 0; i < junction_count; ++i) sub_140020130(i);
    for (int i = 0; i < junction_count; ++i) {
        int *j = &word(0x175FD1464)+34*i;
        for (int k = 10; k < 14; ++k) if (j[k] > 0) ++j[k];
        float *box = (float *)(j+28);
        box[0] = (j[0]-j[12])*4.f;
        box[1] = box[4] = 0;
        box[2] = (j[2]-j[13])*4.f;
        box[3] = (j[0]+j[10])*4.f;
        box[5] = (j[2]+j[11])*4.f;
    }
    for (int i = 0; i < street_count; ++i) sub_140139740(i);
    sub_140009340();
}

/* Each 8x8x8 chunk contains cell types, eight corner words per cell,
   then two more grids for height updates and remapped object indices. */
static void place_chunks(int heights)
{
    for (int i = 0; i < word(0x1726DA088); ++i) {
        int *chunk = &word(0x1726DA08C)+3588*i;
        for (int cell = 0; cell < 512; ++cell) {
            int x = chunk[1]*8 + (cell&7);
            int y = chunk[2]*8 + (cell>>6);
            int z = chunk[3]*8 + ((cell>>3)&7);
            if (heights) {
                int height = chunk[2564+cell];
                if (height) {
                    sub_1400D4FC0(0,x,y,z,height);
                    sub_14003FA40(x,z,y*4.f);
                }
                continue;
            }
            unsigned type = chunk[4+cell];
            if (type) {
                uint16_t corners[8];
                const uint16_t *src = (const uint16_t *)(chunk+516+4*cell);
                for (int k = 0; k < 8; ++k) corners[k] = src[k] != 0;
                if (type == (word(0x14500A70C)|0x80000000U)) {
                    int open = !sub_1400D5950(chunk[0],x,y,z-1);
                    if (!sub_1400D5950(chunk[0],x+1,y,z)) open |= 2;
                    if (!sub_1400D5950(chunk[0],x,y,z+1)) open |= 4;
                    if (!sub_1400D5950(chunk[0],x-1,y,z)) open |= 8;
                    type = (&word(0x14500A70C))[open]|0x80000000U;
                }
                sub_14000F830(chunk[0],x,y,z,type,corners);
            }
            unsigned object = chunk[3076+cell];
            if (object)
                sub_140016F60(chunk[0],x,y,z,(object&0xffff0000U)|(&word(0x175EFA090))[object&1023]);
        }
    }
}

static int building_type(const char *name)
{
    if (word(0x183F7CB60)) {
        if (!strcmp(name,"cornerstore")) return 13;
        if (!strcmp(name,"bc-base01")) return 0;
        if (!strcmp(name,"bc-base02")) return 1;
        if (!strcmp(name,"bc-base03")) return 2;
    } else {
        static const char *names[] = {
            "base01","base02","base03","base04","base05","base06",
            NULL,NULL,NULL,NULL,"labtest","cardealer","bank","suits","gunstore",NULL,"burger"
        };
        for (int i = 0; i < 17; ++i) if (names[i] && !strcmp(name,names[i])) return i;
    }
    return 9;
}

static void translate(float *pos, const float *rot, float x, float z)
{
    for (int i = 0; i < 3; ++i) pos[i] = (x*rot[i]+pos[i]) + z*rot[6+i];
}

static void place_building(int *record)
{
    char *name = (char *)record;
    sub_1401978F0(0, (intptr_t)name, 1482293250);
    asset_transfer(building, archive, 0);
    sub_140028BD0();
    int kind = building_type(name);
    int *xyz = record+16;
    int turns = xyz[3];
    int x = pivot[0], y = pivot[1], z = pivot[2];
    int *extent = &word(0x1AF0C9510);
    memcpy(extent, pivot, 12);
    extent[3] = word(0x1AD2C94E0)-x;
    extent[4] = word(0x1AD2C94E8);
    extent[5] = word(0x1AD2C94E4)-z;
    float *pos = &scalar(0x1AF0C9810), *rot = pos+3;
    if (kind < 6) (&scalar(0x183EBFD90))[5873*kind] = 3.14159265f;
    for (int i = 0; i < 3; ++i) pos[i] = (xyz[i]-pivot[i])*4.f;
    memcpy(rot, (float[]){1,0,0,0,1,0,0,0,1}, 9*sizeof(float));
    for (int turn = 0; turn < turns; ++turn) {
        translate(pos,rot,pivot[0]*4.f,pivot[2]*4.f);
        math_mat3_rotate_rows(rot,rot+3,1.570796326795f);
        int next_x = dimensions[1]-z-1;
        z = x;
        x = next_x;
        sub_140027D00();
        if (kind < 6) (&scalar(0x183EBFD90))[5873*kind] += 1.570796326795;
        translate(pos,rot,-pivot[0]*4.f,(-1-pivot[2])*4.f);
    }
    dimensions[3] = x;
    dimensions[4] = y;
    dimensions[5] = z;
    sub_140029120();
    sub_140023AC0(0,xyz[0]-x,xyz[1]-y,xyz[2]-z,dimensions[0],dimensions[1],dimensions[2],kind,turns);
}

static void populate_city(void)
{
    finish_streets();
    place_chunks(0);
    sub_1400E6960();
    for (int i = 0; i < word(0x175EFB090); ++i)
        place_building(&word(0x175EFB098)+24*i);
    if (!strcmp(map_name,"test2"))
        for (int x = 407; x <= 408; ++x)
            for (int z = 367; z <= 368; ++z) sub_140016F60(0,x,17,z,2);
    place_chunks(1);
}

static void update_blocks(void)
{
    for (int i = 0; i < 4096; ++i) {
        int *block = &word(0x154161240)+6930*i;
        if (block[0] && block[6153]) {
            sub_14000C4C0(i);
            for (int j = 0; j < 4; ++j) {
                int id = block[6146+j];
                block[6146+j] = -1;
                if ((unsigned)id >= 1024) continue;
                (&word(0x151E46224))[8969*id] = -1;
                sub_1401941F0(0,id);
                sub_1401941F0(3,id);
                sub_1401941F0(5,id);
            }
        }
        block[6153] = 0;
        if (i == 1008) ++word(0x18402CC00);
    }
}

static void upload_mask(void (*log_message)(const char *, ...))
{
    /* Keep the checkout's all-visible fallback for empty terrain masks. */
    if (!mask) mask = crt_malloc(0x200000);
    if (mask) {
        unsigned i = 0;
        while (i < 1024*1024 && !mask[i]) ++i;
        if (i == 1024*1024) {
            memset(mask, 255, 0x200000);
            if (log_message) log_message("land mask 283830718 missing/zero -> 0xFFFF R16UI fallback");
        }
    }
    glBindTexture(GL_TEXTURE_2D, texture_records[word(0x183EBF164)].gl_name);
    glTexParameteri(GL_TEXTURE_2D, 10242, 33071);
    glTexParameteri(GL_TEXTURE_2D, 10243, 33071);
    glTexParameteri(GL_TEXTURE_2D, 10240, 9728);
    glTexParameteri(GL_TEXTURE_2D, 10241, 9728);
    glTexImage2D(GL_TEXTURE_2D, 0, 33332, 1024, 1024, 0, 36244, 5123, mask);
}

void world_load(void (*log_message)(const char *, ...))
{
    memset(&word(0x17CE6F5F8), 0, 0x4000000);
    int data_dir = crt_chdir((unsigned char *)"data");
    int city_dir = crt_chdir((unsigned char *)map_name);
    sub_1401979D0(0,0);
    asset_load_city_sbc_candidate();
    for (int i = 0; i < 6; ++i) (&word(0x175FD1444))[i] = i < 3 ? 65536 : -65536;
    scalar(0x1873DE440) = 23;
    sub_140026E70();
    sub_140010110();
    srand(0);
    load_materials();
    reset_geometry();
    if (game_type == 1) {
        asset_load_building_sbb_candidate(building, (char *)&word(0x1ABD4ACA0), 0);
        sub_140028BD0();
        for (int i = 0; i < 3; ++i) sub_140027D00();
        sub_140029120();
        sub_140023AC0(0,36-pivot[0],6-pivot[1],36-pivot[2],
                      dimensions[0],dimensions[1],dimensions[2],0,0);
    } else {
        city_layout();
    }
    int *lookup = &word(0x175EFA090);
    memset(lookup, 0, 4096);
    for (int i = 0; i < word(0x175EEA08C); ++i) {
        char *name = (char *)(&word(0x175EEA090)+16*i);
        for (int j = 0; j < word(0x181676080); ++j)
            if (!strcmp(name,(char *)&word(0x1812C2080)+3792*j)) lookup[i] = j;
    }
    if (game_type != 1) populate_city();
    sub_1401977E0(0);
    sub_1400D12E0();
    float *start = &scalar(0x175FD1470)+34*word(0x175FF348C);
    float *box = &scalar(0x16B2A2EC8);
    memcpy(box, (float[]){start[0]+1480,start[1]+1,start[2]-24,16,4,16}, 24);
    int n = word(0x183F79E00) = word(0x175FBB094);
    if (n > 0) memcpy(&word(0x183F79E04), &word(0x175FBB098), 12ULL*n);
    render_layered_material_textures(word(0x1A4CFF7E4), 1, 0x2901, 0x2901, 0x2601, 0x2703);
    update_blocks();
    upload_mask(log_message);
    for (int i = 0; i < 17; ++i) render_street_name_texture((&word(0x183EBF988))[i], i);
    if (!city_dir) crt_chdir((unsigned char *)"..");
    if (!data_dir) crt_chdir((unsigned char *)"..");
    word(0x175FD1400) = 1;
}

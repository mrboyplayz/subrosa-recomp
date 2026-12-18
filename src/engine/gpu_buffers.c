/* Streamed GPU meshes: appending a range to a channel's buffer, releasing it
 * again, and drawing the meshes a block record points at.
 *
 * Layout, from the original's addressing (0x140193FE0/0x1401941F0 and the
 * draw 0x14011E090):
 *   channel 0: 0x189F0EF80, next channels 0xC62020 apart
 *   page i of a channel: 0x189F0EF80 + 0x3008 * i
 *     +0x00 GL target, +0x08 page_count, +0x0C stride (bytes per GL page),
 *     +0x10 entry_limit (all four live on page 0 for the whole channel),
 *     +0x14 used bytes, +0x18 used entries,
 *     +0x1C entries: 1022 of {offset, size, mesh}, 4 bytes pad to 0x3008
 *   allocation of mesh m: 0x18AB10F98 + 24*m (+ channel offset), page then entry
 *   +0x60000 past it: the channel's used bytes, +0x60004: immutable flag
 * A page is appended to while used bytes + size < stride and
 * used entries < entry_limit; the last of page_count-1 pages is reserved.
 * gpu_copy_per_entry (0x183F7CBF4) picks between a GL copy round trip per
 * entry on release and a single compacting copy afterwards.
 */
#include "arith.h"
#include "camera.h"
#include "gl.h"
#include "gpu_buffers.h"
#include "math3d.h"
#include "model_draw.h"
#include "renderer.h"
#include "scene_queue.h"
#include "texture_solid.h"
#include <string.h>
#include "world.h"

extern char slot_glCopyBufferSubData[] __asm__("glCopyBufferSubData");
extern char slot_glBufferSubData[] __asm__("glBufferSubData");
#define glCopyBufferSubData SR_GL_SLOT(slot_glCopyBufferSubData, void (*)(GLenum, GLenum, GLintptr, GLintptr, GLsizeiptr))
#define glBufferSubData SR_GL_SLOT(slot_glBufferSubData, void (*)(GLenum, GLintptr, GLsizeiptr, const void *))

#define GPU_MESH_PAGE_BYTES 0x3008
#define GPU_RECORD_BYTES 0x6C48
#define GPU_CHANNEL_BYTES 0xC62020
#define gpu_video_memory_failed SR_GLOBAL(int32_t, 0x160FC47C0ULL)
#define gpu_scratch_target SR_GLOBAL(int32_t, 0x18F5BD060ULL)
#define GPU_SCRATCH_TARGET 0x8F37
#define GPU_SCRATCH_READ_TARGET 0x8F36

#define gpu_page(channel, page) SR_GLOBAL(GpuPage, 0x189F0EF80ULL + GPU_CHANNEL_BYTES * (uint64_t)(int64_t)(channel) + GPU_MESH_PAGE_BYTES * (uint64_t)(int64_t)(page))
#define gpu_allocation(channel, mesh) SR_GLOBAL(GpuAllocation, 0x18AB10F98ULL + GPU_CHANNEL_BYTES * (uint64_t)(int64_t)(channel) + 24ULL * (uint64_t)(int64_t)(mesh))
#define gpu_channel_used(channel) SR_GLOBAL(int32_t, 0x18AB70F98ULL + GPU_CHANNEL_BYTES * (uint64_t)(int64_t)(channel))
#define gpu_channel_immutable(channel) SR_GLOBAL(int32_t, 0x18AB70F9CULL + GPU_CHANNEL_BYTES * (uint64_t)(int64_t)(channel))
#define gpu_channel_buffer(channel) SR_GLOBAL(int32_t, 0x183E98C04ULL + 4ULL * (uint64_t)(int64_t)(channel))
#define gpu_buffer_names (&SR_GLOBAL(int32_t, 0x183E9B0C0ULL))
#define gpu_scratch_channel SR_GLOBAL(int32_t, 0x183E98C20ULL)
#define gpu_copy_per_entry SR_GLOBAL(int32_t, 0x183F7CBF4ULL)

/* The element stream the draw reads is channel 3's sibling at 0x18DCF9020,
 * with its own page stride at 0x18DCF902C and allocations at 0x18E8FB038. */
#define gpu_element_page(page) SR_GLOBAL(GpuPage, 0x18DCF9020ULL + GPU_MESH_PAGE_BYTES * (uint64_t)(int64_t)(page))
#define gpu_element_allocation(mesh) SR_GLOBAL(GpuAllocation, 0x18E8FB038ULL + 24ULL * (uint64_t)(int64_t)(mesh))
#define gpu_element_stride SR_GLOBAL(int32_t, 0x18DCF902CULL)
#define gpu_element_immutable SR_GLOBAL(int32_t, 0x18E95B03CULL)
#define gpu_vertex_immutable SR_GLOBAL(int32_t, 0x18AB70F9CULL)
#define gpu_mesh_triangles(mesh) SR_GLOBAL(int32_t, 0x151E46230ULL + 0x8C24ULL * (uint64_t)(int64_t)(mesh))

typedef struct GpuPageEntry {
    int32_t offset;
    int32_t size;
    int32_t mesh;
} GpuPageEntry;

typedef struct GpuPage {
    int32_t target;
    int32_t initialized;
    int32_t page_count;
    int32_t stride;
    int32_t entry_limit;
    int32_t used_bytes;
    int32_t used_entries;
    GpuPageEntry entries[1022];
    int32_t tail;
} GpuPage;

typedef struct GpuAllocation {
    int32_t page;
    int32_t entry;
} GpuAllocation;

_Static_assert(sizeof(GpuPageEntry) == 12, "page entry stride");
_Static_assert(__builtin_offsetof(GpuPage, entries) == 0x1C, "page layout");
_Static_assert(sizeof(GpuPage) == GPU_MESH_PAGE_BYTES, "page stride");

static int32_t gpu_buffer_name(int channel)
{
    return gpu_buffer_names[2 * gpu_channel_buffer(channel)];
}

static int32_t gpu_scratch_name(void)
{
    return gpu_buffer_names[2 * (int64_t)gpu_scratch_channel];
}

/* 0x1400C2DB0. Reset the six streams and allocate backing stores once. */
void gpu_buffer_pools_init(void)
{
    extern int SDL_ShowSimpleMessageBox(uint32_t flags, const char *title,
                                       const char *message, void *window);

    for (int channel = 0; channel < 6; channel++) {
        GpuPage *first = &gpu_page(channel, 0);
        if (!first->initialized)
            gpu_channel_immutable(channel) = 0;
        first->target = channel < 2 ? GL_ARRAY_BUFFER : GL_ELEMENT_ARRAY_BUFFER;
        first->page_count = channel < 2 ? 128 : 64;
        first->stride = 0x80000;
        first->entry_limit = 128;
        for (int mesh = 0; mesh < 0x4000; mesh++)
            gpu_allocation(channel, mesh).page = -1;
        for (int page = 0; page < first->page_count; page++) {
            gpu_page(channel, page).used_bytes = 0;
            gpu_page(channel, page).used_entries = 0;
        }
        gpu_channel_used(channel) = 0;

        if (!first->initialized) {
            int expected = first->page_count * first->stride;
            glBindBuffer(first->target, gpu_buffer_name(channel));
            glBufferData(first->target, first->page_count * first->stride, NULL, GL_DYNAMIC_DRAW);
            GLint actual = 0;
            glGetBufferParameteriv(first->target, GL_BUFFER_SIZE, &actual);
            if (actual != expected) {
                gpu_channel_immutable(channel) = 1;
                SDL_ShowSimpleMessageBox(0x10, "Error", "Videomem malloc failed", NULL);
                gpu_video_memory_failed = 1;
            }
        }
        first->initialized = 1;
    }
    gpu_scratch_target = GL_ARRAY_BUFFER;
    glBindBuffer(GL_ARRAY_BUFFER, gpu_scratch_name());
    glBufferData(gpu_scratch_target, 0x80000, NULL, GL_DYNAMIC_DRAW);
}

void gpu_mesh_release(int channel, int mesh)
{
    if (gpu_channel_immutable(channel))
        return;
    GpuAllocation *allocation = &gpu_allocation(channel, mesh);
    int32_t entry_index = allocation->entry;
    int32_t page_index = allocation->page;
    GpuPage *first = &gpu_page(channel, 0);
    if (page_index < 0 || page_index >= subtract_int(first->page_count, 1)
        || entry_index < 0 || entry_index >= first->entry_limit)
        return;
    GpuPage *page = &gpu_page(channel, page_index);
    if (page->used_entries <= 0)
        return;

    allocation->page = -1;
    allocation->entry = -1;
    page->used_entries = subtract_int(page->used_entries, 1);
    GpuPageEntry *removed = &page->entries[entry_index];
    int32_t removed_size = removed->size;
    page->used_bytes = subtract_int(page->used_bytes, removed_size);
    if (page->used_bytes < 0)
        page->used_bytes = 0;
    gpu_channel_used(channel) = subtract_int(gpu_channel_used(channel), removed_size);
    int32_t destination = removed->offset;
    glBindBuffer(first->target, gpu_buffer_name(channel));

    if (gpu_copy_per_entry) {
        int32_t stride = first->stride;
        int32_t base = multiply_int(page_index, stride);
        while (entry_index < page->used_entries) {
            GpuPageEntry *next = &page->entries[entry_index + 1];
            gpu_allocation(channel, next->mesh).entry = entry_index;
            glBindBuffer(GPU_SCRATCH_TARGET, gpu_scratch_name());
            glCopyBufferSubData(first->target, GPU_SCRATCH_TARGET,
                                (GLintptr)(int64_t)add_int(base, next->offset), 0, next->size);
            glBindBuffer(GPU_SCRATCH_READ_TARGET, gpu_scratch_name());
            glCopyBufferSubData(GPU_SCRATCH_READ_TARGET, first->target, 0,
                                (GLintptr)(int64_t)add_int(base, destination), next->size);
            *removed = *next;
            removed->offset = destination;
            destination = add_int(destination, next->size);
            entry_index = add_int(entry_index, 1);
            removed = &page->entries[entry_index];
        }
        return;
    }

    if (entry_index < page->used_entries) {
        int32_t stride = first->stride;
        int32_t source = page->entries[entry_index + 1].offset;
        int32_t removed_offset = removed->offset;
        int32_t bytes = 0;
        for (int32_t i = entry_index; i < page->used_entries; i = add_int(i, 1)) {
            GpuPageEntry *next = &page->entries[i + 1];
            gpu_allocation(channel, next->mesh).entry = i;
            page->entries[i] = *next;
            page->entries[i].offset = destination;
            bytes = add_int(bytes, next->size);
            destination = add_int(destination, next->size);
        }
        glBindBuffer(GPU_SCRATCH_TARGET, gpu_scratch_name());
        glCopyBufferSubData(first->target, GPU_SCRATCH_TARGET,
                            (GLintptr)(int64_t)add_int(multiply_int(page_index, stride), source), 0, bytes);
        glCopyBufferSubData(GPU_SCRATCH_TARGET, first->target, 0,
                            (GLintptr)(int64_t)add_int(multiply_int(page_index, stride), removed_offset), bytes);
    }
}

int64_t gpu_mesh_append(int channel, int mesh, const void *data, int32_t size)
{
    GpuPage *first = &gpu_page(channel, 0);
    if (gpu_channel_immutable(channel))
        return 0;
    GpuAllocation *allocation = &gpu_allocation(channel, mesh);
    if (allocation->page != -1)
        gpu_mesh_release(channel, mesh);
    if (size == 0 || size >= first->stride) {
        allocation->page = -1;
        allocation->entry = -1;
        return 0;
    }

    int32_t page_index = 0;
    int32_t limit = subtract_int(first->page_count, 1);
    for (; page_index < limit; page_index = add_int(page_index, 1)) {
        GpuPage *page = &gpu_page(channel, page_index);
        if (add_int(page->used_bytes, size) < first->stride
            && page->used_entries < first->entry_limit)
            break;
    }
    if (page_index >= limit) {
        allocation->page = -1;
        allocation->entry = -1;
        return 0;
    }

    GpuPage *page = &gpu_page(channel, page_index);
    if (!gpu_channel_immutable(channel)) {
        glBindBuffer(first->target, gpu_buffer_name(channel));
        glBufferSubData(first->target,
                        (GLintptr)(int64_t)add_int(multiply_int(page_index, first->stride), page->used_bytes),
                        size, data);
    }
    GpuPageEntry *entry = &page->entries[page->used_entries];
    entry->offset = page->used_bytes;
    entry->size = size;
    entry->mesh = mesh;
    allocation->page = page_index;
    allocation->entry = page->used_entries;
    page->used_entries = add_int(page->used_entries, 1);
    page->used_bytes = add_int(page->used_bytes, size);
    gpu_channel_used(channel) = add_int(gpu_channel_used(channel), size);
    return 1;
}

static int32_t *block_mesh_slots(int record)
{
    return &SR_GLOBAL(int32_t, 0x154167248ULL + GPU_RECORD_BYTES * (int64_t)record);
}

void gpu_draw_block_meshes(int record)
{
    if (gpu_vertex_immutable || gpu_element_immutable)
        return;

    /* Four consecutive words of the record; +0xC30 is the enabled flag. */
    const int32_t *mesh_words = block_mesh_slots(record);
    for (int i = 0; i < 4; i++) {
        if (mesh_words[780]) {
            int32_t mesh = mesh_words[0];
            if (mesh >= 0) {
                GpuAllocation vertex = gpu_allocation(0, mesh);
                if (vertex.page != -1) {
                    GpuPage *page = &gpu_page(0, vertex.page);
                    GpuPageEntry *entry = &page->entries[vertex.entry];
                    glVertexAttribPointer(0, 3, 0x1406, 0, 64,
                        (const void *)(intptr_t)(int64_t)add_int(entry->offset, multiply_int(vertex.page, gpu_page(0, 0).stride)));

                    GpuAllocation elements = gpu_element_allocation(mesh);
                    if (elements.page != -1) {
                        GpuPage *element_page = &gpu_element_page(elements.page);
                        GpuPageEntry *element = &element_page->entries[elements.entry];
                        /* The count is six times the mesh's triangle count;
                           the index pointer is the entry's byte offset plus
                           the page's byte offset in the buffer. */
                        glDrawElements(12, multiply_int(6, gpu_mesh_triangles(mesh)),
                            0x1405, (const void *)(intptr_t)(int64_t)add_int(multiply_int(elements.page, gpu_element_stride),
                                                                             element->offset));
                    }
                }
            }
        }
        mesh_words++;
    }
}

static int32_t gpu_mesh_byte_offset(int channel, int mesh)
{
    GpuAllocation alloc = gpu_allocation(channel, mesh);
    const GpuPage *page = &gpu_page(channel, alloc.page);
    int32_t offset = add_int(multiply_int(alloc.page, gpu_page(channel, 0).stride),
                             page->entries[alloc.entry].offset);
    return offset;
}

static const ShadowProgram *use_world_shadow_program(void)
{
    const ShadowProgram *shader = shadow_volume_program;
    glUseProgram(shader->program);
    glUniformMatrix4fv(shader->model, 1, GL_FALSE, renderer_camera->model);
    glUniformMatrix4fv(shader->model_view_projection, 1, GL_FALSE, renderer_camera->model_view_projection);
    glUniformMatrix4fv(shader->projection, 1, GL_FALSE, renderer_camera->projection);
    glUniformMatrix4fv(shader->view, 1, GL_FALSE, renderer_camera->view);
    glUniform3fv(shader->light_direction, 1, model_light_direction);
    return shader;
}

/* 0x14011C950. Draw adjacency indices for the streamed world block shadows. */
void gpu_draw_block_shadows(void)
{
    enum { VERTEX_CHANNEL = 1, ELEMENT_CHANNEL = 4 };
    if (gpu_channel_immutable(VERTEX_CHANNEL) || gpu_channel_immutable(ELEMENT_CHANNEL))
        return;

    camera_reset_model();
    const ShadowProgram *shader = use_world_shadow_program();
    glBindBuffer(GL_ARRAY_BUFFER, gpu_buffer_name(VERTEX_CHANNEL));
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gpu_buffer_name(ELEMENT_CHANNEL));
    glEnableVertexAttribArray(0);
    const float inverse_y = 8.0f / max_float(model_light_direction[1], 0.125f);
    for (int i = 0; i < WORLD_BLOCK_RECORD_CAPACITY; i++) {
        const WorldBlockRecord *block = &world_block_records[i];
        if (!block->active)
            continue;
        float layer_scale = SR_GLOBAL(float, 0x15ADA9280ULL + 0x100D70ULL * (int64_t)block->layer);
        float distance = (float)add_int(block->cell[1], 1) * layer_scale;
        glUniform1f(shader->length, distance * inverse_y);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 64, (const void *)(intptr_t)gpu_mesh_byte_offset(VERTEX_CHANNEL, i));
        glDrawElements(GL_TRIANGLES_ADJACENCY, multiply_int(6, block->unknown_602c), GL_UNSIGNED_INT,
                       (const void *)(intptr_t)gpu_mesh_byte_offset(ELEMENT_CHANNEL, i));
    }
    glDisableVertexAttribArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

#define shadow_block_queue_count SR_GLOBAL(int32_t, 0x150F55020ULL)
#define shadow_block_queue (&SR_GLOBAL(int32_t, 0x150F55024ULL))
#define skip_scene_shadows SR_GLOBAL(int32_t, 0x16B165F68ULL)
#define first_priority_shadow_model SR_GLOBAL(int32_t, 0x183EBBBC4ULL)
#define last_priority_shadow_model SR_GLOBAL(int32_t, 0x183EBBFC0ULL)

/* 0x1400946D0. Render streamed shadows, then the two scene model groups. */
void gpu_draw_world_shadows(void)
{
    gpu_draw_block_shadows();
    const ShadowProgram *shader = use_world_shadow_program();
    glUniform1f(shader->length, 32.0f);
    glBindBuffer(GL_ARRAY_BUFFER, gpu_buffer_name(0));
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gpu_buffer_name(5));
    glEnableVertexAttribArray(0);

    for (int i = 0; i < shadow_block_queue_count; i++)
        gpu_draw_block_meshes(shadow_block_queue[i]);

    glDisableVertexAttribArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glEnable(GL_BLEND);
    if (!skip_scene_shadows) {
        for (int pass = 0; pass < 2; pass++) {
            for (int i = 0; i < scene_queue_count; i++) {
                const SceneEntry *entry = &scene_queue[i];
                if (!(entry->flags & 1))
                    continue;
                int priority = entry->model >= first_priority_shadow_model &&
                               entry->model <= last_priority_shadow_model;
                if (priority == (pass == 0))
                    model_draw_shadow_volume(entry->model, entry->model_copy, entry->position, entry->rotation);
            }
        }
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
    glDisable(GL_POLYGON_OFFSET_FILL);
    glUseProgram(0);
}

static float page_bar_color(uint32_t seed)
{
    uint32_t bits = seed ^ (seed << 13);
    uint32_t polynomial = 15731u * (bits * bits) + 789221u;
    float sample = (float)((polynomial * polynomial - 771171059u) & 0x7FFFFFFFu);
    return (0.5f - sample * 0x1p-31f) + 0.5f;
}

/* 0x1400817C0. Visualize the entries in each page of GPU stream 2. */
void gpu_draw_page_usage(void)
{
    enum { CHANNEL = 2 };
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    int32_t page_count = gpu_page(CHANNEL, 0).page_count;
    int32_t page_stride = gpu_page(CHANNEL, 0).stride;
    float column_width = 512.0f / (float)page_count;
    float vertical_scale = page_stride > 0 ? 384.0f / (float)page_stride : 384.0f;
    float x = 64.0f;
    uint32_t red_step = 57, green_base = 0, green_step = 0, blue_step = 57;

    for (int i = 0; i < page_count; i++, x += column_width) {
        const GpuPage *page = &gpu_page(CHANNEL, i);
        uint32_t red = (uint32_t)i;
        uint32_t green = green_base;
        uint32_t blue = (uint32_t)i;
        for (int j = 0; j < page->used_entries; j++) {
            const GpuPageEntry *entry = &page->entries[j];
            renderer_draw_textured_rect(x, 512.0f - (float)entry->offset * vertical_scale, column_width,
                                        (float)entry->size * vertical_scale, 8, page_bar_color(red),
                                        page_bar_color(green + (uint32_t)j), page_bar_color(blue), 1.0f);
            red += red_step;
            green += green_step;
            blue += blue_step;
        }
        green_base += 57;
        green_step += 54323;
        red_step += 54323;
        blue_step += 1684013;
    }
    float marker_width = column_width + column_width;
    renderer_draw_textured_rect(64.0f, 512.0f, marker_width, 384.0f, 8, 1.0f, 0.0f, 0.0f, 1.0f);
    x = (float)gpu_page(CHANNEL, 0).page_count * column_width + 64.0f;
    renderer_draw_textured_rect(x, 512.0f, marker_width, 384.0f, 8, 1.0f, 0.0f, 0.0f, 1.0f);
}

#define building_stride 0x8C24ULL
#define mesh_material_ranges(mesh) (&SR_GLOBAL(MaterialRanges, 0x151E48E3CULL + building_stride * (int64_t)(mesh)))
#define mesh_surface_marks(mesh) (&SR_GLOBAL(SurfaceMarks, 0x151E49A44ULL + building_stride * (int64_t)(mesh)))
#define material_hidden(material) SR_GLOBAL(int32_t, 0x1A4CFFCF4ULL + 0xB8ULL * (material))
#define material_textures (&SR_GLOBAL(int32_t, 0x183EBC404ULL))
#define material_color_atlas SR_GLOBAL(int32_t, 0x183EBC41CULL)
#define material_detail_atlas SR_GLOBAL(int32_t, 0x183EBC420ULL)
#define surface_mark_material SR_GLOBAL(int32_t, 0x1A4CFF820ULL)
#define surface_mark_count SR_GLOBAL(int32_t, 0x1841FA224ULL)
#define surface_mark_queue (&SR_GLOBAL(QueuedSurfaceMark, 0x1841FA228ULL))
#define world_view_position (&SR_GLOBAL(float, 0x183F7C544ULL))

typedef struct MaterialRange {
    uint8_t material;
    uint8_t reserved[3];
    int32_t triangle_count;
    int32_t first_triangle;
} MaterialRange;

typedef struct MaterialRanges {
    int32_t count;
    MaterialRange ranges[];
} MaterialRanges;

typedef struct SurfaceMark {
    int32_t active;
    uint32_t reserved_04[5];
    float corners[4][3];
    uint32_t reserved_48[3];
} SurfaceMark;

typedef struct SurfaceMarks {
    int32_t count;
    SurfaceMark marks[];
} SurfaceMarks;

typedef struct QueuedSurfaceMark {
    float corners[4][3];
    float normal[3];
    float distance;
    uint32_t reserved_40;
} QueuedSurfaceMark;

_Static_assert(sizeof(MaterialRange) == 12, "world material range stride");
_Static_assert(sizeof(SurfaceMark) == 84, "stored surface mark stride");
_Static_assert(sizeof(QueuedSurfaceMark) == 68, "queued surface mark stride");

static void queue_surface_mark(const SurfaceMark *mark)
{
    QueuedSurfaceMark *out = &surface_mark_queue[surface_mark_count];
    memcpy(out->corners, mark->corners, sizeof out->corners);
    float delta[3];
    for (int axis = 0; axis < 3; axis++) {
        float center = ((out->corners[0][axis] + out->corners[1][axis]) + out->corners[2][axis])
                     + out->corners[3][axis];
        delta[axis] = world_view_position[axis] - center * 0.25f;
    }
    out->distance = sqrt_float((delta[1] * delta[1] + delta[0] * delta[0]) + delta[2] * delta[2]);
    math_triangle_normal(out->normal, out->corners[0], out->corners[1], out->corners[2]);
    surface_mark_count++;
}

/* 0x14011DA50. Queue the visible surface marks for distance sorting. */
void gpu_queue_block_marks(int record)
{
    const int32_t *slots = block_mesh_slots(record);
    for (int slot = 0; slot < 4; slot++) {
        int mesh = slots[slot];
        if (!slots[780 + slot] || mesh < 0)
            continue;
        int material = surface_mark_material;
        glBindTexture(GL_TEXTURE_2D, texture_records[material_textures[4 * (int64_t)material]].gl_name);
        renderer_batch->vertex_count = 0;
        renderer_batch->floats_per_vertex = 6;
        const SurfaceMarks *marks = mesh_surface_marks(mesh);
        for (int i = 0; i < marks->count; i++) {
            if (marks->marks[i].active && surface_mark_count < 0x4000)
                queue_surface_mark(&marks->marks[i]);
        }
    }
}

/* 0x14011DDB0. Bind the block's materials and draw ranges from the shared buffers. */
void gpu_draw_block_materials(int record, int position_only)
{
    enum { VERTEX_CHANNEL = 0, ELEMENT_CHANNEL = 3 };
    if (gpu_channel_immutable(VERTEX_CHANNEL) || gpu_channel_immutable(ELEMENT_CHANNEL))
        return;

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 64, NULL);
    if (!position_only) {
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 64, (const void *)(uintptr_t)36);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 64, (const void *)(uintptr_t)12);
    }

    const int32_t *slots = block_mesh_slots(record);
    for (int slot = 0; slot < 4; slot++) {
        int mesh = slots[slot];
        if (!slots[780 + slot] || mesh < 0 || gpu_allocation(VERTEX_CHANNEL, mesh).page == -1)
            continue;

        int32_t vertex_base = gpu_mesh_byte_offset(VERTEX_CHANNEL, mesh) / 64;
        int32_t index_base = gpu_mesh_byte_offset(ELEMENT_CHANNEL, mesh) / 4;
        const MaterialRanges *mesh_ranges = mesh_material_ranges(mesh);
        for (int i = 0; i < mesh_ranges->count; i++) {
            const MaterialRange *range = &mesh_ranges->ranges[i];
            uint8_t material = range->material;
            if (material_hidden(material))
                continue;
            glBindTexture(GL_TEXTURE_2D, texture_records[material_textures[4 * material]].gl_name);
            glActiveTexture(GL_TEXTURE0 + 2);
            glBindTexture(GL_TEXTURE_2D, texture_records[material_textures[4 * material + 1]].gl_name);
            glActiveTexture(GL_TEXTURE0 + 4);
            glBindTexture(GL_TEXTURE_2D_ARRAY, texture_records[material_color_atlas].gl_name);
            glActiveTexture(GL_TEXTURE0 + 5);
            glBindTexture(GL_TEXTURE_2D_ARRAY, texture_records[material_detail_atlas].gl_name);
            glActiveTexture(GL_TEXTURE0);
            int32_t first_index = add_int(index_base, multiply_int(3, range->first_triangle));
            glDrawElementsBaseVertex(GL_TRIANGLES, multiply_int(3, range->triangle_count), GL_UNSIGNED_INT,
                                    (const void *)(intptr_t)multiply_int(4, first_index), vertex_base);
        }
    }
}

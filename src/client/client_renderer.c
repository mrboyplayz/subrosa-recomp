#include "shared_client.h"
#include "../engine/world_load.h"
#include "../engine/controller_poll.h"
#include "../engine/asset_stream.h"
#include "../engine/render_debug.h"
#include "../engine/scene_queue.h"
#include "../engine/render_scene_motion.h"
#include "../engine/shader_bindings.h"
#include "../engine/render_texture_arrays.h"
#include "../engine/render_scene_hud.h"
#include "../engine/render_scene_passes.h"
#include "../engine/render_generated_text.h"
#include "../engine/render_world_stream.h"
#include "../engine/render_targets.h"
#include "../engine/renderer_state.h"
#include "../engine/render_display.h"
#include "../engine/render_maps.h"
#include "../engine/gpu_buffers.h"
#include "../engine/render_frame.h"
#include "../engine/renderer_atlas.h"
#include "../engine/renderer_boxes.h"
#include "../engine/renderer_shapes.h"
#include "../engine/camera.h"
#include "../engine/terrain_render.h"
#include "../engine/model_draw.h"
#include "../engine/renderer.h"
#include "../engine/renderer_light.h"

void sr_observe_world_frame(void)
{
  /* Observe-only recovery diagnostics: log the main-frame state once so the
     black-frame cause is decidable from the debug log. No state is changed. */
  {
    static int sr_frame_logged;
    if (!sr_frame_logged && g_150F55020 != 0)
    {
      unsigned int sr_main = dword_140404A6C[2 * g_183E97744 + 283791765];
      unsigned int sr_refl = dword_140404A6C[2 * g_183E97798 + 283791765];
      __int64 sr_st = glCheckFramebufferStatus ? glCheckFramebufferStatus(36160) : -1;
      SR_DEBUG_LOG("RENDER fbo main=%u refl=%u status=0x%llx size=%ux%u win=%ux%u",
          sr_main, sr_refl, (unsigned long long)sr_st,
          g_182A7D55C, g_182A7D560,
          g_160FC47D8, g_160FC47DC);
      SR_DEBUG_LOG("RENDER cam=(%.2f,%.2f,%.2f) mvp[0,5,10,15]=%.3f,%.3f,%.3f,%.3f draws=%u",
          g_183F7C544, g_183F7C548,
          g_183F7C54C,
          *(float *)&g_1A724E6C0, g_1A724E6D4,
          g_1A724E6E8, g_1A724E6FC,
          g_150F55020);
      SR_DEBUG_LOG("RENDER light dir=(%.3f,%.3f,%.3f) amb=(%.3f,%.3f,%.3f) dif=(%.3f,%.3f,%.3f)",
          g_18417DE78, g_18417DE7C,
          g_18417DE80,
          g_184178D40, g_184178D44,
          g_184178D48,
          g_184178D50, g_184178D54,
          g_184178D58);
      SR_DEBUG_LOG("RENDER tex normal=%u detail=%u color=%u mask=%u shadow=%u cubemap=%u "
          "prog08=%u loc(dir/amb/dif/view/mvp/mask)=%d,%d,%d,%d,%d,%d",
          dword_140404A6C[44 * g_183EBF154 + 284024944],
          dword_140404A6C[44 * g_183EBF158 + 284024944],
          dword_140404A6C[44 * g_183EBF15C + 284024944],
          dword_140404A6C[44 * g_183EBF164 + 284024944],
          dword_140404A6C[44 * shading_texture + 284024944],
          dword_140404A6C[44 * shading_cube_map + 284024944],
          terrain_program,
          (int)terrain_u_lightdirection, (int)terrain_u_lightambient,
          (int)terrain_u_lightdiffuse, (int)terrain_u_viewposition,
          (int)terrain_u_modelviewprojectionmatrix, (int)terrain_u_land_usemask);
      {
        float *sr_p = (float *)(unsigned int *)&g_1A724E580;
        float *sr_v = (float *)(unsigned int *)&g_1A724E5C0;
        float *sr_m = (float *)(unsigned int *)&g_1A724E6C0;
        SR_DEBUG_LOG("RENDER near=%.4f far=%.1f zoom=%.4f rt=%ux%u",
            g_184178D6C, g_184178D70,
            g_184178D74,
            g_182A7D55C, g_182A7D560);
        SR_DEBUG_LOG("RENDER proj =%.3f,%.3f,%.3f,%.3f | %.3f,%.3f,%.3f,%.3f | %.3f,%.3f,%.3f,%.3f | %.3f,%.3f,%.3f,%.3f",
            sr_p[0],sr_p[1],sr_p[2],sr_p[3], sr_p[4],sr_p[5],sr_p[6],sr_p[7],
            sr_p[8],sr_p[9],sr_p[10],sr_p[11], sr_p[12],sr_p[13],sr_p[14],sr_p[15]);
        SR_DEBUG_LOG("RENDER view =%.3f,%.3f,%.3f,%.3f | %.3f,%.3f,%.3f,%.3f | %.3f,%.3f,%.3f,%.3f | %.3f,%.3f,%.3f,%.3f",
            sr_v[0],sr_v[1],sr_v[2],sr_v[3], sr_v[4],sr_v[5],sr_v[6],sr_v[7],
            sr_v[8],sr_v[9],sr_v[10],sr_v[11], sr_v[12],sr_v[13],sr_v[14],sr_v[15]);
        SR_DEBUG_LOG("RENDER mvp  =%.3f,%.3f,%.3f,%.3f | %.3f,%.3f,%.3f,%.3f | %.3f,%.3f,%.3f,%.3f | %.3f,%.3f,%.3f,%.3f",
            sr_m[0],sr_m[1],sr_m[2],sr_m[3], sr_m[4],sr_m[5],sr_m[6],sr_m[7],
            sr_m[8],sr_m[9],sr_m[10],sr_m[11], sr_m[12],sr_m[13],sr_m[14],sr_m[15]);
      }
      {
        /* Terrain visibility, using the exact index math of sub_1400D22E0:
           enabled flag dword[271166189 + slot*257], sub-cell pointer
           dword[271166190 + slot*257 + j], and the -1 cull lookup
           dword[cell + 272034690 + slot*3336 + j*13]. */
        int sr_slot, sr_j, sr_cell, sr_live = 0, sr_enabled = 0;
        unsigned int sr_count = 0, sr_stride = 0, sr_first_cell = 0;
        int sr_first_slot = -1, sr_first_j = -1, sr_lod = -1;
        for (sr_slot = 0; sr_slot < 64; ++sr_slot)
        {
          if (!dword_140404A6C[271166189 + sr_slot * 257]) continue;
          ++sr_enabled;
          for (sr_j = 0; sr_j < 256; ++sr_j)
          {
            sr_cell = (int)dword_140404A6C[271166190 + sr_slot * 257 + sr_j];
            if (dword_140404A6C[sr_cell + 272034690 + sr_slot * 3336 + sr_j * 13] != -1)
            {
              if (!sr_live)
              {
                sr_first_cell = (unsigned int)sr_cell;
                sr_first_slot = sr_slot;
                sr_first_j = sr_j;
                sr_stride = dword_140404A6C[24582 * sr_cell + 271838021];
                sr_count = dword_140404A6C[24582 * sr_cell + 271838022];
                sr_lod = (int)dword_140404A6C[sr_cell + 272034690 + sr_slot * 3336 + sr_j * 13];
              }
              ++sr_live;
            }
          }
        }
        SR_DEBUG_LOG("RENDER terrain enabled-slots=%d live-subcells=%d first(cell=%u count=%u stride=%u)",
            sr_enabled, sr_live, sr_first_cell, sr_count, sr_stride);
        /* Geometry dump: chunk origins, LOD descriptor and the VBO staging
           vertex. Pointer values only (no dereference) so a bad pointer cannot
           fault the diagnostic. sub_1400D0C10 builds
           pos = origin + (cell<<7) + sample, y = heightGrid[...] + originY. */
        if (sr_first_slot >= 0)
        {
          unsigned int sr_cellu = sr_first_cell;
          float *sr_stage = (float *)&g_180E7F720;
          unsigned long long sr_grid_by_tile =
              *(unsigned long long *)&dword_140404A6C[272034683 + 3336 * (int)sr_cellu];
          unsigned long long sr_grid_by_slot =
              *(unsigned long long *)&dword_140404A6C[272034683 + 3336 * sr_first_slot];
          SR_DEBUG_LOG("RENDER geo slot=%d j=%d cell=%u lod=%d ring=%d",
              sr_first_slot, sr_first_j, sr_cellu, sr_lod,
              (int)dword_140404A6C[sr_cell + 272034690 + sr_first_slot * 3336 + sr_first_j * 13]);
          SR_DEBUG_LOG("RENDER geo origin-by-tile=(%d,%d,%d) cellZ=%d cellX=%d",
              (int)dword_140404A6C[272034677 + 3336 * (int)sr_cellu],
              (int)dword_140404A6C[272034678 + 3336 * (int)sr_cellu],
              (int)dword_140404A6C[272034679 + 3336 * (int)sr_cellu],
              (int)dword_140404A6C[272034680 + 3336 * (int)sr_cellu],
              (int)dword_140404A6C[272034681 + 3336 * (int)sr_cellu]);
          SR_DEBUG_LOG("RENDER geo origin-by-slot=(%d,%d,%d) cellZ=%d cellX=%d",
              (int)dword_140404A6C[272034677 + 3336 * sr_first_slot],
              (int)dword_140404A6C[272034678 + 3336 * sr_first_slot],
              (int)dword_140404A6C[272034679 + 3336 * sr_first_slot],
              (int)dword_140404A6C[272034680 + 3336 * sr_first_slot],
              (int)dword_140404A6C[272034681 + 3336 * sr_first_slot]);
          SR_DEBUG_LOG("RENDER geo heightgrid ptr tile=0x%llx slot=0x%llx (0=unalloc, ffff..=unset)",
              sr_grid_by_tile, sr_grid_by_slot);
          SR_DEBUG_LOG("RENDER geo loddesc verts-per-patch=%u bytes-per-patch=%u ringhead=%u",
              dword_140404A6C[24582 * sr_cellu + 271838023],
              dword_140404A6C[24582 * sr_cellu + 271838025],
              dword_140404A6C[24582 * sr_cellu + 271838026]);
          SR_DEBUG_LOG("RENDER geo staging pos=(%.2f,%.2f,%.2f) nrm=(%.2f,%.2f,%.2f)",
              sr_stage[0], sr_stage[1], sr_stage[2],
              sr_stage[3], sr_stage[4], sr_stage[5]);
          SR_DEBUG_LOG("RENDER geo vbo-ids tile: ibo=%u vbo=%u  slot: ibo=%u vbo=%u",
              dword_140404A6C[2 * dword_140404A6C[sr_cellu + 283791480] + 283793814],
              dword_140404A6C[2 * dword_140404A6C[sr_cellu + 283791752] + 283793813],
              dword_140404A6C[2 * dword_140404A6C[sr_first_slot + 283791480] + 283793814],
              dword_140404A6C[2 * dword_140404A6C[sr_first_slot + 283791752] + 283793813]);
        }
      }
      sr_frame_logged = 1;
    }
  }
}

//----- (000000014001B6A0) ----------------------------------------------------
__int64 sub_14001B6A0()
{
  render_frame_filter_cubemap();
  return 0;
}

//----- (00000001400212E0) ----------------------------------------------------
__int64 sub_1400212E0()
{
  scene_build_world_queue();
  return 0;
}

//----- (0000000140029800) ----------------------------------------------------
__int64            sub_140029800(__int64 a1, __int64 a2, int a3)
{
  return asset_transfer_items((char *)a1, (FILE *)a2, a3);
}

//----- (000000014002FA00) ----------------------------------------------------
__int64 sub_14002FA00()
{
  render_scene_follow_view();
  return 0;
}

//----- (000000014003A0F0) ----------------------------------------------------
void sub_14003A0F0()
{
  controller_poll();
}

//----- (0000000140056980) ----------------------------------------------------
__int64 sub_140056980()
{
  #ifdef SR_CLIENT_DEBUG_CONSOLE
  world_load(sr_debug_log);
  #else
  world_load(NULL);
  #endif
  return 0;
}

//----- (000000014007A8C0) ----------------------------------------------------
__int64            sub_14007A8C0(int a1, int a2, int a3, int a4, float a5, float a6, float a7)
{
  camera_begin_target_perspective(a1, a2, a3, a4, a5, a6, a7);
  return (__int64)(uintptr_t)&g_1A724E5B0;
}

//----- (000000014007D230) ----------------------------------------------------
__int64            sub_14007D230(float a1, float a2)
{
  return renderer_batch_vertex2f(a1, a2);
}

//----- (000000014007E010) ----------------------------------------------------
__int64            sub_14007E010(
        unsigned int *a1,
        _DWORD *a2,
        float a3,
        float a4,
        float a5,
        unsigned int a6,
        unsigned int a7,
        unsigned int a8)
{
  renderer_draw_wire_box_transformed((const float *)a1, (const float *)a2,
                                     a3, a4, a5, COERCE_FLOAT(a6), COERCE_FLOAT(a7), COERCE_FLOAT(a8));
  return (__int64)(uintptr_t)&g_1A724E5B0;
}

//----- (000000014007E2A0) ----------------------------------------------------
__int64            sub_14007E2A0(float *a1, __int64 a2, int a3, float a4, float a5)
{
  renderer_draw_capsule_lines(a1, (const float *)(uintptr_t)a2, a3, a4, a5);
  return 0;
}

//----- (000000014007E9D0) ----------------------------------------------------
__int64            sub_14007E9D0(unsigned int *a1, _DWORD *a2, double a3, float a4)
{
  float radius;
  memcpy(&radius, &a3, sizeof radius);
  renderer_draw_cylinder_lines((const float *)a1, (const float *)a2, radius, a4);
  return 0;
}

//----- (0000000140081DA0) ----------------------------------------------------
void            sub_140081DA0(
        float a1,
        float a2,
        double a3,
        float a4,
        unsigned int a5,
        unsigned int a6,
        unsigned int a7)
{
  float radius;
  memcpy(&radius, &a3, sizeof radius);
  renderer_draw_circle_outline(a1, a2, radius, a4, COERCE_FLOAT(a5), COERCE_FLOAT(a6), COERCE_FLOAT(a7));
}

//----- (0000000140081F20) ----------------------------------------------------
void            sub_140081F20(
        float a1,
        float a2,
        double a3,
        float a4,
        unsigned int a5,
        unsigned int a6,
        unsigned int a7)
{
  float radius;
  memcpy(&radius, &a3, sizeof radius);
  renderer_draw_circle_filled(a1, a2, radius, a4, COERCE_FLOAT(a5), COERCE_FLOAT(a6), COERCE_FLOAT(a7));
}

//----- (0000000140082110) ----------------------------------------------------
__int64            sub_140082110(float a1, float a2, float a3, float a4)
{
  renderer_draw_direction_circle(a1, a2, a3, a4);
  return 0;
}

//----- (0000000140088000) ----------------------------------------------------
void            sub_140088000(
        float a1,
        float a2,
        float a3,
        float a4,
        unsigned int a5,
        unsigned int a6,
        unsigned int a7,
        unsigned int a8)
{
  renderer_draw_direction_line(a1, a2, a3, a4, COERCE_FLOAT(a5), COERCE_FLOAT(a6),
                               COERCE_FLOAT(a7), COERCE_FLOAT(a8));
}

//----- (00000001400891B0) ----------------------------------------------------
void            sub_1400891B0(
        float a1,
        float a2,
        double a3,
        float a4,
        unsigned int a5,
        unsigned int a6,
        unsigned int a7,
        float a8)
{
  float radius;
  memcpy(&radius, &a3, sizeof radius);
  renderer_draw_spiked_circle(a1, a2, radius, a4, COERCE_FLOAT(a5), COERCE_FLOAT(a6),
                              COERCE_FLOAT(a7), a8);
}

//----- (000000014008D280) ----------------------------------------------------
void            sub_14008D280(float *a1, float a2, float a3, float a4, float a5, float a6, float a7)
{
  renderer_draw_wire_box_sized(a1, a2, a3, a4, a5, a6, a7);
}

//----- (000000014008D560) ----------------------------------------------------
void            sub_14008D560(float *a1, float a2, float a3, float a4, float a5)
{
  renderer_draw_wire_cube(a1, a2, a3, a4, a5);
}

//----- (000000014008D800) ----------------------------------------------------
__int64 sub_14008D800()
{
  render_editor_grid();
  return 0;
}

// 14008DEAD: conditional instruction was optimized away because ebx.4==2

//----- (0000000140092140) ----------------------------------------------------
__int64            sub_140092140(
        unsigned int a1,
        unsigned int *a2,
        unsigned int a3,
        unsigned int *a4,
        unsigned int *a5)
{
    return scene_queue_add(a1, a2, a3, (const float *)a4, (const float *)a5);
}

//----- (0000000140092D70) ----------------------------------------------------
__int64 sub_140092D70()
{
  render_scene_voice_indicators();
  return 0;
}

//----- (00000001400932D0) ----------------------------------------------------
_UNKNOWN **           sub_1400932D0()
{
  return (_UNKNOWN **)render_scene_interpolate();
}

//----- (0000000140093E60) ----------------------------------------------------
__int64 sub_140093E60()
{
  render_frame_update_shading_cubemap();
  return 0;
}

//----- (0000000140094A90) ----------------------------------------------------
__int64 sub_140094A90()
{
  render_scene_reflection();
  return 0;
}


//----- (00000001400990A0) ----------------------------------------------------
double            sub_1400990A0(
        int a1,
        int a2,
        __int64 a3,
        unsigned int a4,
        unsigned int a5,
        unsigned int a6,
        unsigned int a7)
{
  render_painted_material_layer(a1, a2, a4, a5, a6, a7);
  return 0.0;
}

//----- (0000000140099730) ----------------------------------------------------
double            sub_140099730(int a1, int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6)
{
  render_material_textures(a1, a2, a3, a4, a5, a6);
  return 0.0;
}

//----- (0000000140099DD0) ----------------------------------------------------
double            sub_140099DD0(int a1, int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6)
{
  render_layered_material_textures(a1, a2, a3, a4, a5, a6);
  return 0.0;
}

//----- (000000014009A5F0) ----------------------------------------------------
void            sub_14009A5F0(int a1, int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6)
{
  render_procedural_texture(a1, a2, a3, a4, a5, a6);
}

//----- (000000014009C040) ----------------------------------------------------
double            sub_14009C040(int a1, int a2)
{
  render_tile_preview(a1, a2);
  return 0.0;
}

//----- (000000014009C680) ----------------------------------------------------
__int64            sub_14009C680(int a1, int a2)
{
  render_editor_text(a1, a2);
  return 0;
}

//----- (000000014009CD10) ----------------------------------------------------
__int64            sub_14009CD10(int a1, int a2)
{
  render_text_page(a1, a2);
  return 0;
}

//----- (000000014009D210) ----------------------------------------------------
__int64            sub_14009D210(int a1, int a2)
{
  render_readme_page(a1, a2);
  return 0;
}

//----- (000000014009DA10) ----------------------------------------------------
double            sub_14009DA10(int a1, int a2)
{
  render_street_name_texture(a1, a2);
  return 0.0;
}

//----- (00000001400A0EB0) ----------------------------------------------------
void            sub_1400A0EB0(int a1)
{
  controller_vehicle_input(a1);
}

//----- (00000001400A5890) ----------------------------------------------------
void            sub_1400A5890(float *a1)
{
  renderer_compute_light_color(a1);
}

//----- (00000001400A5D30) ----------------------------------------------------
void sub_1400A5D30()
{
  renderer_compute_light_levels();
}

//----- (00000001400A6DF0) ----------------------------------------------------
__int64 sub_1400A6DF0()
{
  /* Clean implementation: src/engine/renderer_state.c, checked against the
     original executable (tools/native-compare). */
  renderer_stencil_notequal_state();
  return 0;
}

//----- (00000001400A6E90) ----------------------------------------------------
__int64 sub_1400A6E90()
{
  /* Clean implementation: src/engine/renderer_state.c. */
  renderer_stencil_equal_state();
  return 0;
}

//----- (00000001400A6F30) ----------------------------------------------------
double sub_1400A6F30()
{
  /* Clean implementation: src/engine/renderer_state.c. The original returns
     the GL stub's eax through a tail call; callers ignore it. */
  renderer_opaque_state();
  return 0.0;
}

//----- (00000001400A6FB0) ----------------------------------------------------
__int64 sub_1400A6FB0()
{
  /* Clean implementation: src/engine/renderer_state.c. */
  renderer_shadow_volume_state();
  return 0;
}

//----- (00000001400C2DB0) ----------------------------------------------------
__int64            sub_1400C2DB0(__int64 a1, __int64 a2, __int64 a3)
{
  (void)a1;
  (void)a2;
  (void)a3;
  gpu_buffer_pools_init();
  return 0;
}

//----- (00000001400D4360) ----------------------------------------------------
double            sub_1400D4360(int a1, int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6)
{
  render_map_terrain_texture(a1, a2, a3, a4, a5, a6);
  return 0.0;
}

//----- (00000001400E3AB0) ----------------------------------------------------
__int64 sub_1400E3AB0()
{
  return render_display_modes_init();
}

//----- (000000014011DA50) ----------------------------------------------------
void            sub_14011DA50(int a1)
{
  gpu_queue_block_marks(a1);
}

//----- (000000014011DDB0) ----------------------------------------------------
__int64            sub_14011DDB0(int a1, int a2)
{
  gpu_draw_block_materials(a1, a2);
  return 0;
}

//----- (000000014011E210) ----------------------------------------------------
void            sub_14011E210(int a1, __int64 a2, __int64 a3)
{
  render_world_draw_stream(a1);
}

// 14011E71A: conditional instruction was optimized away because edi.4!=0

//----- (000000014011FD00) ----------------------------------------------------
__int64 sub_14011FD00()
{
  extern void sr_observe_world_frame(void);
  render_scene_world_frame(sr_observe_world_frame);
  return 0;
}

//----- (0000000140122690) ----------------------------------------------------
__int64            sub_140122690(float a1, __int64 a2, __int64 a3)
{
  (void)a2;
  (void)a3;
  render_frame_draw_sky(a1);
  return 0;
}

//----- (0000000140122CA0) ----------------------------------------------------
double            sub_140122CA0(float a1, float *a2, __int64 a3)
{
  (void)a3;
  render_frame_draw_sky_face(a1, a2);
  return 0.0;
}

//----- (0000000140123190)
__int64 sub_140123190()
{
  render_scene_land_mask();
  return 0;
}
//----- (0000000140123F80) ----------------------------------------------------
__int64            sub_140123F80(int a1)
{
  terrain_draw_reflection(a1);
  return 0;
}

//----- (00000001401241B0) ----------------------------------------------------
double            sub_1401241B0(int a1)
{
  terrain_polygon_offset_state(a1);
  return 0.0;
}

//----- (0000000140124320) ----------------------------------------------------
__int64 sub_140124320()
{
  renderer_render_practice_map();
  return 0;
}

//----- (0000000140124AF0) ----------------------------------------------------
double            sub_140124AF0(int a1, int a2)
{
  render_frame_draw_scene_models(a1, a2);
  return 0.0;
}

//----- (0000000140124FE0) ----------------------------------------------------
__int64            sub_140124FE0(int a1, int a2, unsigned int *a3, __int64 a4)
{
  model_draw_shadow_volume(a1, a2, (const float *)a3, (const float *)(uintptr_t)a4);
  return 0;
}

//----- (0000000140125270) ----------------------------------------------------
__int64            sub_140125270(int a1, unsigned int *a2, _DWORD *a3, __int64 a4, float a5)
{
  (void)a4;
  model_draw_at(a1, (const float *)a2, (const float *)a3, a5);
  return 0;
}

//----- (00000001401253C0) ----------------------------------------------------
double sub_1401253C0()
{
  render_frame_draw_item_highlights();
  return 0.0;
}

//----- (0000000140125670) ----------------------------------------------------
__int64            sub_140125670(unsigned int *a1, float a2, int a3)
{
  model_draw_indexed_at((const float *)a1, a2, a3);
  return 0;
}

//----- (0000000140125860) ----------------------------------------------------
__int64            sub_140125860(unsigned int *a1, _DWORD *a2, float a3, int a4)
{
  model_draw_indexed_oriented((const float *)a1, (const float *)a2, a3, a4);
  return 0;
}

//----- (000000014013D1B0) ----------------------------------------------------
double sub_14013D1B0()
{
  renderer_allocate_targets();
  return 0.0;
}

//----- (0000000140144700) ----------------------------------------------------
void sub_140144700()
{
  controller_initialize();
}

// 1401449A7: control flows out of bounds to 140198F4D

//----- (000000014014B2A0) ----------------------------------------------------
// Candidate shader/camera uniform cache: resolves viewposition/viewdirection/matrices/light/sampler uniforms and sets inverse resolution.
__int64 render_cache_camera_uniforms_candidate()
{
  return renderer_cache_shader_bindings();
}


//----- (000000014014D3E0) ----------------------------------------------------
void            sub_14014D3E0(int a1, int a2)
{
    extern void texture_upload(int index, int free_pixels);
    texture_upload(a1, a2);
}

//----- (0000000140187860) ----------------------------------------------------
void            sub_140187860(int a1, float a2, float a3, float a4)
{
  renderer_draw_tile_block(a1, a2, a3, a4);
}

//----- (0000000140187A40) ----------------------------------------------------
void            sub_140187A40(_BYTE *a1, __int64 a2, float a3, float a4, float a5)
{
  renderer_draw_atlas_text((const char *)a1, (int)a2, a3, a4, a5);
}

//----- (0000000140187C70) ----------------------------------------------------
void            sub_140187C70(__int64 a1, __int64 a2, float a3, float a4, float a5)
{
  renderer_draw_layered_text((const char *)(uintptr_t)a1, (const char *)(uintptr_t)a2, a3, a4, a5);
}

//----- (0000000140189E80) ----------------------------------------------------
double            sub_140189E80(int a1, __int64 a2, __int64 a3)
{
  (void)a2;
  (void)a3;
  render_frame_draw_world_geometry(a1);
  return 0.0;
}

//----- (00000001401945F0) ----------------------------------------------------
__int64 sub_1401945F0()
{
  render_frame_draw_water();
  return 0;
}
//----- (0000000140196D60) ----------------------------------------------------
__int64            sub_140196D60(char *Buffer, FILE *Stream, int a3)
{
  return asset_transfer(Buffer, Stream, a3);
}


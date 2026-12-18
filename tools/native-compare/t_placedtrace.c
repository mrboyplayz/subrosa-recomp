// NC_WRAPPERS: 1400DA960 1400DA8E0 140033B50
#include <math.h>
#include <string.h>
#include "nc.h"
#include "collision_placed.h"

#if defined(NC_NATIVE) || defined(NC_CLIENT_WRAPPERS)
#ifdef NC_CLIENT_WRAPPERS
uint64_t sub_1400DA960(int64_t, int64_t, int64_t, float *, float *);
int64_t sub_1400DA8E0(int64_t, int64_t, float *, float *, float *, float *);
int64_t sub_140033B50(float *, int64_t, float *, float *, float *, float *, float);
#define trace_placed sub_1400DA960
#define trace_mesh sub_1400DA8E0
#define sweep_mesh sub_140033B50
#else
#define trace_placed ((uint64_t (*)(int64_t, int64_t, int64_t, float *, float *))NC_ADDR(0x1400DA960))
#define trace_mesh ((int64_t (*)(int64_t, int64_t, float *, float *, float *, float *))NC_ADDR(0x1400DA8E0))
#define sweep_mesh ((int64_t (*)(float *, int64_t, float *, float *, float *, float *, float))NC_ADDR(0x140033B50))
#endif
#define TRACE_PLACED(h,m,p,f,t) trace_placed((intptr_t)(h),(intptr_t)(m),(intptr_t)(p),f,t)
#define TRACE_MESH(h,m,p,r,f,t) trace_mesh((intptr_t)(h),(intptr_t)(m),p,r,f,t)
#define SWEEP_MESH(h,m,p,r,f,t,s) sweep_mesh((h)->point,(intptr_t)(m),p,r,f,t,s)
#else
#define TRACE_PLACED collision_trace_placed_mesh
#define TRACE_MESH collision_trace_mesh
#define SWEEP_MESH collision_capsule_mesh
#endif

static void print_trace(const char *label, int result, const CollisionMeshHit *hit)
{
    nc_line("%s %d", label, result);
    nc_floats("point", hit->point, 3);
    nc_floats("normal", hit->normal, 3);
    nc_floats("fraction", &hit->fraction, 1);
}

int main(void)
{
    nc_map_image();
    union {
        PlacedMesh mesh;
        unsigned char storage[sizeof(PlacedMesh) + 2 * sizeof(PlacedMeshGroup)];
    } fixture = {0};
    PlacedMesh *mesh = &fixture.mesh;
    float points[512][3] = {
        {0,0,0}, {4,0,0}, {4,4,0}, {0,4,0},
        {0,0,2}, {4,0,2}, {4,4,2}, {0,4,2},
    };
    float rotation[9] = {0,1,0, -1,0,0, 0,0,1};
    mesh->points = points;
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 1);
        CollisionMeshFace faces[] = {
            {.corner_count = 4, .corner = {0, 1, 2, 3}},
            {.corner_count = 4, .corner = {4, 5, 6, 7}},
        };
        mesh->point_count = n % 16 == 9 ? 512 : 8;
        mesh->group_count = 2;
        mesh->groups[0] = (PlacedMeshGroup){.face_count = 1, .faces = &faces[0]};
        mesh->groups[1] = (PlacedMeshGroup){.face_count = 1, .faces = &faces[1]};
        float x = 3.0f, y = 1.0f, z0 = -2.0f, z1 = 5.0f;
        points[4][2] = 2.0f;
        switch (n % 16) {
        case 0: mesh->group_count = 0; break;
        case 1: mesh->group_count = -1; break;
        case 2: mesh->groups[0].face_count = -1; break;
        case 3: x = 1; y = 3; break; /* Quad's second half only. */
        case 4: x = 1; y = 3; faces[0].corner_count = 3; break;
        case 5: z0 = 5; z1 = -2; break;
        case 6: z1 = 0; break; /* A segment ending on the first face. */
        case 7: z0 = 0; break;
        case 8: faces[0].corner[2] = 1; break; /* Degenerate first triangle. */
        case 9:
            memcpy(points[511], points[0], sizeof points[511]);
            faces[0].corner[0] = 511;
            break;
        case 10: z1 = z0; break;
        case 11: points[4][2] = NAN; break;
        case 12: mesh->groups[0].face_count = 2; mesh->group_count = 1; break;
        case 13: z0 = 1.75f; break;
        case 14: x = 6; y = -3; break;
        case 15:
            x = nc_float_plain(-1, 5);
            y = nc_float_plain(-1, 5);
            z0 = nc_float_plain(-3, 5);
            z1 = nc_float_plain(-3, 5);
            break;
        }
        float from[3] = {x, y, z0}, to[3] = {x, y, z1};
        float position[3] = {nc_float_plain(-2, 2), nc_float_plain(-2, 2), 1};
        float world_from[3] = {position[0] - y, position[1] + x, position[2] + z0};
        float world_to[3] = {world_from[0], world_from[1], position[2] + z1};
        float radius = n % 7 == 0 ? 0.0f : nc_float_plain(0.25f, 1.5f);
        CollisionMeshHit line;
        PlacedMeshHit capsule;
        nc_line("case %d", n);
        memset(&line, 0xA5, sizeof line);
        int result = TRACE_PLACED(&line, mesh, points, from, to);
        print_trace("placed", result, &line);
        memset(&line, 0xA5, sizeof line);
        result = TRACE_MESH(&line, mesh, position, rotation, world_from, world_to);
        print_trace("transformed", result, &line);
        memset(&capsule, 0xA5, sizeof capsule);
        result = SWEEP_MESH(&capsule, mesh, position, rotation, world_from, world_to, radius);
        nc_line("capsule %d padding %08x", result, capsule.unknown_18);
        nc_floats("point", capsule.point, 3);
        nc_floats("normal", capsule.normal, 3);
        nc_floats("distance", &capsule.distance, 1);
    }
    return 0;
}

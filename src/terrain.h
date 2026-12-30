#ifndef MOH_TERRAIN_H
#define MOH_TERRAIN_H

#include "psx.h"
#include "game_types.h"
#include "models.h"

typedef struct TSP_ANIMATION
{
    uint32 indices_offset, frames_offset;
    uint32 mode, id, frame, step;
    uint16 frame_count, face_count;
} TSP_ANIMATION;

typedef struct
{
    TSP_ANIMATION entries[32];
    uint32 count;
} TSP_ANIMATIONS;

typedef struct TSP_VERTEX
{
    uint32 xy, z_pad, color;
} TSP_VERTEX;

typedef struct TSP_FACE
{
    uint16 vertex[3], uv[3], clut, page_flags;
} TSP_FACE;

typedef struct TSP_NODE
{
    sint16 bounds[6];
    uint32 visibility, regions, face_count;
    const TSP_FACE *faces;
    const struct TSP_NODE *children[3];
} TSP_NODE;

typedef struct TSP_REGION
{
    uint32 reservation, allocation, bytes, streaming, model_allocation;
    uint8 file[95631];
    const TSP_NODE *root;
    TSP_NODE nodes[453];
    uint32 vertex_count;
    TSP_VERTEX vertices[2344];
    uint32 face_count;
    TSP_FACE faces[2372];
} TSP_REGION;

typedef struct
{
    TSP_REGION regions[4];
    TSP_ANIMATIONS anims[4];
    uint8 frames[99];
    char prefix[128];
    uint32 file_count, slot_count, first_file, packet_bytes, largest_file, reading;
    sint16 requested[4];
    uint32 has_request;
    uint32 initial[4], loaded[4];
    uint32 missing_count, missing[4];
    uint32 replaceable_count, replaceable[4];
} LEVEL_COMPARTMENTS;

extern LEVEL_COMPARTMENTS compartments;

void stream_compartment_file(uint32 peer_overlay, const char *filename, uint32 filename_bytes, uint32 idx);
char *compartment_filename(sint32 number);
void load_compartment_file(uint32 peer_overlay, const char *filename, uint32 filename_bytes, uint32 idx);
uint32 bsp_require_live_res(const TSP_REGION *region, uint32 pending_capacity);
void tsp_res_forget(uint32 allocation);
TSP_REGION *tsp_region(uint32 idx);
TSP_VERTEX *tsp_vertex(TSP_REGION *region, uint32 idx);
void tsp_apply_face_frame(uint32 slot, const TSP_ANIMATION *anim);
void decode_tsp_geometry(TSP_REGION *region, uint32 idx);
void read_tsp_file(uint32 image, const char *filename, uint32 filename_bytes, TSP_REGION *region);
void load_triangle_vertices(const SCENE_MATERIAL *material, uint32 packed);
void visibility_project(const uint32 point[2]);
uint32 model_visibility_bounds(uint32 peer_overlay, const uint16 *minimum, const uint16 *maximum);

#endif

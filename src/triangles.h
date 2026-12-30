#ifndef MOH_TRIANGLES_H
#define MOH_TRIANGLES_H

#include "psx.h"
#include "game_types.h"
#include "terrain.h"

enum
{
    VISIBLE_LEAF_LIMIT = 1000
};

typedef struct
{
    uint32 near_depth, subdiv_depth, crouch_subdiv, debug_mode, alternate_walk;
    uint32 ignore_regions, region_bits, region_mask;
    uint8 explosion_ticks;
    uint32 light_enabled, radius_sq, colors_changed;
    uint16 radius;
    uint8 light_rgb[3];
    uint32 count;
    const struct TSP_NODE *leaves[VISIBLE_LEAF_LIMIT];
} TERRAIN_RENDER;

/* eight-byte hit copies include the preceding projection or pose halfword */
typedef struct TSP_TRIANGLE
{
    SHORT_AXES pos[3];
    uint16 depth[3], uv[3], clut, page;
    uint32 scr[3], color[3];
} TSP_TRIANGLE;

typedef struct TSP_VIEW
{
    TSP_TRIANGLE face;
    uint16 next_ids[3], width, height;
    SHORT_AXES center, minimum, maximum;
    uint32 near_depth, avg;
} TSP_VIEW;

extern TERRAIN_RENDER terrain;

uint32 multiplayer_draw_tsp_triangles(uint32 packet, uint32 end, TSP_REGION *region, uint32 *ordering_table);
uint32 level_draw_tsp_triangles(uint32 packet, uint32 end, TSP_REGION *region, uint32 *ordering_table);

#endif

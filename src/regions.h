#ifndef MOH_REGIONS_H
#define MOH_REGIONS_H

#include "psx.h"
#include "game_types.h"
#include "terrain.h"

typedef struct VIEW_PLANE
{
    AXIS_VECTOR point, n;
    uint32 distance;
} VIEW_PLANE;

typedef struct VIEW_FRUSTUM
{
    AXIS_VECTOR pos, focus, up, ahead, extent;
    uint32 proj, far_depth, count, heap_reservation;
    VIEW_PLANE planes[6];
} VIEW_FRUSTUM;

void multiplayer_walk_visible_tree(const TSP_REGION *region);

#endif

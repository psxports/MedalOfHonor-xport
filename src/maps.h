#ifndef MOH_MAPS_H
#define MOH_MAPS_H

#include "psx.h"

typedef struct
{
    uint32 mission;
    uint32 level;
    uint32 lives;
    uint8 difficulty;
    uint8 perfect;
} LEVEL_SELECTION;

extern LEVEL_SELECTION level_selection;

#endif

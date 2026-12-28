#ifndef MOH_SHELL_LOADING_H
#define MOH_SHELL_LOADING_H

#include "psx.h"
#include "game_types.h"

typedef struct
{
    SHELL_TEXTURE_LIST *images[2];
    uint32 mode, progress, page, use_mgs;
    uint8 initialized, initial, brightness;
    uint8 entry_color[3], exit_color[3];
} SHELL_LOADING;

void shell_update_loading(uint32 mode);

#endif

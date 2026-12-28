#ifndef MOH_GAME_MAIN_H
#define MOH_GAME_MAIN_H

#include "psx.h"
#include "maps.h"

typedef struct
{
    uint32 mission, stage;
    uint8 mode, music_volume, effects_volume, difficulty, lives;
    uint8 perfect, game, stereo, impact_effect_mode, auto_aim;
} LEVEL_PARAMETERS;

typedef struct
{
    uint32 uniforms[2], weapon_set;
    sint32 tex_variant;
} LEVEL_ASSETS;

extern uint32 active_module;
extern LEVEL_PARAMETERS level_parameters;
extern LEVEL_ASSETS level_assets;

void game_mark_initialized(void);
void run_module_loop(uint32 module, LEVEL_SELECTION *selection);
void game_start_modules(void);
void require_active_level(uint32 module);
void bios_exit(sint32 status);
void random_reset(void);
void random_seed(uint32 seed);
uint32 random_next(void);
void xport_main(void);

#endif

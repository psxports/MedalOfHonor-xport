#ifndef MOH_LEVEL_BODY_H
#define MOH_LEVEL_BODY_H

#include "psx.h"
#include "models.h"

void level_draw_player(uint32 object);
uint32 level_count_scripted_action(uint32 owner);
void level_add_score(uint32 object, uint32 delta);
void level_apply_damage(uint32 victim, uint32 damage, uint32 attacker);
void level_after_graphics_reset(void);
uint32 level_restart_life(void);
SCENE_DESCRIPTOR *level_find_player_desc(sint32 id);
void level_start_life(void);
void level_register_players_ammo(void);
uint32 level_create_player(void);
void level_setup_player(uint32 player);

#endif

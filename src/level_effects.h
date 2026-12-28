#ifndef MOH_LEVEL_EFFECTS_H
#define MOH_LEVEL_EFFECTS_H

#include "psx.h"
#include "actors.h"
#include "effects.h"
#include "game_types.h"
#include "models.h"
#include "surfaces.h"

void level_clear_impact_marks(void);
void level_draw_impact_marks(void);
void level_play_impact_sparks(uint32 object);
uint32 level_place_impact_mark(struct ACTOR_IMPACT *impact);
void level_spawn_rotating_quad(ROTATING_QUAD *pool, const uint32 pos[3]);
void level_spawn_impact_trails(IMPACT_TRAIL *pool, const uint32 pos[3], sint32 count, uint32 lifetime, uint32 horizontal_spread, uint32 vertical_spread, uint32 size, uint32 acceleration, uint32 extra_flags);
void level_draw_rotating_quads(ROTATING_QUAD *effects);
void level_draw_impact_trails(IMPACT_TRAIL *effects);
uint32 level_update_rotating_quads(ROTATING_QUAD *effects);
uint32 level_update_impact_trails(uint32 object, IMPACT_TRAIL *effects);
void level_init_effect_tex(struct EFFECT_TEXTURE *tex, uint32 x, uint32 y, uint32 width, uint32 height, uint32 stride, uint32 clut_x, uint32 clut_y, uint32 blend, uint32 frames);
uint32 level_draw_effect_quad(const uint32 *pos, uint32 scale, uint32 rot, const uint8 *color, struct EFFECT_TEXTURE *tex, POLY_FT4 *poly, uint32 rate, uint32 depth_bias, uint32 vertical_scale, uint32 centered);
uint32 level_create_light_actor(SCENE_DESCRIPTOR *trigger, SCENE_MATERIAL *material);
void level_init_muzzle_flash(struct MUZZLE_FLASH *effect, uint32 owner, struct ACTOR_PART *slot, uint32 bone, const struct MUZZLE_OFFSET *offset);
void level_draw_muzzle_flash(struct MUZZLE_FLASH *effect);
void level_trigger_muzzle_flash(struct MUZZLE_FLASH *effect);

#endif

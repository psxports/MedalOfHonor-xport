#ifndef MOH_LEVEL2P_EFFECTS_H
#define MOH_LEVEL2P_EFFECTS_H

#include "psx.h"
#include "actors.h"
#include "effects.h"
#include "game_types.h"
#include "surfaces.h"

uint32 multiplayer_place_impact_mark(struct ACTOR_IMPACT *vector);
void multiplayer_draw_impact_marks(void);
void multiplayer_clear_impact_marks(void);
void multiplayer_play_impact_sparks(uint32 owner);
uint32 effect_clip_code(sint32 x, sint32 y, sint32 width, sint32 height);
void multiplayer_init_effect_tex(struct EFFECT_TEXTURE *tex, uint32 x, uint32 y, uint32 width, uint32 height, uint32 stride, uint32 clut_x, uint32 clut_y, uint32 blend, uint32 frames);
uint32 multiplayer_draw_effect_quad(const uint32 *pos, uint32 scale, uint32 angle, const uint8 *color, struct EFFECT_TEXTURE *tex, POLY_FT4 *poly, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered);
void multiplayer_init_muzzle_flash(struct MUZZLE_FLASH *effect, uint32 owner, struct ACTOR_PART *slot, uint32 bone, const struct MUZZLE_OFFSET *offset);
void multiplayer_draw_muzzle_flash(struct MUZZLE_FLASH *effect);
void multiplayer_trigger_muzzle_flash(struct MUZZLE_FLASH *effect);

#endif

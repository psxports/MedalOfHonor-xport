#ifndef MOH_GRAPHICS_H
#define MOH_GRAPHICS_H

#include "psx.h"

uint16 tex_clut_id(sint32 x, sint32 y);
void game_init_line(LINE_F2 *packet);
uint16 upload_pal_256(const uint8 *pal, sint32 x, sint32 y);
uint16 upload_pal_16(const uint8 *pal, sint32 x, sint32 y);
void level_set_fog_near(sint32 distance, sint32 proj);
DISPENV *game_put_disp_env(DISPENV *environment);
DRAWENV *game_put_draw_env(DRAWENV *environment);
uint32 reset_graphics(uint32 mode);
void clear_draw_callback(void);
uint32 multiplayer_merge_primitives(uint32 *ordering_tag, uint32 *last, uint32 *end);
uint32 level_merge_primitives(uint32 *ordering_tag, uint32 *last, uint32 *end);

#endif

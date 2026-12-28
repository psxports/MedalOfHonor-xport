#ifndef MOH_LEVEL_HUD_H
#define MOH_LEVEL_HUD_H

#include "psx.h"

uint32 level_fade_scr(uint32 width, uint32 height, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 fade_target);
uint32 level_create_scr_flash(uint32 flags, uint32 delay, uint32 duration, uint32 hold, uint32 r, uint32 g, uint32 b, uint32 target_r, uint32 target_g, uint32 target_b);
uint32 level_create_fade(uint32 flags, uint32 delay, uint32 duration, uint32 hold, uint32 r, uint32 g, uint32 b, uint32 end_r, uint32 end_g, uint32 end_b, const PSX_RECT *rect);
uint32 level_find_fade(void);
uint32 level_draw_scope(uint32 owner);
void level_clear_hud_packets(void);
void level_draw_player_overlay(uint32 object);
void level_draw_hud_packets(void);
void level_init_health_ring(uint32 color);
void level_draw_health_ring(uint32 object);
uint32 level_create_panel(uint32 x, uint32 y, uint32 width, uint32 height, uint32 border, uint32 r, uint32 g, uint32 b, uint32 count, uint32 blend, uint32 mask);
void level_remove_panel(uint32 idx);
void level_draw_panels(uint32 channel);
void level_center_reticle(uint32 object, uint32 pad_idx);
void level_draw_reticle(uint32 object, uint32 first_bone, uint32 second_bone);
void level_update_ammo_text(uint32 owner);
void level_register_ammo_text(uint32 player);
void level_add_ammo(uint32 object, uint32 idx, uint32 amount);
void level_init_ammo_labels(void);
void level_update_ammo_icon(uint32 player);
void level_before_text_cleanup(void);
void level_clear_text(void);
void level_remove_text_id(uint32 text_id);
uint32 level_add_fading_text(const char *text, uint32 x, uint32 y, uint32 r, uint32 g, uint32 b, uint32 kind, uint32 lifetime, uint32 identifier, uint32 mask, uint32 fade_timer, uint32 hold_duration, uint32 r_step, uint32 g_step, uint32 b_step, uint8 *id_out);
void level_update_text(void);
sint32 level_add_text(const char *text, uint32 x, uint32 y, uint32 r, uint32 g, uint32 b, uint32 kind, uint32 duration, uint32 identifier, uint32 mask, uint8 *id_out);
sint32 level_draw_text(uint32 *ordering_table, uint32 packet_idx, uint32 channel);

#endif

#ifndef MOH_LEVEL2P_HUD_H
#define MOH_LEVEL2P_HUD_H

#include "psx.h"
#include "hud.h"

uint32 multiplayer_find_fade(void);
uint32 multiplayer_create_fade(uint32 flags, uint32 delay, uint32 duration, uint32 hold, uint32 r, uint32 g, uint32 b, uint32 target_r, uint32 target_g, uint32 target_b, const PSX_RECT *rect);
uint32 multiplayer_fade_scr(uint32 width, uint32 height, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 fade_target);
uint32 multiplayer_create_scr_flash(uint32 flags, uint32 delay, uint32 duration, uint32 hold, uint32 r, uint32 g, uint32 b, uint32 target_r, uint32 target_g, uint32 target_b);
void multiplayer_draw_scope(uint32 owner);
void multiplayer_draw_hud_packets(void);
void multiplayer_draw_player_overlay(uint32 owner);
void multiplayer_draw_health_ring(uint32 owner);
void multiplayer_init_health_ring(uint32 channel);
void multiplayer_clear_hud_packets(void);
PLAYER_HUD *player_hud(uint32 port);
uint32 multiplayer_create_panel(uint32 x, uint32 y, uint32 width, uint32 height, uint32 border, uint32 r, uint32 g, uint32 b, uint32 count, uint32 blend, uint32 mask);
void multiplayer_draw_panels(uint32 channel);
void multiplayer_remove_panel(uint32 idx);
uint32 multiplayer_draw_radar(uint32 owner, uint32 channel, uint32 *ordering_table, uint32 buffer);
void multiplayer_init_radar(uint32 channel);
void multiplayer_draw_reticle(uint32 object, uint32 first_bone, uint32 second_bone);
void multiplayer_center_reticle(uint32 owner, uint32 pad_idx);
void multiplayer_update_ammo_icon(uint32 owner);
void multiplayer_register_ammo_text(uint32 owner);
void multiplayer_init_ammo_labels(void);
void multiplayer_add_ammo(uint32 owner, uint32 idx, uint32 amount);
void multiplayer_update_ammo_text(uint32 owner);
void multiplayer_remove_text_id(uint32 text_id);
sint32 multiplayer_draw_text(uint32 *ordering_table, uint32 packet_idx, uint32 channel);
void multiplayer_clear_text(void);
uint32 multiplayer_add_fading_text(const char *text, uint32 x, uint32 y, uint32 r, uint32 g, uint32 b, uint32 kind, uint32 lifetime, uint32 identifier, uint32 mask, uint32 fade_timer, uint32 hold_duration, uint32 r_step, uint32 g_step, uint32 b_step, uint8 *id_out);
void multiplayer_update_text(void);
void multiplayer_before_text_cleanup(void);
sint32 multiplayer_add_text(const char *text, uint32 x, uint32 y, uint32 r, uint32 g, uint32 b, uint32 kind, uint32 duration, uint32 identifier, uint32 mask, uint8 *id_out);

#endif

#ifndef MOH_LEVEL2P_DISPLAY_H
#define MOH_LEVEL2P_DISPLAY_H

#include "psx.h"
#include "render.h"

void multiplayer_update_scene_colors(uint32 owner);
uint32 multiplayer_upload_taf_images(const uint8 *taf, uint32 bytes);
void multiplayer_upload_taf_banks(const uint8 *table, uint32 bytes, uint32 first_slot);
void multiplayer_prepare_night_sky(void);
void multiplayer_prepare_sky_gradient(void);
void multiplayer_initialize_disp(uint32 width, uint32 height, uint32 distance);
void multiplayer_submit_view1(void);
void multiplayer_draw_scene(void);
void multiplayer_set_clear_color(void);
void multiplayer_set_viewport_height(void);
void multiplayer_present(DISPENV *environment);
void multiplayer_select_packet_buffer(uint32 buffer);
uint32 multiplayer_packet_cursor(uint32 buffer, uint32 *limit);
void multiplayer_commit_packets(uint32 cursor);
MODEL_ORDERING *player_body_ordering(uint32 object);

#endif

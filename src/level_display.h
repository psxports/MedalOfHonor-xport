#ifndef MOH_LEVEL_DISPLAY_H
#define MOH_LEVEL_DISPLAY_H

#include "psx.h"

void level_update_scene_colors(uint32 object);
uint32 level_upload_taf_images(const uint8 *taf, uint32 bytes);
void level_upload_taf_banks(const uint8 *table, uint32 bytes, uint32 first_slot);
void level_prepare_night_sky(void);
void level_prepare_sky_gradient(void);
void level_draw_sky_gradient(void);
uint32 level_draw_background(void);
void level_set_clear_color(void);
void level_draw_scene(void);
void level_initialize_disp(uint32 width, uint32 height, uint32 depth);
uint32 level_packet_cursor(uint32 packet_idx, uint32 *limit);
void level_commit_packets(uint32 cursor);
void level_select_packet_buffer(uint32 packet_idx);

#endif

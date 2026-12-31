#ifndef MOH_LEVEL_MUSIC_H
#define MOH_LEVEL_MUSIC_H

#include "psx.h"

void level_music_transfer_complete(void);
void level_music_irq(void);
uint32 level_start_music_stream(const char *filename, uint32 filename_bytes);
void level_reserve_music_blocks(void);
void music_start_cur_path(void);
void level_pan_voice(uint32 voice, sint16 *left_out, sint16 *right_out, sint32 mode);
void level_stop_music(void);
uint32 level_create_voice_actor(uint32 kind, sint32 identifier, uint32 delay, uint32 delay_random, uint32 volume, uint32 volume_random, uint32 pitch, uint32 pitch_random, uint32 point_idx);
void level_select_voice_point(uint32 selector);
uint32 level_create_delayed_sound(uint32 owner, uint32 pos[3], uint32 kind);
void level_reset_audio_banks(void);
sint32 level_play_voice_zero(uint32 bank, sint32 sample, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 ramp_limit, uint32 repeat, uint32 mode, uint32 flags);
void level_play_projectile_sounds(uint32 owner);
sint32 level_upload_sample_bank(const uint8 *vab, uint32 bytes, uint32 slot);
void level_initialize_audio(void);
void level_fade_object_voices(uint32 object, uint32 fade_len);
sint32 level_play_voice(uint32 bank, sint32 sample, uint32 object, uint32 volume, uint32 volume_random, uint32 pitch, uint32 pitch_random, uint32 ramp_limit, uint32 repeat, uint32 distance_mode, uint32 flags);
void level_update_voices(void);
void level_detach_object_voices(uint32 object);
void level_stop_effect_voices(void);
void level_stop_voice(uint32 voice);
void spu_level_irq_callback(void);
void spu_level_transfer_callback(void);

#endif

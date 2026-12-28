#ifndef MOH_LEVEL2P_MUSIC_H
#define MOH_LEVEL2P_MUSIC_H

#include "psx.h"

typedef struct
{
    uint32 mission, stage;
} MUSIC_MAP;

extern const MUSIC_MAP multiplayer_music_maps[7];

void multiplayer_music_transfer_complete(void);
void multiplayer_music_irq(void);
uint32 multiplayer_start_music_stream(const char *filename, uint32 filename_bytes);
void multiplayer_stop_music(void);
void multiplayer_reserve_music_blocks(void);
uint32 multiplayer_create_delayed_sound(uint32 owner, uint32 point[3], uint32 pitch);
void multiplayer_stop_voice(uint32 channel);
void multiplayer_play_projectile_sounds(uint32 owner);
sint32 multiplayer_play_voice(uint32 bank, uint32 choice, uint32 owner, uint32 volume, uint32 volume_variation, uint32 pitch, uint32 pitch_variation, uint32 ramp_limit, uint32 repeat, uint32 distance_mode, uint32 flags);
void multiplayer_detach_object_voices(uint32 owner);
void multiplayer_initialize_audio(void);
void multiplayer_stop_effect_voices(void);
sint32 multiplayer_upload_sample_bank(const uint8 *vab, uint32 bytes, uint32 slot);
void multiplayer_update_voices(void);
void multiplayer_fade_object_voices(uint32 owner, uint32 fade);
void multiplayer_reset_audio_banks(void);
void spu_level2p_irq_callback(void);
void spu_level2p_transfer_callback(void);

#endif

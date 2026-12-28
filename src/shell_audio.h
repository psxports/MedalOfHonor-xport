#ifndef MOH_SHELL_AUDIO_H
#define MOH_SHELL_AUDIO_H

#include "psx.h"
#include "shell_archive.h"

typedef struct
{
    uint8 *header;
    uint32 spu_addr;
    uint16 sample_units[256];
    uint16 pitch[256];
    sint16 bank;
    uint8 loaded;
} SHELL_VAB;

typedef struct
{
    uint32 voices[53];
    uint32 rate, variation;
    sint16 slot;
    uint16 count;
    uint8 left, right;
} SHELL_SOUND_BANK;

typedef struct
{
    SHELL_SOUND_BANK *bank;
    SHELL_VAB slots[16];
    uint8 available[16];
    uint8 key_status[24], muted[24];
    uint8 cd_gain, effect_gain, init_stereo, stereo, mute, serial_volume;
    uint16 initial_volume, effect_volume;
    uint32 last_voice;
    sint32 error;
} SHELL_AUDIO;

extern SHELL_AUDIO shell_audio;

void shell_mix_cd_audio(uint8 volume, uint8 crossmix);
void shell_init_audio(void);
void shell_apply_audio(void);
void shell_play_sample(sint32 sample);
void shell_play_anim_sound(sint32 sample);
void shell_set_voice_volume(uint32 voice, sint16 volume);
void shell_shutdown_audio(void);
void vab_check_close_profile(sint16 bank);
void shell_reset_vab_slots(void);
uint16 vab_sample_pitch(uint32 sample, uint32 programs, const uint8 *header, const uint8 *keys);
SHELL_SOUND_BANK *shell_load_sound_bank(const SHELL_ARCHIVE_ENTRY *entry);
sint32 shell_close_sound_bank(void);
void shell_free_vab_headers(void);

#endif

#ifndef MOH_AUDIO_H
#define MOH_AUDIO_H

#include "psx.h"
#include "game_types.h"

typedef struct
{
    uint32 spu_address, loaded;
    sint16 result;
    uint16 sample_units[256];
    sint16 pitch[256];
} LEVEL_SAMPLE_BANK;

typedef struct
{
    uint32 flags, owner, sample;
    sint16 bank;
    uint8 repeat, ramp_limit, ramp_counter, fade_len, fade_remaining, distance_mode;
    uint32 scaled_volume, volume, spread, pitch, variation;
    uint16 age;
    SHORT_AXES pos;
} LEVEL_VOICE;

typedef struct
{
    uint32 lifetime, pitch, owner_handle;
} DELAYED_SOUND;

typedef struct
{
    sint16 left, right;
    uint16 pitch;
} PAUSED_VOICE;

typedef struct
{
    sint8 bank, sample;
    uint8 ramp_limit, repeat;
    uint32 owner_handle, volume, spread, pitch, variation, distance_mode, flags;
    sint16 active, delay;
} QUEUED_VOICE;

typedef struct
{
    QUEUED_VOICE recs[8];
    uint32 read_idx, write_idx;
    sint32 channel;
    uint32 waiting, due;
} VOICE_QUEUE;

typedef struct
{
    VOICE_QUEUE queue;
    LEVEL_VOICE voices[24];
    PAUSED_VOICE paused[24];
    uint32 voices_saved, paused_clock, music_requested, music_started;
    uint32 starting_life, music_deferred;
    LEVEL_SAMPLE_BANK banks[8];
    uint32 next_spu_address;
    uint32 blocks[2];
    uint32 transfer_pending, remaining, track_bytes, cursor;
    uint8 samples[0xA000];
    uint32 pending_keys, pan_step;
    uint8 block, key_status[24];
} LEVEL_AUDIO;

extern LEVEL_AUDIO level_audio;

void sound_capture_paused_voice(uint32 voice);
void spu_voice_adsr(sint32 voice, uint16 attack, uint16 decay, uint16 sustain, uint16 release, uint16 level, sint32 attack_mode, sint32 sustain_mode, sint32 release_mode);

#endif

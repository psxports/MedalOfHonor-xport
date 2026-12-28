#include "level2p_music.h"

#include <stdio.h>
#include <string.h>

#include "psx_spu.h"

#include "actors.h"
#include "assets.h"
#include "audio.h"
#include "callbacks.h"
#include "diagnostics.h"
#include "game_main.h"
#include "level2p_actors.h"
#include "level2p_scene.h"
#include "level2p_world.h"
#include "shell_audio.h"
#include "shell_progress.h"
#include "sound.h"
#include "terrain.h"

static void multiplayer_rewind_music(void);
static sint32 multiplayer_find_free_voice(void);
static void multiplayer_start_sample(uint32 bank, uint32 choice, uint32 channel, uint32 left, uint32 right, uint32 pitch_scale, uint32 pitch_variation);
static void multiplayer_pan_voice(uint32 channel, sint16 *left_out, sint16 *right_out, sint32 mode);
static void multiplayer_release_sample_bank(uint32 idx);
static void multiplayer_reset_bank_slots(void);
static uint32 multiplayer_sample_pitch(uint32 sample, uint32 programs, const uint8 *header);
static sint32 multiplayer_restart_voice(uint32 bank, uint32 choice, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 unused_ramp_limit, uint32 repeat, uint32 channel, uint32 mode);
static void multiplayer_queue_voice_stop(uint32 channel, uint32 *mask);

const MUSIC_MAP multiplayer_music_maps[7] = {
    {5,  3},
    {2,  2},
    {4,  1},
    {5,  1},
    {12, 5},
    {1,  1},
    {9,  2},
};

void multiplayer_music_transfer_complete(void)
{
    uint32 head, tail;
    FUNCTION_MARKER(0x80089188, "LEVEL2P.BIN");
    head = level_files.streams[1].size;
    tail = level_files.streams[1].consumed;
    if (level_audio.cursor != 0)
    {
        level_audio.cursor = 0;
        if ((sint32)(head - tail) < 0xA000)
        {
            printf("Replaying audio from start in frame %d\n", (sint32)level_timing.frames);
            multiplayer_rewind_music();
        }
        else
        {
            multiplayer_refill_music(1, 0xA000);
        }
    }
    else
    {
        if ((sint32)(head - tail) < 0xA000)
            multiplayer_rewind_music();
        level_audio.cursor += 0x5000;
    }
    level_audio.remaining -= 0x5000;
    sound_set_irq_mode(1);
}

void multiplayer_music_irq(void)
{
    FUNCTION_MARKER(0x80089268, "LEVEL2P.BIN");
    level_audio.transfer_pending = 1;
    sound_set_irq_mode(0);
    SpuSetTransferStartAddr(level_audio.blocks[level_audio.block]);
    sound_set_irq_address(level_audio.blocks[level_audio.block] + 32);
    level_audio.block ^= 1;
}

static void multiplayer_rewind_music(void)
{
    uint32 size;
    FUNCTION_MARKER(0x80089494, "LEVEL2P.BIN");
    size = level_files.streams[1].size;
    level_files.streams[1].consumed = 0;
    level_audio.track_bytes = size;
    level_audio.remaining = size;
    level_files.streams[1].offset = 0;
    multiplayer_refill_music(1, 0xA000);
}

static void multiplayer_start_music_voice(uint32 channel)
{
    uint32 setting;
    sint16 volume;
    FUNCTION_MARKER(0x800894E8, "LEVEL2P.BIN");
    setting = game_settings.music_volume;
    SpuSetVoiceStartAddr((sint32)channel, level_audio.blocks[level_audio.block]);
    switch (setting)
    {
        case 1:
            volume = 0x800;
            break;
        case 2:
            volume = 0x1000;
            break;
        case 3:
            volume = 0x2000;
            break;
        case 4:
            volume = 0x3000;
            break;
        case 5:
            volume = 0x3800;
            break;
        case 6:
            volume = 0x3FFF;
            break;
        default:
            volume = 0;
            break;
    }
    SpuSetVoiceVolume((sint32)channel, volume, volume);
    SpuSetVoicePitch((sint32)channel, 0x800);
    spu_voice_adsr((sint32)channel, 0, 0, 0, 3, 15, 1, 1, 3);
    SpuSetKey(1, 1u << (channel & 31));
}

uint32 multiplayer_start_music_stream(const char *filename, uint32 filename_bytes)
{
    FUNCTION_MARKER(0x800892E8, "LEVEL2P.BIN");
    uint32 size;
    sound_set_irq_mode(0);
    SpuSetTransferMode(1);
    level_audio.block = 0;
    for (;;)
    {
        if (multiplayer_begin_stream(filename, filename_bytes, 1, 0xA000, level_audio.samples))
            break;
        fputs("\nWARNING:Audio Stream failed to read from CD. Retrying might screw it up. Retrying...\n", stdout);
        stop_disc_service();
        multiplayer_initialize_files();
    }
    size = level_files.streams[1].size;
    level_audio.cursor = 0;
    level_audio.track_bytes = size;
    level_audio.remaining = size;
    multiplayer_wait_for_read();
    require_active_level(2);
    sound_set_transfer_callback(NULL);
    SpuSetTransferStartAddr(level_audio.blocks[0]);
    sound_upload_samples(level_audio.samples + level_audio.cursor, 0x5000);
    size = level_audio.remaining;
    level_audio.cursor += 0x5000;
    level_audio.remaining = size - 0x5000;
    SpuIsTransferCompleted(1);
    SpuSetTransferStartAddr(level_audio.blocks[1]);
    level_audio.samples[level_audio.cursor + 0x4FF1] = 3;
    sound_upload_samples(level_audio.samples + level_audio.cursor, 0x5000);
    size = level_audio.remaining;
    level_audio.cursor = 0;
    level_audio.remaining = size - 0x5000;
    SpuIsTransferCompleted(1);
    multiplayer_refill_music(1, 0xA000);
    SpuSetTransferMode(0);
    sound_set_irq_callback(spu_level2p_irq_callback);
    sound_set_transfer_callback(spu_level2p_transfer_callback);
    SpuSetVoiceLoopStartAddr(0, level_audio.blocks[0]);
    sound_set_irq_address(level_audio.blocks[1] + 32);
    sound_set_irq_mode(1);
    multiplayer_start_music_voice(0);
    return 0;
}

void multiplayer_stop_music(void)
{
    FUNCTION_MARKER(0x800895F8, "LEVEL2P.BIN");
    require_active_level(2);
    sound_set_transfer_callback(NULL);
    sound_set_irq_callback(NULL);
    file_set_read_callback(FILE_MODULE_MULTIPLAYER, NULL);
    music_stream_close();
    level_files.streams[0].active = 0;
    sound_set_irq_mode(0);
    SpuSetKey(0, 1);
    multiplayer_wait_for_read();
    cancel_asset_reads();
    VSync(0);
    VSync(0);
    require_active_level(2);
    sound_set_transfer_callback(NULL);
    sound_set_irq_callback(NULL);
    level_audio.transfer_pending = 0;
    compartments.reading = 0xFFFFFFFF;
    level_audio.cursor = 0;
}

void multiplayer_reserve_music_blocks(void)
{
    uint32 initial;
    FUNCTION_MARKER(0x80089158, "LEVEL2P.BIN");
    initial = level_audio.next_spu_address;
    level_audio.cursor = 0;
    level_audio.blocks[0] = initial;
    level_audio.blocks[1] = initial + 0x5000;
    level_audio.next_spu_address = initial + 0xA000;
}

static void multiplayer_update_delayed_sound(uint32 object)
{
    DELAYED_SOUND *sound;
    uint32 lifetime, random;
    FUNCTION_MARKER(0x80087880, "LEVEL2P.BIN");
    sound = &registered_actor_slot(object)->delayed_sound;
    lifetime = sound->lifetime - 1;
    sound->lifetime = lifetime;
    if (!lifetime)
    {
        random = random_next();
        multiplayer_play_voice(0, random & 1 | 0x10, object, 0xCCCC, 0, sound->pitch, 0x199B, 0, 0, 0, 0);
        --actors.delayed_sounds;
        multiplayer_remove_actor(object);
    }
}

uint32 multiplayer_create_delayed_sound(uint32 owner, uint32 point[3], uint32 pitch)
{
    DELAYED_SOUND *sound;
    uint32 count, object, coord;
    FUNCTION_MARKER(0x80087920, "LEVEL2P.BIN");
    if (actors.delayed_sounds >= 5)
        return 0;
    object = multiplayer_allocate_actor(1, 12, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!object)
        return 0;
    registered_actor_slot(object)->kind = 0x66;
    registered_actor_slot(object)->flags = 0x07020000;
    registered_actor_slot(object)->roles = 0x213;
    registered_actor_slot(object)->update = multiplayer_update_delayed_sound;
    registered_actor_slot(object)->hit = NULL;
    registered_actor_slot(object)->draw = NULL;
    registered_actor_slot(object)->events = NULL;
    registered_actor_slot(object)->touch = NULL;
    registered_actor_slot(object)->destroy = multiplayer_release_actor;
    registered_actor_slot(object)->col_mask = 0;
    coord = point[0];
    registered_actor_slot(object)->motion.pos.wrap.x = coord;
    coord = point[1];
    registered_actor_slot(object)->motion.pos.wrap.y = coord;
    coord = point[2];
    sound = &registered_actor_slot(object)->delayed_sound;
    registered_actor_slot(object)->motion.pos.wrap.z = coord;
    sound->lifetime = (random_next() & 15) + 8;
    sound->owner_handle = owner ? actor_slot_handle(registered_actor_slot(owner)) : 0;
    count = actors.delayed_sounds;
    sound->pitch = pitch;
    actors.delayed_sounds = count + 1;
    multiplayer_insert_after_cameras(object);
    return object;
}

void multiplayer_stop_voice(uint32 channel)
{
    LEVEL_VOICE *voice_rec;
    FUNCTION_MARKER(0x80042714, "LEVEL2P.BIN");
    if ((sint32)channel <= 0)
        return;
    if (channel >= 24)
        runtime_error("Invalid sound voice", channel);
    SpuSetVoiceVolume((sint32)channel, 0, 0);
    SpuSetVoicePitch((sint32)channel, 0);
    SpuSetKey(0, 1u << (channel & 31));
    voice_rec = &level_audio.voices[channel];
    level_audio.key_status[channel] = 0;
    voice_rec->fade_remaining = (uint8)0;
    voice_rec->repeat = (uint8)0;
    voice_rec->owner = 0;
    voice_rec->age = (uint16)0;
}

void multiplayer_play_projectile_sounds(uint32 owner)
{
    uint32 kind, pitch = 0x10000;
    sint32 choice;
    FUNCTION_MARKER(0x800431A0, "LEVEL2P.BIN");
    kind = registered_actor_slot(owner)->kind;
    if (kind == 0x13F1 || kind == 0x13F3)
    {
        choice = (sint16)(((sint32)(random_next() << 1) >> 15) + 9);
        multiplayer_play_voice(0, choice, owner, 0x40000, 0, 0x10000, 0x40AC, 0, 0, 3, 0);
        if (kind == 0x13F1)
            pitch = 0x7FFF;
    }
    choice = (sint16)(((sint32)(random_next() << 1) >> 15) + 9);
    multiplayer_play_voice(0, choice, owner, 0x40000, 0, pitch, 0x40AC, 0, 0, 3, 0);
    multiplayer_play_voice(0, choice, owner, 0x40000, 0, 0x10000, 0x40AC, 0, 0, 3, 0);
}

sint32 multiplayer_play_voice(uint32 bank, uint32 choice, uint32 owner, uint32 volume, uint32 volume_variation, uint32 pitch, uint32 pitch_variation, uint32 ramp_limit, uint32 repeat, uint32 distance_mode, uint32 flags)
{
    LEVEL_VOICE *voice;
    uint32 channel, scaled, spread, divisor, random, pos_x, pos_y, pos_z;
    sint16 left = 0, right = 0;
    FUNCTION_MARKER(0x800420C4, "LEVEL2P.BIN");
    bank &= 0xFFFF;
    if (bank >= 8 || (sint32)choice < 0 || !level_audio.banks[bank].loaded)
        return -1;
    channel = multiplayer_find_free_voice();
    if (channel == 0xFFFFFFFF)
        return -1;
    voice = &level_audio.voices[channel];
    voice->bank = (sint16)bank;
    voice->sample = choice;
    scaled = volume << 7;
    voice->scaled_volume = scaled;
    if ((sint32)scaled > 0xFF0000)
        voice->scaled_volume = 0xFF0000;
    voice->volume = volume;
    voice->spread = volume_variation;
    voice->pitch = pitch;
    voice->repeat = (uint8)repeat;
    voice->age = (uint16)0;
    voice->variation = pitch_variation;
    voice->distance_mode = (uint8)distance_mode;
    if (volume_variation)
    {
        random = random_next();
        scaled = voice->scaled_volume;
        spread = scaled * volume_variation;
        divisor = spread << 1;
        if (!divisor)
            runtime_error("Original sound division BREAK 0x1C00", 0x80042218);
        if (divisor == 0xFFFFFFFF && random == 0x80000000)
            runtime_error("Original sound division BREAK 0x1800", 0x80042230);
        voice->scaled_volume = scaled + (spread - (sint32)random % (sint32)divisor);
    }
    voice->ramp_limit = (uint8)ramp_limit;
    voice->fade_remaining = (uint8)0;
    voice->ramp_counter = (uint8)0;
    voice->owner = owner ? actor_slot_handle(registered_actor_slot(owner)) : 0;
    voice->flags = flags;
    if (!owner || registered_actor_slot(owner)->flags & 0x40000000)
    {
        scaled = voice->scaled_volume;
        voice->pos.wrap.x = (uint16)0;
        voice->pos.wrap.y = (uint16)0;
        voice->pos.wrap.z = (uint16)0;
        scaled = ((sint32)scaled >> 10) * (uint32)level_parameters.effects_volume;
        voice->flags |= 1;
        left = (sint16)((sint32)scaled >> 8);
        right = left;
    }
    else
    {
        pos_x = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
        voice->pos.wrap.x = (uint16)pos_x;
        pos_y = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
        voice->pos.wrap.y = (uint16)pos_y;
        pos_z = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
        voice->pos.wrap.z = (uint16)pos_z;
        multiplayer_pan_voice(channel, &left, &right, (sint32)distance_mode);
        if (!left && !right)
        {
            right = 1;
            left = 1;
        }
    }
    multiplayer_start_sample(bank, choice, channel, left, right, pitch, pitch_variation);
    return channel;
}

void multiplayer_detach_object_voices(uint32 owner)
{
    LEVEL_VOICE *voice_rec = &level_audio.voices[1];
    uint32 idx, current;
    FUNCTION_MARKER(0x80042674, "LEVEL2P.BIN");
    for (idx = 1; idx < 24; ++idx, ++voice_rec)
    {
        if ((actor_handle_expired(voice_rec->owner) ? 0 : resolve_actor_handle(voice_rec->owner)) == owner)
        {
            current = owner;
            voice_rec->pos.wrap.x = ((uint16)(registered_actor_slot(current)->motion.pos.wrap.x >> 16));
            voice_rec->pos.wrap.y = ((uint16)(registered_actor_slot(current)->motion.pos.wrap.y >> 16));
            voice_rec->pos.wrap.z = ((uint16)(registered_actor_slot(current)->motion.pos.wrap.z >> 16));
            voice_rec->owner = 0;
        }
    }
}

static sint32 multiplayer_find_free_voice(void)
{
    uint32 channel, key_status;
    FUNCTION_MARKER(0x80041E7C, "LEVEL2P.BIN");
    for (channel = 1; channel < 24; channel++)
    {
        if (level_audio.voices[channel].repeat)
            continue;
        key_status = level_audio.key_status[channel];
        if (!key_status || key_status == 3)
            return channel;
    }
    return -1;
}

static void multiplayer_start_sample(uint32 bank, uint32 choice, uint32 channel, uint32 left, uint32 right, uint32 pitch_scale, uint32 pitch_variation)
{
    uint32 bank_idx, sample_idx, product, base_pitch, random;
    uint32 idx, offset = 0, address;
    sint32 variation;
    FUNCTION_MARKER(0x80041EE0, "LEVEL2P.BIN");
    if (channel >= 24)
        runtime_error("Invalid sound voice", channel);
    bank_idx = bank;
    sample_idx = choice;
    if (bank_idx >= 8 || sample_idx > 255 || sample_idx == 255 && bank_idx == 7)
        runtime_error("Invalid sound bank or sample", sample_idx);
    const LEVEL_SAMPLE_BANK *sample_bank = &level_audio.banks[bank_idx];
    if ((uint32)(sample_idx == 255 ? level_audio.banks[bank_idx + 1].sample_units[0] : sample_bank->sample_units[sample_idx + 1]) < 13)
        return;
    SpuSetVoiceVolume((sint32)channel, (sint16)(left & 0x7FFF), (sint16)(right & 0x7FFF));
    base_pitch = (sint32)(sample_bank->pitch[sample_idx] * pitch_scale) >> 16;
    product = base_pitch * pitch_variation;
    variation = (sint32)product >> 15;
    if (variation)
    {
        random = random_next();
        if (variation == -1 && random == 0x80000000)
            runtime_error("Original voice pitch division BREAK 0x1800", 0x80041FD4);
        base_pitch += (uint32)((sint32)product >> 16) - (uint32)((sint32)random % variation);
    }
    SpuSetVoicePitch((sint32)channel, (uint16)base_pitch);
    for (idx = 0; idx <= sample_idx; ++idx)
    {
        offset += (uint32)sample_bank->sample_units[idx] << 3;
    }
    address = sample_bank->spu_address;
    SpuSetVoiceStartAddr((sint32)channel, _spu_FsetRXXa(-1, address + offset) << 3);
    spu_voice_adsr((sint32)channel, 0, 0, 0, 3, 15, 1, 1, 3);
    level_audio.pending_keys |= 1u << (channel & 31);
    level_audio.key_status[channel] = 1;
}

static void multiplayer_relative_sound_pos(uint32 owner, const uint16 *pos, sint16 *output)
{
    uint32 handle, origin, x, y, z;
    uint16 dx, dy, dz;
    sint32 coord;
    FUNCTION_MARKER(0x80042BEC, "LEVEL2P.BIN");
    handle = registered_actor_slot(owner)->camera.target_handle;
    origin = resolve_actor_handle(handle);
    if (origin)
    {
        handle = registered_actor_slot(owner)->camera.target_handle;
        origin = resolve_actor_handle(handle);
    }
    else
        origin = owner;
    coord = (sint16)(registered_actor_slot(origin)->motion.pos.wrap.x >> 16);
    dx = (uint16)(pos[0] - coord);
    coord = (sint16)(registered_actor_slot(origin)->motion.pos.wrap.y >> 16);
    dy = (uint16)(pos[1] - coord);
    coord = (sint16)(registered_actor_slot(origin)->motion.pos.wrap.z >> 16);
    dz = (uint16)(pos[2] - coord);
    SetRotMatrix(&registered_actor_slot(owner)->camera.view.matrix);
    xport_gte_write_control(5, 0);
    xport_gte_write_control(6, 0);
    xport_gte_write_control(7, 0);
    xport_gte_write_data(0, dx | (uint32)dy << 16);
    /* vz0 discards the original word's unused upper half */
    xport_gte_write_data(1, dz);
    xport_gte_execute(0x486012);
    x = xport_gte_read_data(9);
    y = xport_gte_read_data(10);
    z = xport_gte_read_data(11);
    output[0] = (sint16)x;
    output[1] = (sint16)y;
    output[2] = (sint16)z;
}

static sint32 multiplayer_attenuate_volume(sint32 distance, sint32 mode)
{
    uint32 multiplier, shift, correction;
    sint32 numerator, amount;
    FUNCTION_MARKER(0x80042D90, "LEVEL2P.BIN");
    if (distance < 256)
        distance = 256;
    numerator = ((uint32)distance - 256) << 12;
    if (mode == 1)
    {
        multiplier = 0x84210843;
        shift = 12;
    }
    else if (mode == 2)
    {
        multiplier = 0xEA0EA0EB;
        shift = 13;
    }
    else if (mode == 3)
    {
        multiplier = 0xD20D20D3;
        shift = 13;
    }
    else
    {
        multiplier = 0x4BDA12F7;
        shift = 11;
    }
    correction = ((sint32)(((sint64)numerator * (sint32)multiplier) >> 32));
    if (mode == 1 || mode == 2 || mode == 3)
        correction += numerator;
    amount = 4096 - (((sint32)correction >> shift) - (numerator >> 31));
    if (amount <= 0)
        amount = 0;
    return (sint32)(amount * (uint32)level_parameters.effects_volume) >> 7;
}

static void multiplayer_pan_voice(uint32 channel, sint16 *left_out, sint16 *right_out, sint32 mode)
{
    uint32 saved_transform[8];
    sint16 listener_a[3], listener_b[3];
    uint32 camera, first_word, second_word, stream;
    uint16 output;
    sint32 x, y, z, swap_axis, distance[2], first_volume, second_volume, scale;
    FUNCTION_MARKER(0x80042E9C, "LEVEL2P.BIN");
    first_word = xport_gte_read_control(0);
    saved_transform[1] = xport_gte_read_control(1);
    saved_transform[0] = first_word;
    first_word = xport_gte_read_control(2);
    saved_transform[3] = xport_gte_read_control(3);
    saved_transform[2] = first_word;
    first_word = xport_gte_read_control(4);
    saved_transform[5] = xport_gte_read_control(5);
    saved_transform[4] = first_word;
    first_word = xport_gte_read_control(6);
    second_word = xport_gte_read_control(7);
    camera = actors.cameras[0];
    saved_transform[6] = first_word;
    saved_transform[7] = second_word;
    multiplayer_relative_sound_pos(camera, level_audio.voices[channel].pos.bits, listener_a);
    multiplayer_relative_sound_pos(actors.cameras[1], level_audio.voices[channel].pos.bits, listener_b);
    second_word = saved_transform[1];
    xport_gte_write_control(0, saved_transform[0]);
    xport_gte_write_control(1, second_word);
    second_word = saved_transform[3];
    xport_gte_write_control(2, saved_transform[2]);
    xport_gte_write_control(3, second_word);
    second_word = saved_transform[5];
    xport_gte_write_control(4, saved_transform[4]);
    xport_gte_write_control(5, second_word);
    second_word = saved_transform[7];
    xport_gte_write_control(6, saved_transform[6]);
    xport_gte_write_control(7, second_word);
    for (stream = 0; stream < 2; ++stream)
    {
        x = stream ? listener_b[0] : listener_a[0];
        y = stream ? listener_b[1] : listener_a[1];
        z = stream ? listener_b[2] : listener_a[2];
        if (x < 0)
            x = -x;
        if (y < 0)
            y = -y;
        if (z < 0)
            z = -z;
        if (x < y)
        {
            swap_axis = x;
            x = y;
            y = swap_axis;
        }
        if (x < z)
        {
            swap_axis = x;
            x = z;
            z = swap_axis;
        }
        distance[stream] = x + ((y + z) >> 2);
    }
    first_volume = multiplayer_attenuate_volume(distance[0], mode) >> 1;
    second_volume = multiplayer_attenuate_volume(distance[1], mode) >> 1;
    if (!level_parameters.stereo)
    {
        if (second_volume < first_volume)
            second_volume = first_volume;
        else
            first_volume = second_volume;
    }
    scale = (sint16)(level_audio.voices[channel].scaled_volume >> 16);
    second_volume = second_volume * scale / 4096;
    first_volume = first_volume * scale / 4096;
    output = (uint16)((uint32)first_volume << 6);
    *left_out = (sint16)output;
    output = (uint16)((uint32)second_volume << 6);
    *right_out = (sint16)output;
}

void multiplayer_initialize_audio(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x80041628, "LEVEL2P.BIN");
    sound_init();
    sound_set_master_volume(0x3FFF, 0x3FFF);
    sound_set_cd_mix(1);
    sound_set_cd_volume(0x7FFF, 0x7FFF);
    multiplayer_reset_bank_slots();
    for (idx = 0; idx < 8; ++idx)
    {
        level_audio.banks[7 - idx].loaded = 0;
    }
    level_audio.next_spu_address = 0x1010;
    level_audio.pending_keys = 0;
    multiplayer_reserve_music_blocks();
}

void multiplayer_stop_effect_voices(void)
{
    uint32 channel;
    FUNCTION_MARKER(0x800416A8, "LEVEL2P.BIN");
    for (channel = 1; channel < 24; ++channel)
    {
        multiplayer_stop_voice(channel);
    }
    level_audio.pending_keys = 0;
}

static void multiplayer_reset_sample_banks(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x800416E4, "LEVEL2P.BIN");
    for (idx = 1; idx < 24; ++idx)
    {
        multiplayer_stop_voice(idx);
    }
    level_audio.pending_keys = 0;
    for (idx = 0; idx < 8; ++idx)
    {
        multiplayer_release_sample_bank(idx);
    }
    level_audio.next_spu_address = 0xB010;
}

static void multiplayer_release_sample_bank(uint32 idx)
{
    FUNCTION_MARKER(0x80041C94, "LEVEL2P.BIN");
    if (level_audio.banks[idx].loaded)
        level_audio.banks[idx].loaded = 0;
}

static void multiplayer_reset_bank_slots(void)
{
    FUNCTION_MARKER(0x80042B88, "LEVEL2P.BIN");
    for (uint32 idx = 1; idx < 8; ++idx)
    {
        level_audio.banks[idx].loaded = 0;
        level_audio.banks[idx].result = -1;
    }
}

sint32 multiplayer_upload_sample_bank(const uint8 *vab, uint32 bytes, uint32 slot)
{
    FUNCTION_MARKER(0x80041CC0, "LEVEL2P.BIN");
    uint16 programs;
    uint32 header_bytes, total_bytes, sample_bytes, magic;
    slot = (uint16)slot;
    if (slot >= 8 || bytes < 24)
        return -1;
    LEVEL_SAMPLE_BANK *bank = &level_audio.banks[slot];
    if (!bank->loaded)
    {
        memcpy(&programs, vab + 0x12, sizeof(programs));
        memcpy(&total_bytes, vab + 12, sizeof(total_bytes));
        memcpy(&magic, vab, sizeof(magic));
        header_bytes = programs * 0x200 + 0xA20;
        if (magic != 0x56414270 || total_bytes < header_bytes || total_bytes > bytes)
            return -1;
        sample_bytes = total_bytes - header_bytes;
        uint32 transfer_address = level_audio.next_spu_address;
        if ((sint32)(transfer_address + sample_bytes) > 0x7FFFF)
        {
            multiplayer_fatal_gradient(5, 0x10);
            return -1;
        }
        SpuSetTransferStartAddr(transfer_address);
        sound_transfer_bank_body(vab + header_bytes, sample_bytes);
        SpuIsTransferCompleted(1);
        memcpy(bank->sample_units, vab + header_bytes - 0x200, sizeof(bank->sample_units));
        bank->spu_address = level_audio.next_spu_address;
        for (uint32 idx = 0; idx < 256; ++idx)
        {
            bank->pitch[idx] = (sint16)multiplayer_sample_pitch(idx, programs, vab);
        }
        bank->loaded = 1;
        level_audio.next_spu_address += sample_bytes;
    }
    return bank->result;
}

static uint32 multiplayer_sample_pitch(uint32 sample, uint32 programs, const uint8 *header)
{
    FUNCTION_MARKER(0x80042B04, "LEVEL2P.BIN");
    return vab_sample_pitch(sample, programs, header, level_audio.key_status);
}

void multiplayer_update_voices(void)
{
    LEVEL_VOICE *voice_rec;
    uint32 mask = 0, idx, bits, channel, owner;
    uint32 age, fade, pos_x, pos_y, pos_z, high, shift, right_word;
    uint32 limit, next, product;
    uint32 step;
    sint16 left = 0, right = 0, divisor;
    FUNCTION_MARKER(0x80041744, "LEVEL2P.BIN");
    for (idx = 0; idx < 24; ++idx)
    {
        level_audio.key_status[idx] = (uint8)SpuGetKeyStatus(1u << idx);
    }
    bits = level_audio.pending_keys;
    if (bits)
    {
        SpuSetKey(1, bits);
        idx = 0;
        if (level_audio.pending_keys)
        {
            do
            {
                if (level_audio.pending_keys & 1)
                    level_audio.key_status[idx] = 1;
                bits = level_audio.pending_keys;
                ++idx;
                bits >>= 1;
                level_audio.pending_keys = bits;
            } while (bits);
        }
        level_audio.pending_keys = 0;
    }
    for (channel = 1; channel < 24; ++channel)
    {
        voice_rec = &level_audio.voices[channel];
        if (!(level_audio.key_status[channel] & 1))
        {
            if ((sint32)channel == level_audio.queue.channel)
                level_audio.queue.channel = -1;
            if (voice_rec->repeat)
            {
                voice_rec->repeat = (uint8)0;
                owner = resolve_actor_handle(voice_rec->owner);
                multiplayer_restart_voice(voice_rec->bank, voice_rec->sample, owner, voice_rec->volume, voice_rec->spread, voice_rec->pitch, voice_rec->variation, 0, 1, channel, 0);
            }
            else
            {
                voice_rec->owner = 0;
                voice_rec->fade_remaining = (uint8)0;
                voice_rec->age = (uint16)0;
            }
            continue;
        }
        age = voice_rec->age + 1 & 0xFFFF;
        voice_rec->age = (uint16)age;
        if (age >= 351 && !voice_rec->repeat)
        {
            multiplayer_stop_voice(channel);
            continue;
        }
        if (!actor_handle_expired(voice_rec->owner))
        {
            owner = resolve_actor_handle(voice_rec->owner);
            if (registered_actor_slot(owner)->flags & 0x80000)
            {
                voice_rec->owner = 0;
            }
            else
            {
                owner = resolve_actor_handle(voice_rec->owner);
                pos_x = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
                voice_rec->pos.wrap.x = (uint16)pos_x;
                owner = resolve_actor_handle(voice_rec->owner);
                pos_y = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
                voice_rec->pos.wrap.y = (uint16)pos_y;
                owner = resolve_actor_handle(voice_rec->owner);
                pos_z = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
                voice_rec->pos.wrap.z = (uint16)pos_z;
            }
        }
        fade = voice_rec->fade_remaining;
        if ((uint32)level_audio.key_status[channel] == 3 && !fade)
        {
            mask |= 1u << (channel & 31);
            continue;
        }
        if (fade)
        {
            sound_voice_volume(channel, &left, &right);
            high = (uint32)(((uint64)voice_rec->fade_remaining * 0x24924925) >> 32);
            shift = ((high + ((voice_rec->fade_remaining - high) >> 1)) >> 2 & 0xFF) + 3;
            right_word = (uint16)right - (uint32)(right >> (shift & 31));
            left = (sint16)((uint16)left - (uint32)(left >> (shift & 31)));
            right = (sint16)right_word;
            if (left < 0)
                left = 0;
            if (right < 0)
                right = 0;
            SpuSetVoiceVolume((sint32)channel, left, right);
            fade = voice_rec->fade_remaining - 1 & 0xFF;
            voice_rec->fade_remaining = (uint8)fade;
            if (!fade)
            {
                multiplayer_queue_voice_stop(channel, &mask);
            }
        }
        else if (!(voice_rec->flags & 1) && level_audio.pan_step == 3)
        {
            multiplayer_pan_voice(channel, &left, &right, voice_rec->distance_mode);
            limit = voice_rec->ramp_limit;
            if ((uint32)voice_rec->ramp_counter < limit)
            {
                next = voice_rec->ramp_counter + 1;
                limit = voice_rec->ramp_limit;
                voice_rec->ramp_counter = (uint8)next;
                product = limit * (next & 0xFF);
                if (!product)
                    product = 1;
                divisor = (sint16)product;
                if (!divisor)
                    runtime_error("Original volume division BREAK 0x1C00", 0x80041AF4);
                left = (sint16)(left / divisor);
                right = (sint16)(right / divisor);
            }
            SpuSetVoiceVolume((sint32)channel, (sint16)(left & 0x7FFF), (sint16)(right & 0x7FFF));
        }
    }
    step = level_audio.pan_step;
    level_audio.pan_step = step + 1;
    if ((sint32)step >= 3)
        level_audio.pan_step = 0;
    if (mask)
        SpuSetKey(0, mask);
}

static sint32 multiplayer_restart_voice(uint32 bank, uint32 choice, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 unused_ramp_limit, uint32 repeat, uint32 channel, uint32 mode)
{
    LEVEL_VOICE *voice;
    uint32 scaled, random, product, divisor, pos_x, pos_y, pos_z;
    sint16 left = 0, right = 0;
    FUNCTION_MARKER(0x800423A0, "LEVEL2P.BIN");

    bank &= 0xFFFF;
    if (bank >= 8 || (sint32)choice < 0 || !level_audio.banks[bank].loaded)
        return -1;
    voice = &level_audio.voices[channel];
    scaled = volume << 7;
    voice->scaled_volume = scaled;
    if ((sint32)scaled > 0xFF0000)
        voice->scaled_volume = 0xFF0000;
    voice->repeat = (uint8)repeat;
    voice->age = (uint16)0;
    voice->distance_mode = (uint8)mode;
    if (spread)
    {
        random = random_next();
        scaled = voice->scaled_volume;
        product = scaled * spread;
        divisor = product << 1;
        if (!divisor)
            runtime_error("Original sound division BREAK 0x1C00", 0x8004248C);
        if (divisor == 0xFFFFFFFF && random == 0x80000000)
            runtime_error("Original sound division BREAK 0x1800", 0x800424A4);
        voice->scaled_volume = scaled + (product - (sint32)random % (sint32)divisor);
    }
    voice->fade_remaining = (uint8)0;
    voice->ramp_counter = (uint8)0;
    if (!owner || registered_actor_slot(owner)->flags & 0x40000000)
    {
        scaled = voice->scaled_volume;
        voice->pos.wrap.x = (uint16)0;
        voice->pos.wrap.y = (uint16)0;
        voice->pos.wrap.z = (uint16)0;
        product = ((sint32)scaled >> 10) * (uint32)level_parameters.effects_volume;
        voice->flags |= 1;
        left = (sint16)((sint32)product >> 8);
        right = left;
    }
    else
    {
        pos_x = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
        voice->pos.wrap.x = (uint16)pos_x;
        pos_y = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
        voice->pos.wrap.y = (uint16)pos_y;
        pos_z = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
        voice->pos.wrap.z = (uint16)pos_z;
        multiplayer_pan_voice(channel, &left, &right, (sint32)mode);
        if (!left && !right)
        {
            right = 1;
            left = 1;
        }
    }
    multiplayer_start_sample(bank, choice, channel, left, right, pitch, variation);
    return channel;
}

static void multiplayer_queue_voice_stop(uint32 channel, uint32 *mask)
{
    LEVEL_VOICE *voice_rec;
    FUNCTION_MARKER(0x800427B4, "LEVEL2P.BIN");
    if (!channel)
        return;
    if (channel >= 24)
        runtime_error("Invalid sound voice", channel);
    SpuSetVoiceVolume((sint32)channel, 0, 0);
    voice_rec = &level_audio.voices[channel];
    *mask |= 1u << (channel & 31);
    level_audio.key_status[channel] = 0;
    voice_rec->fade_remaining = (uint8)0;
    voice_rec->repeat = (uint8)0;
    voice_rec->owner = 0;
    voice_rec->fade_len = (uint8)0xFF;
}

void multiplayer_fade_object_voices(uint32 owner, uint32 fade)
{
    LEVEL_VOICE *voice_rec;
    uint32 channel;
    FUNCTION_MARKER(0x800425EC, "LEVEL2P.BIN");
    for (channel = 1; channel < 24; ++channel)
    {
        voice_rec = &level_audio.voices[channel];
        if ((actor_handle_expired(voice_rec->owner) ? 0 : resolve_actor_handle(voice_rec->owner)) == owner)
        {
            voice_rec->ramp_limit = (uint8)0;
            voice_rec->fade_len = (uint8)fade;
            voice_rec->fade_remaining = (uint8)fade;
        }
    }
}

void multiplayer_reset_audio_banks(void)
{
    FUNCTION_MARKER(0x80042BC4, "LEVEL2P.BIN");
    multiplayer_reset_sample_banks();
    multiplayer_reset_bank_slots();
}

void spu_level2p_irq_callback(void)
{
    if (active_module != 2)
        runtime_error("Inactive SPU callback overlay", 0x80089268);
    multiplayer_music_irq();
}

void spu_level2p_transfer_callback(void)
{
    if (active_module != 2)
        runtime_error("Inactive SPU transfer callback overlay", 0x80089188);
    multiplayer_music_transfer_complete();
}

#include "level_music.h"

#include <stdio.h>
#include <string.h>

#include "psx_spu.h"

#include "actors.h"
#include "assets.h"
#include "audio.h"
#include "callbacks.h"
#include "diagnostics.h"
#include "game_main.h"
#include "level_actors.h"
#include "level_messages.h"
#include "level_models.h"
#include "level_scene.h"
#include "level_world.h"
#include "models.h"
#include "shell_audio.h"
#include "shell_progress.h"
#include "sound.h"
#include "terrain.h"

static void level_rewind_music(void);
static void level_start_music_voice(uint32 channel);
static void level_update_voice_actor(uint32 owner);
static void level_release_voice_actor(uint32 owner);
static void level_release_sample_bank(uint32 idx);
static void level_reset_bank_slots(void);
static void level_start_sample(sint32 bank, sint32 sample, uint32 voice, sint32 left, sint32 right, uint32 pitch, uint32 pitch_random);
static void level_pan_voice(uint32 voice, sint16 *left_out, sint16 *right_out, sint32 mode);
static uint32 level_sample_pitch(uint32 sample, uint32 programs, const uint8 *header);

void level_music_transfer_complete(void)
{
    uint32 head, tail;
    FUNCTION_MARKER(0x8008A6D8, "LEVEL.BIN");
    head = level_files.streams[1].size;
    tail = level_files.streams[1].consumed;
    if (level_audio.cursor != 0)
    {
        level_audio.cursor = 0;
        if ((sint32)(head - tail) < 0xA000)
        {
            printf("Replaying audio from start in frame %d\n", (sint32)level_timing.frames);
            level_rewind_music();
        }
        else
        {
            level_refill_music(1, 0xA000);
        }
    }
    else
    {
        if ((sint32)(head - tail) < 0xA000)
            level_rewind_music();
        level_audio.cursor += 0x5000;
    }
    level_audio.remaining -= 0x5000;
    sound_set_irq_mode(1);
}

void level_music_irq(void)
{
    FUNCTION_MARKER(0x8008A7B8, "LEVEL.BIN");
    level_audio.transfer_pending = 1;
    sound_set_irq_mode(0);
    SpuSetTransferStartAddr(level_audio.blocks[level_audio.block]);
    sound_set_irq_address(level_audio.blocks[level_audio.block] + 32);
    level_audio.block ^= 1;
}

uint32 level_start_music_stream(const char *filename, uint32 filename_bytes)
{
    FUNCTION_MARKER(0x8008A838, "LEVEL.BIN");
    uint32 size;
    sound_set_irq_mode(0);
    SpuSetTransferMode(1);
    level_audio.block = 0;
    for (;;)
    {
        if (level_begin_stream(filename, filename_bytes, 1, 0xA000, level_audio.samples))
            break;
        fputs("\nWARNING:Audio Stream failed to read from CD. Retrying might screw it up. Retrying...\n", stdout);
        stop_disc_service();
        level_initialize_files();
    }
    size = level_files.streams[1].size;
    level_audio.cursor = 0;
    level_audio.track_bytes = size;
    level_audio.remaining = size;
    level_wait_for_read();
    require_active_level(1);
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
    level_refill_music(1, 0xA000);
    SpuSetTransferMode(0);
    sound_set_irq_callback(spu_level_irq_callback);
    sound_set_transfer_callback(spu_level_transfer_callback);
    SpuSetVoiceLoopStartAddr(0, level_audio.blocks[0]);
    sound_set_irq_address(level_audio.blocks[1] + 32);
    sound_set_irq_mode(1);
    level_start_music_voice(0);
    return 0;
}

static void level_rewind_music(void)
{
    uint32 size;
    FUNCTION_MARKER(0x8008A9E4, "LEVEL.BIN");
    size = level_files.streams[1].size;
    level_files.streams[1].consumed = 0;
    level_audio.track_bytes = size;
    level_audio.remaining = size;
    level_files.streams[1].offset = 0;
    level_refill_music(1, 0xA000);
}

static void level_start_music_voice(uint32 channel)
{
    uint32 setting;
    sint16 volume;
    FUNCTION_MARKER(0x8008AA38, "LEVEL.BIN");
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

void level_reserve_music_blocks(void)
{
    uint32 allocation;
    FUNCTION_MARKER(0x8008A6A8, "LEVEL.BIN");
    allocation = level_audio.next_spu_address;
    level_audio.cursor = 0;
    level_audio.blocks[0] = allocation;
    level_audio.blocks[1] = allocation + 0x5000;
    level_audio.next_spu_address = allocation + 0xA000;
}

void music_start_cur_path(void)
{
    char filename[65];
    const char *format;
    uint32 mission, level;
    int len;
    format = game_settings.dialogue ? "\\data\\msn%d\\lvl%d\\m%d_%da.vb" : "\\data\\msn%d\\lvl%d\\m%d_%d.vb";
    mission = level_parameters.mission;
    level = level_parameters.stage;
    /* four signed32 decimal fields require at most sixty-five bytes including nul */
    len = snprintf(filename, sizeof(filename), format, (sint32)mission, (sint32)level, (sint32)mission, (sint32)level);
    music_stream_start_path(0, filename, len + 1);
}

void level_stop_music(void)
{
    FUNCTION_MARKER(0x8008AB48, "LEVEL.BIN");
    require_active_level(1);
    sound_set_transfer_callback(NULL);
    sound_set_irq_callback(NULL);
    file_set_read_callback(FILE_MODULE_LEVEL, NULL);
    music_stream_close();
    level_files.streams[0].active = 0;
    sound_set_irq_mode(0);
    SpuSetKey(0, 1);
    level_wait_for_read();
    cancel_asset_reads();
    VSync(0);
    VSync(0);
    require_active_level(1);
    sound_set_transfer_callback(NULL);
    sound_set_irq_callback(NULL);
    level_audio.transfer_pending = 0;
    compartments.reading = 0xFFFFFFFF;
    level_audio.cursor = 0;
}

uint32 level_create_voice_actor(uint32 kind, sint32 identifier, uint32 delay, uint32 delay_random, uint32 volume, uint32 volume_random, uint32 pitch, uint32 pitch_random, uint32 point_idx)
{
    static const uint16 cheat_samples[25] = {12, 13, 15, 16, 17, 18, 19, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 44, 50, 0, 1, 4, 5, 31};
    ACTOR_VOICE_EVENT *event;
    uint32 owner, flags, idx, random, parity, small;
    sint32 material_idx;
    FUNCTION_MARKER(0x8005EA54, "LEVEL.BIN");
    owner = level_allocate_actor(0, 0x2C, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner)
        return 0;
    registered_actor_slot(owner)->kind = 0x20;
    registered_actor_slot(owner)->update = level_update_voice_actor;
    flags = registered_actor_slot(owner)->roles;
    registered_actor_slot(owner)->destroy = level_release_voice_actor;
    registered_actor_slot(owner)->col_mask = 0;
    registered_actor_slot(owner)->draw = NULL;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->roles = flags | 0x200;
    flags = player_progress.active_cheats;
    event = &registered_actor_slot(owner)->voice_event;
    if (flags & 4)
    {
        idx = random_next() % 25;
        parity = random_next() % 2;
        kind = cheat_samples[idx];
        identifier = 0;
        if (idx >= 20)
        {
            material_idx = level_find_material(0xB8534EAA);
            identifier = material_idx == -1 ? level_scene.fallback_voice_bank : (uint8)level_material_at(material_idx)->sound_bank;
        }
        if (parity)
        {
            small = identifier != 0 || kind == 0x1F || kind == 0x1A || kind == 0x19;
            if (!small && kind == 0x2C)
            {
                if (level_parameters.mission == 2)
                    small = 1;
                else
                    small = level_parameters.stage == 1;
            }
            random = random_next();
            if (small)
                pitch = ((random * 12000) >> 15) + 0x2000;
            else
                pitch = ((random * 20000) >> 15) + 0x4000;
        }
    }
    else
    {
        switch ((level_parameters.mission))
        {
            case 2:
            case 5:
                pitch = 0x8000;
                break;
            case 3:
                pitch = 0x10000;
                if (level_parameters.stage == 1)
                    pitch = 0x8000;
                break;
            case 4:
            case 8:
            case 9:
                pitch = 0x10000;
                break;
            default:
                break;
        }
    }
    event->bank = (sint8)identifier;
    event->sample = (sint16)kind;
    event->due = 0;
    event->delay = delay;
    event->delay_random = delay_random;
    event->volume = volume;
    event->pitch = pitch;
    event->volume_random = volume_random;
    event->flags = (uint8)0;
    event->pitch_random = pitch_random;
    event->channel = (sint8)0xFF;
    event->age = 0;
    event->point_idx = point_idx;
    flags = registered_actor_slot(owner)->flags;
    registered_actor_slot(owner)->flags = flags | 0x40000000;
    level_play_voice(0, 0x13, owner, 0x10000, 0, 0x10000, 0x3333, 0, 0, 0, 0);
    return owner;
}

static void level_update_voice_actor(uint32 owner)
{
    SCENE_DESCRIPTOR *link;
    ACTOR_VOICE_EVENT *event;
    uint32 now, age, idx, flags;
    uint32 random, voice_result;
    sint32 voice, divisor;
    const SCENE_POINT *point;
    FUNCTION_MARKER(0x8005EDF8, "LEVEL.BIN");
    event = &registered_actor_slot(owner)->voice_event;
    now = VSync(-1);
    age = event->age + 1;
    event->age = age;
    if ((sint32)age >= 1801)
    {
        level_remove_actor(owner);
        return;
    }
    point = scene_point(event->point_idx);
    idx = point->link;
    link = (idx == 0xFFFFFFFF ? &level_scene.unlinked_voice : scene_desc(idx));
    if (link->placement.selector == ((sint16)point->properties[1]) && link->flags & 2)
    {
        level_remove_actor(owner);
        return;
    }
    flags = (sint8)event->flags;
    if (!(flags & 0x80))
    {
        voice = event->channel;
        if (voice != -1 && (uint32)voice >= 24)
            runtime_error("Invalid sound voice", (uint32)voice);
        if (voice == -1 || level_audio.key_status[(uint32)voice] != 1)
        {
            flags = event->flags;
            voice = event->channel;
            event->due = now;
            event->flags = (uint8)(flags | 0x80);
            if (voice != -1)
            {
                divisor = event->delay_random;
                event->due = now + event->delay;
                if (divisor > 0)
                {
                    random = random_next();
                    divisor = event->delay_random;
                    if (!divisor)
                    {
                        runtime_error("original division BREAK 0x1c00", 0x8005EF44);
                        return;
                    }
                    if (divisor == -1 && random == 0x80000000)
                    {
                        runtime_error("original division BREAK 0x1800", 0x8005EF5C);
                        return;
                    }
                    event->due += (sint32)random % divisor;
                }
            }
        }
        if (!((uint32)((sint8)event->flags) & 0x80))
            return;
    }
    if ((sint32)now < (sint32)event->due)
        return;
    voice_result = level_play_voice(event->bank, event->sample, owner, event->volume, event->volume_random, event->pitch, event->pitch_random, 0, 0, 0, 0);
    flags = event->flags;
    event->channel = (sint8)voice_result;
    event->flags = (uint8)(flags ^ 0x80);
}

static void level_release_voice_actor(uint32 owner)
{
    ACTOR_VOICE_EVENT *event;
    sint32 voice;
    FUNCTION_MARKER(0x8005F008, "LEVEL.BIN");
    event = &registered_actor_slot(owner)->voice_event;
    voice = event->channel;
    if (voice > 0)
        level_stop_voice(voice);
    actors.voice_rec = 0xFFFFFFFF;
    actors.voice_actor = 0;
    registered_actor_slot(owner)->update = NULL;
    level_release_actor(owner);
}

void level_select_voice_point(uint32 selector)
{
    const SCENE_POINT *sel;
    uint32 count, sel_idx, idx;
    SCENE_DESCRIPTOR *link;
    uint32 flags, created, actor, type, linked_idx;
    FUNCTION_MARKER(0x8005F068, "LEVEL.BIN");
    sel = NULL;
    sel_idx = 0xFFFFFFFF;
    count = level_scene.point_count;
    if ((sint32)count > 0)
    {
        idx = 0;
        do
        {
            const SCENE_POINT *point = scene_point(idx);
            if (point->properties[1] == selector)
            {
                sel = point;
                sel_idx = idx;
            }
            idx++;
        } while ((sint32)idx < (sint32)count);
    }
    if (!sel)
        return;
    linked_idx = sel->link;
    link = (linked_idx == 0xFFFFFFFF ? &level_scene.unlinked_voice : scene_desc(linked_idx));
    if (link->placement.selector == ((sint16)sel->properties[1]) && link->flags & 2)
        return;
    if (actors.voice_rec != 0xFFFFFFFF)
    {
        actor = actors.voice_actor;
        if (actor)
        {
            registered_actor_slot(actor)->voice_event.age = 1801;
        }
        return;
    }
    created = level_create_voice_actor(0x2C, 0, 10, 0, 0x20000, 0, 0x8000, 0, sel_idx);
    if (!created)
        return;
    actors.voice_rec = sel_idx;
    level_insert_after_cameras(created);
    actor = actor_id(actors.head);
    actors.voice_actor = created;
    while (actor)
    {
        type = registered_actor_slot(actor)->kind;
        if (type == 0x1402)
        {
            flags = registered_actor_slot(actor)->flags;
            if (!(flags & 0x20080000))
            {
                flags = registered_actor_slot(actor)->action_flags;
                registered_actor_slot(actor)->action_flags = flags | 0x100;
            }
        }
        actor = actor_id(registered_actor_slot(actor)->next);
    }
    linked_idx = sel->link;
    actor = actor_id(actors.head);
    link = (linked_idx == 0xFFFFFFFF ? &level_scene.unlinked_voice : scene_desc(linked_idx));
    while (actor)
    {
        if (registered_actor_slot(actor)->desc == link)
            level_send_without_receiver(0x2B, actor, 0, 0);
        actor = actor_id(registered_actor_slot(actor)->next);
    }
}

static void level_update_delayed_sound(uint32 object)
{
    DELAYED_SOUND *sound;
    uint32 lifetime, random;
    FUNCTION_MARKER(0x80087FA0, "LEVEL.BIN");
    sound = &registered_actor_slot(object)->delayed_sound;
    lifetime = sound->lifetime - 1;
    sound->lifetime = lifetime;
    if (!lifetime)
    {
        random = random_next();
        level_play_voice(0, random & 1 | 0x10, object, 0xCCCC, 0, sound->pitch, 0x199B, 0, 0, 0, 0);
        --actors.delayed_sounds;
        level_remove_actor(object);
    }
}

uint32 level_create_delayed_sound(uint32 owner, uint32 pos[3], uint32 kind)
{
    DELAYED_SOUND *sound;
    uint32 object, count, coord;
    FUNCTION_MARKER(0x80088040, "LEVEL.BIN");
    if (actors.delayed_sounds >= 5)
        return 0;
    object = level_allocate_actor(1, 12, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!object)
        return 0;
    registered_actor_slot(object)->kind = 0x66;
    registered_actor_slot(object)->flags = 0x7020000;
    registered_actor_slot(object)->roles = 0x213;
    registered_actor_slot(object)->update = level_update_delayed_sound;
    registered_actor_slot(object)->hit = NULL;
    registered_actor_slot(object)->draw = NULL;
    registered_actor_slot(object)->events = NULL;
    registered_actor_slot(object)->touch = NULL;
    registered_actor_slot(object)->destroy = level_release_actor;
    registered_actor_slot(object)->col_mask = 0;
    registered_actor_slot(object)->motion.pos.wrap.x = pos[0];
    registered_actor_slot(object)->motion.pos.wrap.y = pos[1];
    coord = pos[2];
    sound = &registered_actor_slot(object)->delayed_sound;
    registered_actor_slot(object)->motion.pos.wrap.z = coord;
    sound->lifetime = (random_next() & 15) + 8;
    sound->owner_handle = owner ? actor_slot_handle(registered_actor_slot(owner)) : 0;
    count = actors.delayed_sounds;
    sound->pitch = kind;
    actors.delayed_sounds = count + 1;
    level_insert_after_cameras(object);
    return object;
}

static void level_queue_voice_stop(uint32 voice, uint32 *mask)
{
    LEVEL_VOICE *voice_rec;
    FUNCTION_MARKER(0x80042664, "LEVEL.BIN");
    if (!voice)
        return;
    if (voice >= 24)
        runtime_error("Invalid sound voice", voice);
    SpuSetVoiceVolume((sint32)voice, 0, 0);
    voice_rec = &level_audio.voices[voice];
    *mask |= 1u << (voice & 31);
    level_audio.key_status[voice] = 0;
    voice_rec->fade_remaining = (uint8)0;
    voice_rec->repeat = (uint8)0;
    voice_rec->owner = 0;
    voice_rec->fade_len = (uint8)0xFF;
}

static void level_reset_sample_banks(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x8004131C, "LEVEL.BIN");
    for (idx = 1; idx < 24; ++idx)
    {
        level_stop_voice(idx);
    }
    level_audio.pending_keys = 0;
    for (idx = 0; idx < 8; ++idx)
    {
        level_release_sample_bank(idx);
    }
    level_audio.next_spu_address = 0xB010;
}

static void level_release_sample_bank(uint32 idx)
{
    FUNCTION_MARKER(0x800418B8, "LEVEL.BIN");
    if (level_audio.banks[idx].loaded)
        level_audio.banks[idx].loaded = 0;
}

static sint32 level_restart_voice(uint32 bank, sint32 sample, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 unused_ramp_limit, uint32 repeat, uint32 channel, uint32 mode)
{
    LEVEL_VOICE *voice_rec;
    uint32 scaled, random, product, divisor, pos_x, pos_y, pos_z;
    sint16 left = 0, right = 0;
    FUNCTION_MARKER(0x80042250, "LEVEL.BIN");

    bank &= 0xFFFF;
    if (bank >= 8 || sample < 0 || !level_audio.banks[bank].loaded)
        return -1;
    voice_rec = &level_audio.voices[channel];
    scaled = volume << 7;
    voice_rec->scaled_volume = scaled;
    if ((sint32)scaled > 0xFF0000)
        voice_rec->scaled_volume = 0xFF0000;
    voice_rec->repeat = (uint8)repeat;
    voice_rec->age = (uint16)0;
    voice_rec->distance_mode = (uint8)mode;
    if (spread)
    {
        random = random_next();
        scaled = voice_rec->scaled_volume;
        product = scaled * spread;
        divisor = product << 1;
        if (!divisor)
            runtime_error("Original sound division BREAK 0x1C00", 0x8004233C);
        if (divisor == 0xFFFFFFFF && random == 0x80000000)
            runtime_error("Original sound division BREAK 0x1800", 0x80042354);
        voice_rec->scaled_volume = scaled + (product - (sint32)random % (sint32)divisor);
    }
    voice_rec->fade_remaining = (uint8)0;
    voice_rec->ramp_counter = (uint8)0;
    if (!owner || registered_actor_slot(owner)->flags & 0x40000000)
    {
        scaled = voice_rec->scaled_volume;
        voice_rec->pos.wrap.x = (uint16)0;
        voice_rec->pos.wrap.y = (uint16)0;
        voice_rec->pos.wrap.z = (uint16)0;
        product = ((sint32)scaled >> 10) * (uint32)level_parameters.effects_volume;
        voice_rec->flags |= 1;
        left = (sint16)((sint32)product >> 8);
        right = left;
    }
    else
    {
        pos_x = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
        voice_rec->pos.wrap.x = (uint16)pos_x;
        pos_y = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
        voice_rec->pos.wrap.y = (uint16)pos_y;
        pos_z = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
        voice_rec->pos.wrap.z = (uint16)pos_z;
        level_pan_voice(channel, &left, &right, (sint32)mode);
        if (!left && !right)
        {
            right = 1;
            left = 1;
        }
    }
    level_start_sample(bank, sample, channel, left, right, pitch, variation);
    return channel;
}

void level_reset_audio_banks(void)
{
    FUNCTION_MARKER(0x800427CC, "LEVEL.BIN");
    level_reset_sample_banks();
    level_reset_bank_slots();
}

sint32 level_play_voice_zero(uint32 bank, sint32 sample, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 ramp_limit, uint32 repeat, uint32 mode, uint32 flags)
{
    LEVEL_VOICE *voice_rec = &level_audio.voices[0];
    uint32 scaled, random, product, divisor, pos_x, pos_y, pos_z;
    sint16 left = 0, right = 0;
    FUNCTION_MARKER(0x80041FC4, "LEVEL.BIN");
#ifdef _DEBUG
    printf("PlaySfx0 (%2ld, %3ld)\n", (long)(sint16)bank, (long)sample);
    fflush(stdout);
#endif
    bank &= 0xFFFF;
    if (bank >= 8 || sample < 0 || !level_audio.banks[bank].loaded)
        return -1;
    voice_rec->bank = (sint16)bank;
    scaled = volume << 7;
    voice_rec->scaled_volume = scaled;
    voice_rec->sample = sample;
    if ((sint32)scaled > 0xFF0000)
        voice_rec->scaled_volume = 0xFF0000;
    voice_rec->volume = volume;
    voice_rec->spread = spread;
    voice_rec->pitch = pitch;
    voice_rec->repeat = (uint8)repeat;
    voice_rec->age = (uint16)0;
    voice_rec->variation = variation;
    voice_rec->distance_mode = (uint8)mode;
    if (spread)
    {
        random = random_next();
        scaled = voice_rec->scaled_volume;
        product = scaled * spread;
        divisor = product << 1;
        if (!divisor)
            runtime_error("Original sound division BREAK 0x1C00", 0x800420E4);
        if (divisor == 0xFFFFFFFF && random == 0x80000000)
            runtime_error("Original sound division BREAK 0x1800", 0x800420FC);
        voice_rec->scaled_volume = scaled + (product - (sint32)random % (sint32)divisor);
    }
    voice_rec->ramp_limit = (uint8)ramp_limit;
    voice_rec->fade_remaining = (uint8)0;
    voice_rec->ramp_counter = (uint8)0;
    voice_rec->owner = owner ? actor_slot_handle(registered_actor_slot(owner)) : 0;
    voice_rec->flags = flags;
    if (!owner || registered_actor_slot(owner)->flags & 0x40000000)
    {
        scaled = voice_rec->scaled_volume;
        voice_rec->pos.wrap.x = (uint16)0;
        voice_rec->pos.wrap.y = (uint16)0;
        voice_rec->pos.wrap.z = (uint16)0;
        product = ((sint32)scaled >> 10) * (uint32)level_parameters.effects_volume;
        voice_rec->flags |= 1;
        left = (sint16)((sint32)product >> 8);
        right = left;
    }
    else
    {
        pos_x = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
        voice_rec->pos.wrap.x = (uint16)pos_x;
        pos_y = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
        voice_rec->pos.wrap.y = (uint16)pos_y;
        pos_z = (uint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
        voice_rec->pos.wrap.z = (uint16)pos_z;
        level_pan_voice(0, &left, &right, (sint32)mode);
        if (!left && !right)
        {
            right = 1;
            left = 1;
        }
    }
    level_start_sample(bank, sample, 0, left, right, pitch, variation);
    return 0;
}

void level_play_projectile_sounds(uint32 owner)
{
    uint32 kind, pitch = 0x10000;
    sint32 choice;
    FUNCTION_MARKER(0x80042DF8, "LEVEL.BIN");
    kind = registered_actor_slot(owner)->kind;
    if (kind == 0x13F1 || kind == 0x13F3)
    {
        choice = (sint16)(((sint32)(random_next() << 1) >> 15) + 9);
        level_play_voice(0, choice, owner, 0x40000, 0, 0x10000, 0x40AC, 0, 0, 3, 0);
        if (kind == 0x13F1)
            pitch = 0x7FFF;
    }
    choice = (sint16)(((sint32)(random_next() << 1) >> 15) + 9);
    level_play_voice(0, choice, owner, 0x40000, 0, pitch, 0x40AC, 0, 0, 3, 0);
    level_play_voice(0, choice, owner, 0x40000, 0, 0x10000, 0x40AC, 0, 0, 3, 0);
}

sint32 level_upload_sample_bank(const uint8 *vab, uint32 bytes, uint32 slot)
{
    FUNCTION_MARKER(0x800418E4, "LEVEL.BIN");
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
            level_fatal_gradient(5, 0x10);
            return -1;
        }
        SpuSetTransferStartAddr(transfer_address);
        sound_transfer_bank_body(vab + header_bytes, sample_bytes);
        SpuIsTransferCompleted(1);
        memcpy(bank->sample_units, vab + header_bytes - 0x200, sizeof(bank->sample_units));
        bank->spu_address = level_audio.next_spu_address;
        for (uint32 idx = 0; idx < 256; ++idx)
        {
            bank->pitch[idx] = (sint16)level_sample_pitch(idx, programs, vab);
        }
        bank->loaded = 1;
        level_audio.next_spu_address += sample_bytes;
    }
    return bank->result;
}

void level_initialize_audio(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x80041260, "LEVEL.BIN");
    sound_init();
    sound_set_master_volume(0x3FFF, 0x3FFF);
    sound_set_cd_mix(1);
    sound_set_cd_volume(0x7FFF, 0x7FFF);
    level_reset_bank_slots();
    for (idx = 0; idx < 8; ++idx)
    {
        level_audio.banks[7 - idx].loaded = 0;
    }
    level_audio.next_spu_address = 0x1010;
    level_audio.pending_keys = 0;
    level_reserve_music_blocks();
}

static void level_reset_bank_slots(void)
{
    FUNCTION_MARKER(0x80042790, "LEVEL.BIN");
    for (uint32 idx = 1; idx < 8; ++idx)
    {
        level_audio.banks[idx].loaded = 0;
        level_audio.banks[idx].result = -1;
    }
}

void level_fade_object_voices(uint32 object, uint32 fade_len)
{
    LEVEL_VOICE *voice_rec;
    uint32 channel;
    FUNCTION_MARKER(0x8004249C, "LEVEL.BIN");
    for (channel = 1; channel < 24; ++channel)
    {
        voice_rec = &level_audio.voices[channel];
        if ((actor_handle_expired(voice_rec->owner) ? 0 : resolve_actor_handle(voice_rec->owner)) == object)
        {
            voice_rec->ramp_limit = (uint8)0;
            voice_rec->fade_len = (uint8)fade_len;
            voice_rec->fade_remaining = (uint8)fade_len;
        }
    }
}

static sint32 level_find_free_voice(void)
{
    uint32 voice, key_status;
    FUNCTION_MARKER(0x80041AA0, "LEVEL.BIN");
    for (voice = 1; voice < 24; ++voice)
    {
        if (level_audio.voices[voice].repeat)
            continue;
        key_status = level_audio.key_status[voice];
        if (!key_status || key_status == 3)
            return (sint32)voice;
    }
    return -1;
}

sint32 level_play_voice(uint32 bank, sint32 sample, uint32 object, uint32 volume, uint32 volume_random, uint32 pitch, uint32 pitch_random, uint32 ramp_limit, uint32 repeat, uint32 distance_mode, uint32 flags)
{
    LEVEL_VOICE *voice_rec;
    uint32 channel, scaled, spread, divisor, random, pos_x, pos_y, pos_z;
    sint16 left = 0, right = 0;
    FUNCTION_MARKER(0x80041CE8, "LEVEL.BIN");
    bank &= 0xFFFF;
    if (bank >= 8 || sample < 0)
        return -1;
    if (!level_audio.banks[bank].loaded)
        return -1;
    channel = level_find_free_voice();
    if (channel == 0xFFFFFFFF)
        return -1;
    voice_rec = &level_audio.voices[channel];
    voice_rec->bank = (sint16)bank;
    voice_rec->sample = sample;
    scaled = volume << 7;
    voice_rec->scaled_volume = scaled;
    if ((sint32)scaled > 0xFF0000)
        voice_rec->scaled_volume = 0xFF0000;
    voice_rec->volume = volume;
    voice_rec->spread = volume_random;
    voice_rec->pitch = pitch;
    voice_rec->repeat = (uint8)repeat;
    voice_rec->age = (uint16)0;
    voice_rec->variation = pitch_random;
    voice_rec->distance_mode = (uint8)distance_mode;
    if (volume_random)
    {
        random = random_next();
        scaled = voice_rec->scaled_volume;
        spread = scaled * volume_random;
        divisor = spread << 1;
        if (!divisor)
            runtime_error("Original sound division BREAK 0x1C00", 0x80041E3C);
        if (divisor == 0xFFFFFFFF && random == 0x80000000)
            runtime_error("Original sound division BREAK 0x1800", 0x80041E54);
        voice_rec->scaled_volume = scaled + (spread - (sint32)random % (sint32)divisor);
    }
    voice_rec->ramp_limit = (uint8)ramp_limit;
    voice_rec->fade_remaining = (uint8)0;
    voice_rec->ramp_counter = (uint8)0;
    voice_rec->owner = object ? actor_slot_handle(registered_actor_slot(object)) : 0;
    voice_rec->flags = flags;
    if (!object || registered_actor_slot(object)->flags & 0x40000000)
    {
        scaled = voice_rec->scaled_volume;
        voice_rec->pos.wrap.x = (uint16)0;
        voice_rec->pos.wrap.y = (uint16)0;
        voice_rec->pos.wrap.z = (uint16)0;
        scaled = ((sint32)scaled >> 10) * (uint32)level_parameters.effects_volume;
        voice_rec->flags |= 1;
        left = (sint16)((sint32)scaled >> 8);
        right = left;
    }
    else
    {
        pos_x = (uint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
        voice_rec->pos.wrap.x = (uint16)pos_x;
        pos_y = (uint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
        voice_rec->pos.wrap.y = (uint16)pos_y;
        pos_z = (uint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
        voice_rec->pos.wrap.z = (uint16)pos_z;
        level_pan_voice(channel, &left, &right, (sint32)distance_mode);
        if (!left && !right)
        {
            right = 1;
            left = 1;
        }
    }
    level_start_sample(bank, sample, channel, left, right, pitch, pitch_random);
    return channel;
}

static void level_start_sample(sint32 bank, sint32 sample, uint32 voice, sint32 left, sint32 right, uint32 pitch, uint32 pitch_random)
{
    uint32 bank_idx, sample_idx, product, base_pitch, random;
    uint32 idx, offset = 0, address;
    sint32 variation;
    FUNCTION_MARKER(0x80041B04, "LEVEL.BIN");
    if (voice >= 24)
        runtime_error("Invalid sound voice", voice);
    bank_idx = bank;
    sample_idx = sample;
    if (bank_idx >= 8 || sample_idx > 255 || sample_idx == 255 && bank_idx == 7)
        runtime_error("Invalid sound bank or sample", sample_idx);
    const LEVEL_SAMPLE_BANK *src = &level_audio.banks[bank_idx];
    if ((uint32)(sample_idx == 255 ? level_audio.banks[bank_idx + 1].sample_units[0] : src->sample_units[sample_idx + 1]) < 13)
        return;
    SpuSetVoiceVolume((sint32)voice, (sint16)(left & 0x7FFF), (sint16)(right & 0x7FFF));
    base_pitch = (sint32)(src->pitch[sample_idx] * pitch) >> 16;
    product = base_pitch * pitch_random;
    variation = (sint32)product >> 15;
    if (variation)
    {
        random = random_next();
        if (variation == -1 && random == 0x80000000)
            runtime_error("Original voice pitch division BREAK 0x1800", 0x80041BF8);
        base_pitch += (uint32)((sint32)product >> 16) - (uint32)((sint32)random % variation);
    }
    SpuSetVoicePitch((sint32)voice, (uint16)base_pitch);
    for (idx = 0; idx <= sample_idx; ++idx)
    {
        offset += (uint32)src->sample_units[idx] << 3;
    }
    address = src->spu_address;
    SpuSetVoiceStartAddr((sint32)voice, _spu_FsetRXXa(-1, address + offset) << 3);
    spu_voice_adsr((sint32)voice, 0, 0, 0, 3, 15, 1, 1, 3);
    level_audio.pending_keys |= 1u << (voice & 31);
    level_audio.key_status[voice] = 1;
}

static void level_relative_sound_pos(uint32 camera, const uint16 *pos, sint16 *output)
{
    uint32 handle, origin, x, y, z;
    uint16 dx, dy, dz;
    sint32 coord;
    FUNCTION_MARKER(0x800427F4, "LEVEL.BIN");
    handle = registered_actor_slot(camera)->camera.target_handle;
    origin = resolve_actor_handle(handle);
    if (origin)
    {
        handle = registered_actor_slot(camera)->camera.target_handle;
        origin = resolve_actor_handle(handle);
    }
    else
        origin = camera;
    coord = (sint16)(registered_actor_slot(origin)->motion.pos.wrap.x >> 16);
    dx = (uint16)(pos[0] - coord);
    coord = (sint16)(registered_actor_slot(origin)->motion.pos.wrap.y >> 16);
    dy = (uint16)(pos[1] - coord);
    coord = (sint16)(registered_actor_slot(origin)->motion.pos.wrap.z >> 16);
    dz = (uint16)(pos[2] - coord);
    SetRotMatrix(&registered_actor_slot(camera)->camera.view.matrix);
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

static sint32 level_attenuate_volume(sint32 distance, sint32 mode)
{
    uint32 multiplier, shift, correction;
    sint32 numerator, amount;
    FUNCTION_MARKER(0x80042998, "LEVEL.BIN");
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

static void level_pan_voice(uint32 voice, sint16 *left_out, sint16 *right_out, sint32 mode)
{
    uint32 saved_transform[8];
    sint16 vector[3];
    uint16 output;
    uint32 camera, first_word, second_word;
    sint32 largest, minor_axis, remaining_axis, swap_axis, volume, left, right, scale;
    FUNCTION_MARKER(0x80042AA4, "LEVEL.BIN");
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
    level_relative_sound_pos(camera, level_audio.voices[voice].pos.bits, vector);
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

    largest = vector[0] < 0 ? -vector[0] : (sint32)vector[0];
    minor_axis = vector[1] < 0 ? -vector[1] : (sint32)vector[1];
    remaining_axis = vector[2] < 0 ? -vector[2] : (sint32)vector[2];
    if (largest < minor_axis)
    {
        swap_axis = largest;
        largest = minor_axis;
        minor_axis = swap_axis;
    }
    if (largest < remaining_axis)
    {
        swap_axis = largest;
        largest = remaining_axis;
        remaining_axis = swap_axis;
    }
    volume = level_attenuate_volume(largest + ((minor_axis + remaining_axis) >> 2), mode);
    if (vector[2] > 400)
        vector[0] = (sint16)(vector[0] / (vector[2] - 400));
    if ((vector[0] < 0 ? -vector[0] : (sint32)vector[0]) > 1024)
    {
        if (vector[0] > 0)
        {
            left = 0;
            right = volume;
        }
        else
        {
            left = volume;
            right = 0;
        }
    }
    else
    {
        /* bounded pan factors and volume keep these products within signed32 */
        right = (2048 + vector[0] * 2) * volume / 4096;
        left = (2048 - vector[0] * 2) * volume / 4096;
    }
    if (!level_parameters.stereo)
    {
        right = (left + right) >> 1;
        left = right;
    }
    scale = (sint16)(level_audio.voices[voice].scaled_volume >> 16);
    right = right * scale / 4096;
    left = left * scale / 4096;
    output = (uint16)((uint32)left << 6);
    *left_out = (sint16)output;
    output = (uint16)((uint32)right << 6);
    *right_out = (sint16)output;
}

void level_update_voices(void)
{
    LEVEL_VOICE *voice_rec;
    uint32 mask = 0, idx, bits, channel, owner;
    uint32 age, fade, pos_x, pos_y, pos_z, high, shift, right_word;
    uint32 limit, next, product;
    uint32 step;
    sint16 left = 0, right = 0, divisor;
    FUNCTION_MARKER(0x8004137C, "LEVEL.BIN");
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
            if (voice_rec->repeat)
            {
                voice_rec->repeat = (uint8)0;
                owner = resolve_actor_handle(voice_rec->owner);
                level_restart_voice(voice_rec->bank, (sint32)voice_rec->sample, owner, voice_rec->volume, voice_rec->spread, voice_rec->pitch, voice_rec->variation, 0, 1, channel, 0);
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
            level_stop_voice(channel);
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
                level_queue_voice_stop(channel, &mask);
            }
        }
        else if (!(voice_rec->flags & 1) && level_audio.pan_step == 3)
        {
            level_pan_voice(channel, &left, &right, voice_rec->distance_mode);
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
                    runtime_error("Original volume division BREAK 0x1C00", 0x8004172C);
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

void level_detach_object_voices(uint32 object)
{
    LEVEL_VOICE *voice_rec = &level_audio.voices[1];
    uint32 idx, current;
    FUNCTION_MARKER(0x80042524, "LEVEL.BIN");
    for (idx = 1; idx < 24; ++idx, ++voice_rec)
    {
        if ((actor_handle_expired(voice_rec->owner) ? 0 : resolve_actor_handle(voice_rec->owner)) == object)
        {
            current = object;
            voice_rec->pos.wrap.x = ((uint16)(registered_actor_slot(current)->motion.pos.wrap.x >> 16));
            voice_rec->pos.wrap.y = ((uint16)(registered_actor_slot(current)->motion.pos.wrap.y >> 16));
            voice_rec->pos.wrap.z = ((uint16)(registered_actor_slot(current)->motion.pos.wrap.z >> 16));
            voice_rec->owner = 0;
        }
    }
}

void level_stop_effect_voices(void)
{
    uint32 channel;
    FUNCTION_MARKER(0x800412E0, "LEVEL.BIN");
    for (channel = 1; channel < 24; ++channel)
    {
        level_stop_voice(channel);
    }
    level_audio.pending_keys = 0;
}

static uint32 level_sample_pitch(uint32 sample, uint32 programs, const uint8 *header)
{
    FUNCTION_MARKER(0x8004270C, "LEVEL.BIN");
    return vab_sample_pitch(sample, programs, header, level_audio.key_status);
}

void level_stop_voice(uint32 voice)
{
    LEVEL_VOICE *voice_rec;
    FUNCTION_MARKER(0x800425C4, "LEVEL.BIN");
    if ((sint32)voice <= 0)
        return;
    if (voice >= 24)
        runtime_error("Invalid sound voice", voice);
    SpuSetVoiceVolume((sint32)voice, 0, 0);
    SpuSetVoicePitch((sint32)voice, 0);
    SpuSetKey(0, 1u << (voice & 31));
    voice_rec = &level_audio.voices[voice];
    level_audio.key_status[voice] = 0;
    voice_rec->fade_remaining = (uint8)0;
    voice_rec->repeat = (uint8)0;
    voice_rec->owner = 0;
    voice_rec->age = (uint16)0;
}

void spu_level_irq_callback(void)
{
    if (active_module != 1)
        runtime_error("Inactive SPU callback overlay", 0x8008A7B8);
    level_music_irq();
}

void spu_level_transfer_callback(void)
{
    if (active_module != 1)
        runtime_error("Inactive SPU transfer callback overlay", 0x8008A6D8);
    level_music_transfer_complete();
}

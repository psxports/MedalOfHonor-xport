#include <stdio.h>
#include "batch.h"

uint32 level_music_start_refs_native(XportMemoryRef filename, uint32 filename_bytes)
{
    uint32 size;
    sub_8001DD80(0);
    SpuSetTransferMode(1);
    level_audio.block = 0;
    for (;;) {
        if (file_stream_begin_refs_native(0, filename, filename_bytes, 1, 0xA000, level_audio.samples, NULL)) break;
        fputs("\nWARNING:Audio Stream failed to read from CD. Retrying might screw it up. Retrying...\n", stdout);
        sub_8001D180();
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
    sound_set_irq_callback(spu_level_irq_callback_native);
    sound_set_transfer_callback(spu_level_transfer_callback_native);
    SpuSetVoiceLoopStartAddr(0, level_audio.blocks[0]);
    sub_8001DF70(level_audio.blocks[1] + 32);
    sub_8001DD80(1);
    level_start_music_voice(0);
    return 0;
}

uint32 level_sub_8008A838(uint32 filename)
{
    FUNCTION_MARKER(0x8008A838, "LEVEL.BIN");
    return level_music_start_refs_native(xport_guest_ref(filename), 0);
}

void level_rewind_music(void)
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

void level_start_music_voice(uint32 channel)
{
    uint32 index, address, setting;
    sint16 volume;
    FUNCTION_MARKER(0x8008AA38, "LEVEL.BIN");
    index = level_audio.block;
    address = level_audio.blocks[index];
    setting = game_settings.music_volume;
    SpuSetVoiceStartAddr((sint32)channel, address);
    switch (setting) {
    case 1: volume = 0x800; break;
    case 2: volume = 0x1000; break;
    case 3: volume = 0x2000; break;
    case 4: volume = 0x3000; break;
    case 5: volume = 0x3800; break;
    case 6: volume = 0x3FFF; break;
    default: volume = 0; break;
    }
    SpuSetVoiceVolume((sint32)channel, volume, volume);
    SpuSetVoicePitch((sint32)channel, 0x800);
    spu_voice_adsr_native((sint32)channel, 0, 0, 0, 3, 15, 1, 1, 3);
    SpuSetKey(1, 1u << (channel & 31));
}

void multiplayer_rewind_music(void)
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

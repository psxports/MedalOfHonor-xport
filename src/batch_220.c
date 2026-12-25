#include <stdio.h>
#include "batch.h"

void level_music_transfer_complete(void)
{
    uint32 head, tail;
    FUNCTION_MARKER(0x8008A6D8, "LEVEL.BIN");
    head = level_files.streams[1].size;
    tail = level_files.streams[1].consumed;
    if (level_audio.cursor != 0) {
        level_audio.cursor = 0;
        if ((sint32)(head - tail) < 0xA000) {
            printf("Replaying audio from start in frame %d\n", r_s32(0x8009A5D8));
            level_rewind_music();
        } else {
            level_refill_music(1, 0xA000);
        }
    } else {
        if ((sint32)(head - tail) < 0xA000) level_rewind_music();
        level_audio.cursor += 0x5000;
    }
    level_audio.remaining = level_audio.remaining - 0x5000;
    sub_8001DD80(1);
}

void level_music_irq(void)
{
    uint32 index, address;
    FUNCTION_MARKER(0x8008A7B8, "LEVEL.BIN");
    level_audio.transfer_pending = 1;
    sub_8001DD80(0);
    index = level_audio.block;
    address = level_audio.blocks[index];
    SpuSetTransferStartAddr(address);
    index = level_audio.block;
    address = level_audio.blocks[index];
    sub_8001DF70(address + 32);
    index = level_audio.block;
    level_audio.block = index ^ 1;
}

void multiplayer_music_transfer_complete(void)
{
    uint32 head, tail;
    FUNCTION_MARKER(0x80089188, "LEVEL2P.BIN");
    head = level_files.streams[1].size;
    tail = level_files.streams[1].consumed;
    if (level_audio.cursor != 0) {
        level_audio.cursor = 0;
        if ((sint32)(head - tail) < 0xA000) {
            printf("Replaying audio from start in frame %d\n", r_s32(0x800968E0));
            multiplayer_rewind_music();
        } else {
            multiplayer_refill_music(1, 0xA000);
        }
    } else {
        if ((sint32)(head - tail) < 0xA000) multiplayer_rewind_music();
        level_audio.cursor += 0x5000;
    }
    level_audio.remaining = level_audio.remaining - 0x5000;
    sub_8001DD80(1);
}

void multiplayer_music_irq(void)
{
    uint32 index, address;
    FUNCTION_MARKER(0x80089268, "LEVEL2P.BIN");
    level_audio.transfer_pending = 1;
    sub_8001DD80(0);
    index = level_audio.block;
    address = level_audio.blocks[index];
    SpuSetTransferStartAddr(address);
    index = level_audio.block;
    address = level_audio.blocks[index];
    sub_8001DF70(address + 32);
    index = level_audio.block;
    level_audio.block = index ^ 1;
}


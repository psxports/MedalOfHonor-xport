#include "batch.h"

uint32 level_music_start_refs_native(XportMemoryRef filename, uint32 filename_bytes)
{
    uint32 buffer, file, size, cursor;
    sub_8001DD80(0);
    SpuSetTransferMode(1);
    buffer = r_u32(0x800A0144);
    w_u8(0x800A0150, 0);
    if (!buffer) w_u32(0x800A0144, 0x800A015C);
    for (;;) {
        buffer = r_u32(0x800A0144);
        if (file_stream_begin_refs_native(0, filename, filename_bytes, 1, 0xA000, buffer)) break;
        printf_no_arguments_guest(0x8003D568, 87);
        sub_8001D180();
        level_sub_80049410();
    }
    file = r_u32(0x80093B34);
    buffer = r_u32(0x800A0144);
    size = r_u32(file + 4);
    w_u32(0x800A0148, buffer);
    w_u32(0x800A014C, size);
    w_u32(0x800A012C, size);
    level_sub_80049A9C();
    spu_transfer_callback_image_guest(0, "LEVEL.BIN");
    SpuSetTransferStartAddr(r_u32(0x800A0134));
    sub_8001575C(r_u32(0x800A0148), 0x5000);
    cursor = r_u32(0x800A0148);
    size = r_u32(0x800A012C);
    w_u32(0x800A0148, cursor + 0x5000);
    w_u32(0x800A012C, size - 0x5000);
    SpuIsTransferCompleted(1);
    SpuSetTransferStartAddr(r_u32(0x800A0134 + 4));
    cursor = r_u32(0x800A0148);
    w_u8(cursor + 0x4FF1, 3);
    sub_8001575C(r_u32(0x800A0148), 0x5000);
    size = r_u32(0x800A012C);
    buffer = r_u32(0x800A0144);
    w_u32(0x800A0148, buffer);
    w_u32(0x800A012C, size - 0x5000);
    SpuIsTransferCompleted(1);
    level_sub_80049854(1, 0xA000);
    SpuSetTransferMode(0);
    spu_irq_callback_image_guest(0x8008A7B8, "LEVEL.BIN");
    spu_transfer_callback_image_guest(0x8008A6D8, "LEVEL.BIN");
    SpuSetVoiceLoopStartAddr(0, r_u32(0x800A0134));
    sub_8001DF70(r_u32(0x800A0134 + 4) + 32);
    sub_8001DD80(1);
    level_sub_8008AA38(0);
    return 0;
}

uint32 level_sub_8008A838(uint32 filename)
{
    FUNCTION_MARKER(0x8008A838, "LEVEL.BIN");
    return level_music_start_refs_native(xport_guest_ref(filename), 0);
}

void level_sub_8008A9E4(void)
{
    uint32 file, size;
    FUNCTION_MARKER(0x8008A9E4, "LEVEL.BIN");
    file = r_u32(0x80093B34);
    size = r_u32(file + 4);
    w_u32(0x80093B40, 0);
    w_u32(0x800A014C, size);
    w_u32(0x800A012C, size);
    w_u32(0x80093B38, 0);
    level_sub_80049854(1, 0xA000);
}

void level_sub_8008AA38(uint32 channel)
{
    uint32 index, address, setting;
    sint16 volume;
    FUNCTION_MARKER(0x8008AA38, "LEVEL.BIN");
    index = r_u8(0x800A0150);
    address = r_u32(0x800A0134 + index * 4);
    setting = r_u32(0x8003864C);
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

void level2p_sub_80089494(void)
{
    uint32 file, size;
    FUNCTION_MARKER(0x80089494, "LEVEL2P.BIN");
    file = r_u32(0x8008FE14);
    size = r_u32(file + 4);
    w_u32(0x8008FE20, 0);
    w_u32(0x8009F48C, size);
    w_u32(0x8009F46C, size);
    w_u32(0x8008FE18, 0);
    level2p_sub_8004A23C(1, 0xA000);
}

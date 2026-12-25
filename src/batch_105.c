#include "batch.h"
#include "xport_trace.h"

uint32 level_restart_voice(uint32 bank, sint32 sample, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 unused, uint32 repeat, uint32 channel, uint32 mode)
{
    LEVEL_VOICE *record;
    uint32 scaled, random, product, divisor, value;
    sint16 left = 0, right = 0;
    FUNCTION_MARKER(0x80042250u, "LEVEL.BIN");

    bank &= 0xFFFFu;
    if (bank >= 8u || sample < 0) return 0xFFFFFFFFu;
    if (!level_audio.banks[bank].loaded) return 0xFFFFFFFFu;
    record = &level_audio.voices[channel];
    scaled = volume << 7;
    record->scaled_volume = scaled;
    if ((sint32)scaled > 0xFF0000) record->scaled_volume = 0xFF0000u;
    record->repeat = (uint8)repeat;
    record->age = (uint16)0u;
    record->distance_mode = (uint8)mode;
    if (spread) {
        random = random_next();
        scaled = record->scaled_volume;
        product = scaled * spread;
        divisor = product << 1;
        if (!divisor)
            draft_fail_fast("Original sound division BREAK 0x1C00", 0x8004233Cu);
        if (divisor == 0xFFFFFFFFu && random == 0x80000000u)
            draft_fail_fast("Original sound division BREAK 0x1800", 0x80042354u);
        value = product - (uint32)((sint32)random % (sint32)divisor);
        record->scaled_volume = scaled + value;
    }
    record->fade_remaining = (uint8)0u;
    record->ramp_counter = (uint8)0u;
    if (!owner || (r_u32(owner + 0xCu) & 0x40000000u)) {
        scaled = record->scaled_volume;
        record->position[0] = (uint16)0u;
        record->position[1] = (uint16)0u;
        record->position[2] = (uint16)0u;
        value = r_u8(0x800939FEu);
        product = (uint32)((sint32)scaled >> 10) * value;
        value = record->flags;
        record->flags = value | 1u;
        left = (sint16)((sint32)product >> 8);
        right = left;
    } else {
        value = r_u16(owner + 0x20Eu);
        record->position[0] = (uint16)value;
        value = r_u16(owner + 0x212u);
        record->position[1] = (uint16)value;
        value = r_u16(owner + 0x216u);
        record->position[2] = (uint16)value;
        level_pan_voice(channel, &left, &right, (sint32)mode);
        if (!left && !right) {
            right = 1;
            left = 1;
        }
    }
    level_start_sample(bank, sample, channel, left, right, pitch, variation);
    return channel;
}

void sub_800427CC(void)
{
    FUNCTION_MARKER(0x800427CCu, "LEVEL.BIN");
    level_reset_sample_banks();
    level_reset_bank_slots();
}

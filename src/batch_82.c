#include "batch.h"

uint32 sub_8005EA54(uint32 kind, sint32 identifier, uint32 type, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8, uint32 parameter9)
{
    uint16 choices[25];
    uint32 owner, flags, state, index, word, random, parity, resource, small;
    FUNCTION_MARKER(0x8005EA54, "LEVEL.BIN");
    owner = level_sub_8006B5B8(0, 0x2C, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner) return 0;
    w_u32(owner + 8, 0x20);
    w_u32(owner + 0x36C, 0x8005EDF8);
    flags = r_u32(owner + 16);
    w_u32(owner + 0x384, 0x8005F008);
    w_u32(owner + 0x14, 0);
    w_u32(owner + 0x370, 0);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    w_u32(owner + 16, flags | 0x200);
    flags = player_progress.active_cheats;
    state = r_u32(owner + 0x388);
    if (flags & 4) {
        for (index = 0; index < 12; ++index) {
            word = r_u32(0x8003C2E0 + index * 4);
            choices[index * 2] = word;
            choices[index * 2 + 1] = word >> 16;
        }
        choices[24] = r_s16(0x8003C310);
        random = random_next();
        index = random % 25;
        parity = random_next() % 2;
        kind = choices[index];
        identifier = 0;
        if (index >= 20) {
            resource = level_sub_8006A910(0xB8534EAA);
            resource = level_sub_8006A8FC(resource);
            identifier = r_u8(resource + 0xC8);
        }
        if (parity) {
            small = identifier != 0 || kind == 0x1F || kind == 0x1A || kind == 0x19;
            if (!small && kind == 0x2C) {
                word = r_u32(0x800939F4);
                if (word == 2) small = 1;
                else small = r_u32(0x800939F8) == 1;
            }
            random = random_next();
            if (small) parameter7 = ((random * 12000) >> 15) + 0x2000;
            else parameter7 = ((random * 20000) >> 15) + 0x4000;
        }
    } else {
        word = r_u32(0x800939F4);
        switch (word) {
        case 2:
        case 5:
            parameter7 = 0x8000;
            break;
        case 3:
            parameter7 = 0x10000;
            if (r_u32(0x800939F8) == 1) parameter7 = 0x8000;
            break;
        case 4:
        case 8:
        case 9:
            parameter7 = 0x10000;
            break;
        default:
            break;
        }
    }
    w_u8(state + 0x27, identifier);
    w_u16(state + 0x24, kind);
    w_u32(state + 8, 0);
    w_u32(state + 12, type);
    w_u32(state + 16, parameter4);
    w_u32(state + 20, parameter5);
    w_u32(state + 28, parameter7);
    w_u32(state + 24, parameter6);
    w_u8(state + 0x28, 0);
    w_u32(state + 32, parameter8);
    w_u8(state + 0x26, 0xFF);
    w_u32(state + 4, 0);
    w_u32(state, parameter9);
    flags = r_u32(owner + 12);
    w_u32(owner + 12, flags | 0x40000000);
    level_play_voice(0, 0x13, owner, 0x10000, 0, 0x10000, 0x3333, 0, 0, 0, 0);
    return owner;
}

void sub_8005EDF8(uint32 owner)
{
    uint32 state, now, age, index, root, world, record, link, node, value, flags;
    uint32 random, due, volume, volume_random, pitch, pitch_random, voice_result;
    sint32 first_height, second_height, voice, bank, sample, divisor, remainder;
    FUNCTION_MARKER(0x8005EDF8, "LEVEL.BIN");
    state = r_u32(owner + 0x388);
    now = VSync(-1);
    age = r_u32(state + 4) + 1;
    w_u32(state + 4, age);
    if ((sint32)age >= 1801) {
        level_sub_8006B8F0(owner);
        return;
    }
    index = r_u32(state);
    root = r_u32(0x8009D648);
    world = r_u32(root + 0x388);
    record = r_u32(world + 8) + index * 0x34;
    index = r_u32(record + 0x2C);
    link = r_u32(world + 0x14) + (index << 3);
    node = r_u32(link + 4);
    first_height = r_s16(node + 0x34);
    second_height = r_s16(record + 4);
    if (first_height == second_height && (r_u32(link) & 2)) {
        level_sub_8006B8F0(owner);
        return;
    }
    flags = r_s8(state + 0x28);
    if (!(flags & 0x80)) {
        voice = r_s8(state + 0x26);
        if (voice != -1 && (uint32)voice >= 24) draft_fail_fast("Invalid sound voice", (uint32)voice);
        if (voice == -1 || level_audio.key_status[(uint32)voice] != 1) {
            flags = r_u8(state + 0x28);
            voice = r_s8(state + 0x26);
            w_u32(state + 8, now);
            w_u8(state + 0x28, flags | 0x80);
            if (voice != -1) {
                value = r_u32(state + 12);
                divisor = r_s32(state + 16);
                w_u32(state + 8, now + value);
                if (divisor > 0) {
                    random = random_next();
                    divisor = r_s32(state + 16);
                    if (!divisor) {
                        draft_fail_fast("original division BREAK 0x1c00", 0x8005EF44);
                        return;
                    }
                    if (divisor == -1 && random == 0x80000000) {
                        draft_fail_fast("original division BREAK 0x1800", 0x8005EF5C);
                        return;
                    }
                    remainder = (sint32)random % divisor;
                    due = r_u32(state + 8);
                    w_u32(state + 8, due + remainder);
                }
            }
        }
        flags = r_s8(state + 0x28);
        if (!(flags & 0x80)) return;
    }
    due = r_u32(state + 8);
    if ((sint32)now < (sint32)due) return;
    volume_random = r_u32(state + 24);
    bank = r_s8(state + 0x27);
    sample = r_s16(state + 0x24);
    pitch = r_u32(state + 28);
    pitch_random = r_u32(state + 32);
    volume = r_u32(state + 20);
    voice_result = level_play_voice(bank, sample, owner, volume, volume_random, pitch, pitch_random, 0, 0, 0, 0);
    flags = r_u8(state + 0x28);
    w_u8(state + 0x26, voice_result);
    w_u8(state + 0x28, flags ^ 0x80);
}

void sub_8005F008(uint32 owner)
{
    uint32 state;
    sint32 voice;
    FUNCTION_MARKER(0x8005F008, "LEVEL.BIN");
    state = r_u32(owner + 0x388);
    voice = r_s8(state + 0x26);
    if (voice > 0) level_stop_voice(voice);
    w_u32(0x80097FE0, 0xFFFFFFFF);
    w_u32(0x80097FE4, 0);
    w_u32(owner + 0x36C, 0);
    sub_8006A318(owner);
}

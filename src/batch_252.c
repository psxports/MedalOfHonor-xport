#include "batch.h"

uint32 level2p_sub_800808E8(uint32 pickup, uint32 target)
{
    uint32 data, index = 0, amount, report = 1;
    sint32 count, wanted;
    FUNCTION_MARKER(0x800808E8, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    count = r_s32(0x8009A664);
    data = r_u32(pickup + 0x388);
    if (count > 0) {
        wanted = r_s8(data + 0x26);
        for (; (sint32)index < count; ++index) {
            if (r_u8(0x8009AB8C + index) == wanted) {
                amount = r_u16(data + 0x24);
                level2p_sub_800433C4(target, index, amount);
                break;
            }
        }
        count = r_s32(0x8009A664);
        report = (sint32)index >= count;
    }
    if (report) level2p_sub_800885B8(2, 8);
    level2p_sub_800806A8(pickup, target, data, 0);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

uint32 level2p_sub_800809D8(uint32 pickup, uint32 target)
{
    uint32 flags, data, selected, handle, index, kind, amount;
    FUNCTION_MARKER(0x800809D8, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    flags = player_progress.active_cheats;
    data = r_u32(pickup + 0x388);
    selected = target;
    if (flags & 1) {
        handle = r_u32(data + 0x20);
        selected = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
    }
    flags = r_u32(selected + 0xC);
    if (flags & 0x20100000) {
        level2p_sub_80080614(pickup, target);
        return 0;
    }
    for (index = 0; index < 4; ++index) {
        kind = r_u8(data + 0x2C + index);
        amount = r_u16(data + 0x24 + index * 2);
        level2p_sub_800433C4(target, kind, amount);
    }
    level2p_sub_800806A8(pickup, selected, data, 0);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

uint32 level2p_sub_80080B00(uint32 pickup, uint32 target)
{
    uint32 data, selected;
    FUNCTION_MARKER(0x80080B00, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    data = r_u32(pickup + 0x388);
    selected = level2p_sub_80081C10(target, data, 3);
    if (!selected) {
        level2p_sub_80080614(pickup, target);
        return 0;
    }
    level2p_sub_800806A8(pickup, selected, data, 1);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

uint32 level2p_sub_80080B98(uint32 pickup, uint32 target)
{
    uint32 data, selected;
    FUNCTION_MARKER(0x80080B98, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    data = r_u32(pickup + 0x388);
    selected = level2p_sub_80081C10(target, data, 4);
    if (!selected) {
        level2p_sub_80080614(pickup, target);
        return 0;
    }
    level2p_sub_800806A8(pickup, selected, data, 1);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

uint32 level2p_sub_80080C30(uint32 pickup, uint32 target)
{
    uint32 data, selected;
    FUNCTION_MARKER(0x80080C30, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    data = r_u32(pickup + 0x388);
    selected = level2p_sub_80081C10(target, data, 5);
    if (!selected) {
        level2p_sub_80080614(pickup, target);
        return 0;
    }
    level2p_sub_800806A8(pickup, selected, data, 1);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

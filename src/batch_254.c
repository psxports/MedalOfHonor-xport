#include "batch.h"

uint32 level2p_sub_80081134(uint32 pickup, uint32 target)
{
    uint32 data, selected;
    FUNCTION_MARKER(0x80081134, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    data = r_u32(pickup + 0x388);
    selected = level2p_sub_80081C10(target, data, 11);
    if (!selected) {
        level2p_sub_80080614(pickup, target);
        return 0;
    }
    level2p_sub_800806A8(pickup, selected, data, 1);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

uint32 level2p_sub_800811CC(uint32 pickup, uint32 target)
{
    uint32 data, selected;
    FUNCTION_MARKER(0x800811CC, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    data = r_u32(pickup + 0x388);
    selected = level2p_sub_80081C10(target, data, 12);
    if (!selected) {
        level2p_sub_80080614(pickup, target);
        return 0;
    }
    level2p_sub_800806A8(pickup, selected, data, 1);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

uint32 level2p_sub_80081264(uint32 pickup, uint32 target)
{
    uint32 data, selected;
    FUNCTION_MARKER(0x80081264, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    data = r_u32(pickup + 0x388);
    selected = level2p_sub_80081C10(target, data, 13);
    if (!selected) {
        level2p_sub_80080614(pickup, target);
        return 0;
    }
    level2p_sub_800806A8(pickup, selected, data, 1);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

uint32 level2p_sub_800812FC(uint32 pickup, uint32 target)
{
    uint32 data, selected;
    FUNCTION_MARKER(0x800812FC, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    data = r_u32(pickup + 0x388);
    selected = level2p_sub_80081C10(target, data, 14);
    if (!selected) {
        level2p_sub_80080614(pickup, target);
        return 0;
    }
    level2p_sub_800806A8(pickup, selected, data, 1);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

uint32 level2p_sub_80081394(uint32 pickup, uint32 target)
{
    uint32 data, selected;
    FUNCTION_MARKER(0x80081394, "LEVEL2P.BIN");
    if (!level2p_sub_80080830(pickup, target)) return 0;
    data = r_u32(pickup + 0x388);
    selected = level2p_sub_80081C10(target, data, 15);
    if (!selected) {
        level2p_sub_80080614(pickup, target);
        return 0;
    }
    level2p_sub_800806A8(pickup, selected, data, 1);
    level2p_sub_800807DC(pickup, data);
    return 1;
}

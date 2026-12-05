#include "batch.h"

void level_sub_80079A50(uint32 owner)
{
    uint32 source;
    uint32 state;
    uint32 model;
    uint32 source_state;
    uint32 flags;
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 effect;
    uint32 port;

    FUNCTION_MARKER(0x80079A50, "LEVEL.BIN");
    source = r_u32(0x8009D638);
    state = r_u32(owner + 0x388);
    model = r_u32(source + 0x100);
    source_state = r_u32(source + 0x388);
    if (model == 0 || r_u32(model + 0x74) == 0 ||
        (r_u32(source_state + 0x9C) & 0x800) == 0)
        goto inactive_source;

    first = r_u32(source + 0x284);
    w_u32(owner + 0x284, first);
    first = r_u32(source + 0x20C);
    second = r_u32(source + 0x210);
    third = r_u32(source + 0x214);
    w_u32(owner + 0x20C, first);
    w_u32(owner + 0x210, second);
    w_u32(owner + 0x214, third);
    first = r_u32(source + 0x228);
    second = r_u32(source + 0x22C);
    third = r_u32(source + 0x230);
    w_u32(owner + 0x228, first);
    w_u32(owner + 0x22C, second);
    w_u32(owner + 0x230, third);
    first = r_u32(source + 0x258);
    second = r_u32(source + 0x25C);
    third = r_u32(source + 0x260);
    w_u32(owner + 0x258, first);
    w_u32(owner + 0x25C, second);
    w_u32(owner + 0x260, third);
    first = r_u32(source + 0x264);
    second = r_u32(source + 0x268);
    third = r_u32(source + 0x26C);
    w_u32(owner + 0x264, first);
    w_u32(owner + 0x268, second);
    w_u32(owner + 0x26C, third);
    if (r_s16(owner + 0x11C) == -1) {
        flags = r_u32(state);
        w_u32(state, flags | 0x8000);
    }
    flags = r_u32(state);
    if ((flags & 0x10000) != 0) {
        port = r_s8(state + 0x152);
        if (level_sub_8006D600(0x32, port) != 0)
            goto finish;
    } else {
        if (r_u32(source + 0x54) != 0xFFFFFFFF)
            goto finish;
        effect = sub_8004F748(1, 0x32, 0xF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0);
        if (effect != 0) {
            flags = r_u32(state);
            port = r_u8(state + 0x152);
            w_u32(state, flags | 0x10000);
            w_u8(effect + 0x35, port);
            goto finish;
        }
    }
    flags = r_u32(0x8009C840);
    w_u32(0x8009C840, flags | 2);
    port = r_u8(state + 0x152);
    sub_8004D8DC(port, 0, 0, 0, 0);
    flags = r_u32(owner + 0x38);
    w_u32(owner + 0x38, flags | 0x4000);
    goto finish;

inactive_source:
    if ((r_u32(owner + 0xC) & 0x100000) != 0) {
        w_u32(0x8009D650, 0);
        flags = r_u32(0x8009C840);
        w_u32(0x8009C840, flags | 0x202);
        sub_8004F748(1, 0, 5, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0x8009A630);
        sub_8004F748(1, 5, 0x19, 0, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0x8009A630);
        port = r_u8(state + 0x152);
        sub_8004D8DC(port, 0, 0, 0, 0);
    }
finish:
    level_sub_8003FBFC(owner);
    if (r_s32(owner + 0x288) < 0) {
        w_u32(owner + 0x288, 1);
        w_u32(owner + 0x28C, 1);
        first = r_u32(owner + 0x22C);
        w_u32(owner + 0x22C, first + 0x08000000);
    }
    level_sub_8003F8F0(owner);
    r_u32(owner + 0x388);
    level_sub_80080478();
}

void level2p_sub_80074648(uint32 owner)
{
    uint32 source;
    uint32 state;
    uint32 handle;
    uint32 model;
    uint32 source_state;
    uint32 flags;
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 effect;
    uint32 port;
    uint32 clock;
    uint32 deadline;
    uint32 other;
    uint32 other_state;
    uint32 saved_flags;
    uint32 other_flags;

    FUNCTION_MARKER(0x80074648, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    handle = r_u32(state + 0xA0);
    source = 0;
    if (handle != 0)
        source = r_u32(0x80099460 + (handle & 0xFFFF) * 4);
    model = r_u32(source + 0x100);
    source_state = r_u32(source + 0x388);
    if (model == 0 || r_u32(model + 0x74) == 0 ||
        (r_u32(source_state + 0x9C) & 0x800) == 0)
        goto inactive_source;

    first = r_u32(source + 0x284);
    w_u32(owner + 0x284, first);
    first = r_u32(source + 0x20C);
    second = r_u32(source + 0x210);
    third = r_u32(source + 0x214);
    w_u32(owner + 0x20C, first);
    w_u32(owner + 0x210, second);
    w_u32(owner + 0x214, third);
    first = r_u32(source + 0x228);
    second = r_u32(source + 0x22C);
    third = r_u32(source + 0x230);
    w_u32(owner + 0x228, first);
    w_u32(owner + 0x22C, second);
    w_u32(owner + 0x230, third);
    first = r_u32(source + 0x258);
    second = r_u32(source + 0x25C);
    third = r_u32(source + 0x260);
    w_u32(owner + 0x258, first);
    w_u32(owner + 0x25C, second);
    w_u32(owner + 0x260, third);
    first = r_u32(source + 0x264);
    second = r_u32(source + 0x268);
    third = r_u32(source + 0x26C);
    w_u32(owner + 0x264, first);
    w_u32(owner + 0x268, second);
    w_u32(owner + 0x26C, third);
    if (r_s16(owner + 0x11C) == -1) {
        flags = r_u32(state);
        w_u32(state, flags | 0x8000);
    }
    flags = r_u32(state);
    if ((flags & 0x10000) != 0) {
        port = r_s8(state + 0x726);
        if (level2p_sub_800687CC(0x32, port) != 0)
            goto finish;
    } else {
        if (r_u32(source + 0x54) != 0xFFFFFFFF)
            goto finish;
        port = r_u8(state + 0x726);
        effect = sub_80050528((8u << (port & 31)) | 1, 0x32, 0xF, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0);
        if (effect != 0) {
            flags = r_u32(state);
            port = r_u8(state + 0x726);
            w_u32(state, flags | 0x10000);
            w_u8(effect + 0x35, port);
            goto finish;
        }
    }
    flags = r_u32(0x80098B8C);
    w_u32(0x80098B8C, flags | 2);
    port = r_u8(state + 0x726);
    sub_8004E5D4(port, 0, 0, 0, 0);
    flags = r_u32(owner + 0x38);
    w_u32(owner + 0x38, flags | 0x4000);
    goto finish;

inactive_source:
    if ((r_u32(owner + 0xC) & 0x100000) == 0)
        goto finish;
    clock = r_u32(0x800968E4);
    deadline = r_u32(state + 0x8DC);
    if (clock < deadline) {
        flags = r_u32(state + 0x4A8);
        if ((flags & 2) == 0)
            goto finish;
        port = r_u8(state + 0x726);
        if ((r_u32(0x8008FE5C + port * 4) & 0xF0FF) == 0)
            goto finish;
    }
    other = r_u32(0x8009943C);
    if (owner == other)
        other = r_u32(0x80099440);
    other_state = r_u32(other + 0x388);
    saved_flags = r_u32(0x80098B8C);
    w_u32(0x80099438, 0);
    other_flags = r_u32(other_state);
    w_u32(0x80098B8C, saved_flags | 2);
    w_u32(other_state, other_flags & 0xF7FFFFFF);
    port = r_u8(state + 0x726);
    w_u32(0x80098B8C, saved_flags | (port != 0 ? 0x402 : 0x202));
    port = r_u8(state + 0x726);
    sub_80050528((8u << (port & 31)) | 1, 0, 5, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0x8009697C);
    port = r_u8(state + 0x726);
    sub_80050528((8u << (port & 31)) | 1, 5, 0x19, 0, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0x8009697C);
    port = r_u8(state + 0x726);
    sub_8004E5D4(port, 0, 0, 0, 0);
finish:
    level2p_sub_8003FF0C(owner);
    if (r_s32(owner + 0x288) < 0) {
        w_u32(owner + 0x288, 1);
        w_u32(owner + 0x28C, 1);
        first = r_u32(owner + 0x22C);
        w_u32(owner + 0x22C, first + 0x08000000);
    }
    level2p_sub_8003FC00(owner);
    source_state = r_u32(owner + 0x388);
    level2p_sub_80075894(owner, source_state);
    if (r_u32(0x800968C4) != 0xFFFFFFFF) {
        if ((r_u32(0x800968E4) & 0x1F) == 0)
            level2p_sub_8007D0DC(owner, state);
    }
}

void level_sub_80080478(void)
{
    FUNCTION_MARKER(0x80080478, "LEVEL.BIN");
    return;
}

#include "batch.h"

static void peer_pickup_duration_type(uint32 state)
{
    uint32 index = r_u32(state + 4);
    w_u16(state + 0x24, 1200);
    w_u16(state + 0x26, r_u16(0x8009ABF8 + index * 52 + 0xC));
}

void sub_8008142C(uint32 geometry, uint32 state)
{
    uint32 index, type;
    FUNCTION_MARKER(0x8008142C, "LEVEL2P.BIN");

    index = r_u32(state + 4);
    w_u32(state + 0x10, 0xFFFFFFFF);
    type = r_u16(0x8009ABF8 + index * 52 + 0xC);
    w_u32(state + 0x24, 0x200000 >> ((8 - type) & 31));
}

void sub_80081474(uint32 geometry, uint32 state)
{
    uint32 entry, index;
    sint32 count, type;
    FUNCTION_MARKER(0x80081474, "LEVEL2P.BIN");

    index = r_u32(state + 4);
    w_u32(state + 0x10, 0xFFFFFFFF);
    entry = 0x8009ABF8 + index * 52;
    count = r_s32(0x8009A664);
    type = (sint8)r_u8(entry + 0xC);
    if (count > 0) {
        index = 0;
        do {
            uint32 candidate = r_u8(0x8009AB8C + index);
            ++index;
            if ((sint32)candidate == type) {
                candidate = r_u8(entry + 0xC);
                w_u8(state + 0x26, candidate);
                w_u16(state + 0x24, r_u16(entry + 0xE));
                return;
            }
            count = r_s32(0x8009A664);
        } while ((sint32)index < count);
    }
    w_u32(state + 0x10, 0);
    w_u32(state + 0x14, 0xFFFFFFFF);
}

void sub_80081514(uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x80081514, "LEVEL2P.BIN");

}

void sub_8008151C(uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x8008151C, "LEVEL2P.BIN");

    peer_pickup_duration_type(state);
}

void sub_80081554(uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x80081554, "LEVEL2P.BIN");

    w_u16(state + 0x24, 1200);
}

void sub_80081560(uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x80081560, "LEVEL2P.BIN");

    w_u16(state + 0x24, 1800);
}

void sub_8008156C(uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x8008156C, "LEVEL2P.BIN");

    peer_pickup_duration_type(state);
}

void sub_800815A4(uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x800815A4, "LEVEL2P.BIN");

    peer_pickup_duration_type(state);
}

void sub_800815DC(uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x800815DC, "LEVEL2P.BIN");

    peer_pickup_duration_type(state);
}

void sub_80081614(uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x80081614, "LEVEL2P.BIN");

}

void sub_8008161C(uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x8008161C, "LEVEL2P.BIN");

    w_u16(state + 0x24, 600);
}

void sub_80081628(uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x80081628, "LEVEL2P.BIN");

    peer_pickup_duration_type(state);
}

void sub_80081660(uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x80081660, "LEVEL2P.BIN");

    w_u16(state + 0x24, 600);
}

void sub_8008166C(uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x8008166C, "LEVEL2P.BIN");

    w_u16(state + 0x24, 600);
}

void sub_80081678(uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x80081678, "LEVEL2P.BIN");

    peer_pickup_duration_type(state);
}

void sub_800816B0(uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x800816B0, "LEVEL2P.BIN");

    w_u16(state + 0x24, 1800);
}

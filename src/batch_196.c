#include "batch.h"

sint32 level_sub_8007A290(uint32 owner)
{
    uint32 state;
    uint32 current;
    uint32 candidate;
    sint32 limit;
    sint32 index;
    sint32 start;

    FUNCTION_MARKER(0x8007A290, "LEVEL.BIN");
    state = r_u32(owner + 0x388);
    current = r_u8(state + 0x54);
    limit = r_s32(0x8009E874);
    candidate = current + 1;
    index = (sint8)candidate;
    if (index >= limit) {
        candidate = 0;
        index = 0;
    }
    start = (sint8)current;
    while (index != start) {
        if (r_s16(state + (uint32)index * 2 + 0x56) != -1)
            return index;
        candidate += 1;
        index = (sint8)candidate;
        if (index >= limit) {
            candidate = 0;
            index = 0;
        }
    }
    return -1;
}

sint32 level2p_sub_80076378(uint32 owner)
{
    uint32 state;
    uint32 current;
    uint32 candidate;
    sint32 limit;
    sint32 index;
    sint32 start;

    FUNCTION_MARKER(0x80076378, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    current = r_u8(state + 0x54);
    limit = r_s32(0x8009A664);
    candidate = current + 1;
    index = (sint8)candidate;
    if (index >= limit) {
        candidate = 0;
        index = 0;
    }
    start = (sint8)current;
    while (index != start) {
        if (r_s16(state + (uint32)index * 2 + 0x56) != -1)
            return index;
        candidate += 1;
        index = (sint8)candidate;
        if (index >= limit) {
            candidate = 0;
            index = 0;
        }
    }
    return -1;
}

sint32 level2p_sub_80074E9C(uint32 owner, uint32 state, uint32 descriptor, uint32 first, uint32 second, uint32 third)
{
    sint32 result;
    uint32 source;
    uint32 selector;
    uint32 axis;
    uint32 coefficient;
    uint32 scale;
    uint32 product;
    sint32 shifted;

    FUNCTION_MARKER(0x80074E9C, "LEVEL2P.BIN");
    result = r_s32(descriptor + 0x14);
    if (result >= 0)
        return result;
    selector = r_u32(descriptor + 8);
    switch (selector) {
    case 1: source = first; break;
    case 2: source = second; break;
    case 3: source = third; break;
    case 4: source = r_u32(owner + 0x234); break;
    case 5: source = r_u32(owner + 0x238); break;
    case 6: source = r_u32(owner + 0x23C); break;
    default: source = 0; break;
    }
    if (source == 0)
        return 0;
    axis = r_u32(descriptor + 0xC);
    coefficient = r_u32(state + axis * 4 + 0x4AC);
    product = source * coefficient;
    scale = r_u32(descriptor + 0x10);
    shifted = (sint32)product >> 18;
    product = (uint32)shifted * scale;
    result = (sint32)product >> 10;
    if (result < 0)
        return 0x10000;
    if (result < 0x4000)
        return 0x4000;
    return result;
}

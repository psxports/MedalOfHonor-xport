#include "batch.h"

void sub_80064AE4(uint32 object, uint32 property)
{
    uint32 offset, width = 2, shift = 0, mask = 0xFFFFFFFF, type = 10;
    uint32 slot, value;
    FUNCTION_MARKER(0x80064AE4, "LEVEL.BIN");
    switch (property) {
    case 0: offset = 0x28; break;
    case 1: offset = 0x2A; break;
    case 2: offset = 0x2C; break;
    case 3: offset = 0x2E; break;
    case 4: offset = 0x32; break;
    case 5: offset = 0x34; break;
    case 0xD: offset = 0x54; width = 4; type = 11; break;
    case 0xE: offset = 0x30; width = 1; mask = 1; break;
    case 0xF: offset = 0x30; width = 4; shift = 1; mask = 1; break;
    case 0x10: offset = 0x30; width = 4; shift = 2; mask = 1; break;
    case 0x11: offset = 0x30; width = 4; shift = 3; mask = 1; break;
    case 0x12: offset = 0x36; break;
    case 0x13: offset = 0x58; width = 1; mask = 1; break;
    case 0x14: offset = 0x5E; break;
    case 0x15: offset = 0x59; width = 1; break;
    case 0x17: offset = 0x64; width = 4; type = 11; break;
    case 0x18: offset = 0x5A; width = 1; break;
    case 0x19: offset = 0x5B; width = 1; break;
    case 0x1A: offset = 0x5C; width = 1; break;
    case 0x1B: offset = 0x68; width = 4; type = 11; break;
    case 0x1C: offset = 0x5D; width = 1; break;
    default: return;
    }
    slot = 0x800AD260 + r_u32(0x8009D5A8) * 8;
    w_u32(slot, type);
    if (width == 1)
        value = (r_u8(object + offset) >> shift) & mask;
    else if (width == 2)
        value = (uint32)(sint32)r_s16(object + offset);
    else
        value = (r_u32(object + offset) >> shift) & mask;
    w_u32(slot + 4, value);
}

void sub_80064EC8(uint32 object, uint32 property)
{
    uint32 offset, width = 2, shift = 0, mask = 0xFFFFFFFF, type = 10;
    uint32 slot, value;
    FUNCTION_MARKER(0x80064EC8, "LEVEL.BIN");
    switch (property) {
    case 0: offset = 0x28; break;
    case 1: offset = 0x2A; break;
    case 2: offset = 0x2C; break;
    case 3: offset = 0x2E; break;
    case 4: offset = 0x32; break;
    case 5: offset = 0x34; break;
    case 0xD: offset = 0x54; width = 4; type = 11; break;
    case 0xE: offset = 0x30; width = 1; mask = 1; break;
    case 0xF: offset = 0x30; width = 4; shift = 1; mask = 1; break;
    case 0x10: offset = 0x30; width = 4; shift = 2; mask = 1; break;
    case 0x11: offset = 0x30; width = 4; shift = 3; mask = 1; break;
    case 0x12: offset = 0x36; break;
    case 0x13: offset = 0x58; width = 1; mask = 1; break;
    case 0x14: offset = 0x68; break;
    case 0x15: offset = 0x59; width = 1; break;
    case 0x17: offset = 0x78; width = 4; type = 11; break;
    case 0x18: offset = 0x5F; width = 1; break;
    case 0x19: offset = 0x60; width = 1; break;
    case 0x1A: offset = 0x61; width = 1; break;
    case 0x1B: offset = 0x7C; width = 4; type = 11; break;
    case 0x1C: offset = 0x62; width = 1; break;
    case 0x1D: offset = 0x5A; width = 1; break;
    case 0x1E: offset = 0x63; width = 1; break;
    case 0x1F: offset = 0x5B; width = 1; break;
    case 0x20: offset = 0x64; width = 1; break;
    case 0x21: offset = 0x5C; width = 1; break;
    case 0x22: offset = 0x6A; break;
    case 0x23: offset = 0x65; width = 1; break;
    case 0x24: offset = 0x66; width = 1; break;
    case 0x25: offset = 0x5D; width = 1; break;
    case 0x26: offset = 0x6C; break;
    case 0x27: offset = 0x6E; break;
    case 0x28: offset = 0x5E; width = 1; break;
    case 0x29: offset = 0x70; break;
    default: return;
    }
    slot = 0x800AD260 + r_u32(0x8009D5A8) * 8;
    w_u32(slot, type);
    if (width == 1)
        value = (r_u8(object + offset) >> shift) & mask;
    else if (width == 2)
        value = (uint32)(sint32)r_s16(object + offset);
    else
        value = (r_u32(object + offset) >> shift) & mask;
    w_u32(slot + 4, value);
}

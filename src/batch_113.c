#include "batch.h"
#include "xport_trace.h"

uint32 sub_80074898(uint32 kind)
{
    uint32 owner, data;
    sint32 signed_kind;
    FUNCTION_MARKER(0x80074898, "LEVEL.BIN");
    owner = level_sub_8006B5B8(0, 0xB64, 0xFFFFFFFF, 0, 2, 0, 0, 0);
    if (!owner) return 0;
    w_u32(owner + 8, 0x1644);
    w_u32(owner + 0x36C, 0x8007485C);
    w_u32(owner + 0x370, 0x800747CC);
    w_u32(owner + 0x384, 0x8006A318);
    data = r_u32(owner + 0x388);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    w_u32(data + 0xB48, 0);
    signed_kind = (sint16)kind;
    sub_8006E8D8(data, 0x42, 0x7FFF, 0, 0, 1, 0, 0xFFFFFFCE, 0xFFFFFF9C,
        0xFFFFFFCE, 100, 20, 100, signed_kind, 0, signed_kind, 0, 0x70000, 20,
        0, 0, 0xFFFFF800, 0, 0x18000, 0xF0000, 0, 0, 4, 5, 40);
    sub_80070704(data, 0x360, 0x1C0, 0x1F, 0x1F, 0x370, 0x1FD, 2);
    w_u32(owner + 0x10, r_u32(owner + 0x10) | 0x200);
    return owner;
}

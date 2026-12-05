#include "batch.h"
#include "game_draft_signatures.h"
#include "xport_trace.h"

void sub_80056288(uint32 owner)
{
    uint32 value, handle, parent, checked, pointer;
    FUNCTION_MARKER(0x80056288, "LEVEL.BIN");
    value = r_u32(0x80097FE8) - 1; w_u32(0x80097FE8, value);
    if ((sint32)value < 0) w_u32(0x80097FE8, 0);
    handle = r_u32(owner + 0x30);
    parent = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    handle = r_u32(owner + 0x30);
    checked = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    if (checked)
    {
        
        value = object_handle_equals_refs_native(parent + 0x30, xport_host_ref(&owner), 0);
        if (value) level_sub_8006D84C(parent + 0x30, 0);
    }
    sub_800506B0(owner);
    if (r_u32(owner + 0xC) & 0x20000000)
    {
        pointer = r_u32(owner + 0x1C); value = r_u32(pointer); w_u32(pointer, value | 2);
    }
    pointer = r_u32(owner + 0x100);
    if (pointer) sub_8006B234(pointer, owner, 2);
    sub_800665FC(owner, 0);
    pointer = r_u32(owner + 0x38C);
    if (pointer) sub_80036E44(pointer);
    sub_8008EE60(owner, 2);
    w_u8(0x80099B28, 0);
}

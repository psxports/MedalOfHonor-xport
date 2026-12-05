#include "batch.h"
#include "game_draft_signatures.h"
#include "xport_trace.h"

uint32 sub_80056D08(uint32 owner, uint32 target, uint32 limit)
{
    sint16 difference[3];
    SVECTOR bone;
    uint8 normal[8] = {0}, impact[8];
    uint32 fraction, start[3], end[3], data, model, first, second, third, bone_index, value;
    FUNCTION_MARKER(0x80056D08, "LEVEL.BIN");
    data = r_u32(owner + 0x38C);
    first = r_u32(owner + 0x20C); second = r_u32(target + 0x20C);
    difference[0] = (sint32)(first - second) >> 16;
    first = r_u32(owner + 0x210); second = r_u32(target + 0x210);
    difference[1] = (sint32)(first - second) >> 16;
    first = r_u32(owner + 0x214); second = r_u32(target + 0x214);
    difference[2] = (sint32)(first - second) >> 16;
    bone_index = r_s16(data + 0xAA); model = r_u32(owner + 0x100);
    attachment_point_native(0x8008DABC, owner, model, bone_index, &bone, 0, 0);
    first = (uint32)bone.vx; third = (uint32)bone.vz; start[0] = first << 16;
    second = (uint32)bone.vy; start[2] = third << 16; start[1] = second << 16;
    end[0] = r_u32(target + 0x20C);
    first = r_u32(target + 0x210); second = r_u32(target + 0x2D4); end[1] = first - second;
    end[2] = r_u32(target + 0x214);
    
    value = vector_magnitude_native(xport_host_ref(difference));
    if ((sint32)value >= (sint32)limit) return 0;
    value = level_ray_query_native(xport_host_ref(start), xport_host_ref(end),
        xport_host_ref(normal), xport_host_ref(impact), xport_host_ref(&fraction),
        xport_guest_ref(owner + 0x318), 0);
    return value >> 31;
}

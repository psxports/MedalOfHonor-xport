#include "batch.h"
#include "xport_trace.h"

uint32 sub_80045F14(uint32 owner, uint32 yaw, uint32 pitch, uint32 roll, uint32 offset, uint32 first, uint32 second, uint32 damage, uint32 resource, uint32 object_flags, uint32 extra_flags, uint32 final)
{
    uint32 random, speed, object, data, flags, dx, dy, dz;
    FUNCTION_MARKER(0x80045F14u, "LEVEL.BIN");
    random = random_next();
    speed = ((random * 400u >> 15) + 350u) << 16;
    object = level_sub_8004532C(owner, resource, 0xFFFFFFFFu, speed, yaw, pitch,
        roll, 0x20u, 0x20000u, 15u, 0u, offset, first, second, damage,
        object_flags, extra_flags, final);
    if (!object) return 0u;
    data = r_u32(object + 0x388u);
    w_u32(object + 0x37Cu, 0x80043AD4u);
    w_u16(data + 0x38u, 0u);
    if ((r_u32(owner + 0xCu) & 1u) && (player_progress.active_cheats & 0x20u))
        w_u16(data + 0x38u, 0xA40u);
    level_sub_8004572C(object, 230u, 180u, 70u, 40u, 20u, 10u);
    flags = r_u32(object + 0x10u);
    w_u32(object + 0x10u, flags | 0x24u);
    random = random_next();
    dx = (random & 0x3FFFu) - 0x2000u;
    random = random_next();
    dy = (random & 0x3FFFu) - 0x2000u;
    random = random_next();
    dz = (random & 0x3FFFu) - 0x2000u;
    w_u32(object + 0x228u, r_u32(object + 0x228u) + (dx << 9));
    w_u32(object + 0x22Cu, r_u32(object + 0x22Cu) + (dy << 9));
    w_u32(object + 0x230u, r_u32(object + 0x230u) + (dz << 9));
    return object;
}

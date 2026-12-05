#include "batch.h"
#include "xport_trace.h"

/* original LEVEL2P.BIN 8006DC9C, full 106-word MIPS and Ghidra reviewed */
uint32 level2p_sub_8006DC9C(uint32 object, uint32 group)
{
    uint32 record, count, index, value, velocity, magnitude, limit, acceleration;
    uint32 x, y, z, vx, vy, vz, first, second, third;
    FUNCTION_MARKER(0x8006DC9Cu, "LEVEL2P.BIN");

    record = r_u32(group + 40u);
    count = r_u32(group + 4u);
    w_u32(group, 2u);
    if ((sint32)count <= 0) return 1u;
    index = 0u;
    do {
        if (!(r_u8(record) & 2u)) {
            value = r_u8(record + 2u);
            if (value) w_u8(record + 2u, value - 1u);
            else w_u8(record, 2u);
            value = r_u8(record + 1u);
            if (value) w_u8(record + 1u, value - 1u);
            else {
                velocity = r_u32(record + 20u);
                limit = r_u32(group + 20u);
                magnitude = (sint32)velocity < 0 ? 0u - velocity : velocity;
                if ((sint32)limit < 0) limit = 0u - limit;
                if ((sint32)magnitude < (sint32)limit) {
                    acceleration = r_u32(group + 16u);
                    if (acceleration) w_u32(record + 20u, velocity + acceleration);
                }
                x = r_u32(record + 4u);
                vx = r_u32(record + 16u);
                vy = r_u32(record + 20u);
                vz = r_u32(record + 24u);
                w_u32(record + 4u, x + vx);
                y = r_u32(record + 8u);
                z = r_u32(record + 12u);
                w_u32(record + 12u, z + vz);
                w_u32(record + 8u, y + vy);
                limit = r_u32(group + 12u);
                magnitude = (sint32)vz < 0 ? 0u - vz : vz;
                if ((sint32)limit < (sint32)magnitude)
                    w_u32(record + 24u, (sint32)vz > 0 ? vz - limit : vz + limit);
                else w_u32(record + 24u, 0u);
                vx = r_u32(record + 16u);
                limit = r_u32(group + 12u);
                magnitude = (sint32)vx < 0 ? 0u - vx : vx;
                if ((sint32)limit < (sint32)magnitude)
                    w_u32(record + 16u, (sint32)vx > 0 ? vx - limit : vx + limit);
                else w_u32(record + 16u, 0u);
                value = r_u16(record + 28u);
                first = r_u16(record + 36u);
                second = r_u16(record + 38u);
                third = r_u16(record + 40u);
                w_u16(record + 28u, value + first);
                value = r_u16(record + 30u);
                first = r_u16(record + 32u);
                w_u16(record + 30u, value + second);
                w_u16(record + 32u, first + third);
            }
            w_u32(group, 1u);
        }
        ++index;
        record += 52u;
    } while ((sint32)index < (sint32)r_u32(group + 4u));
    return 1u;
}

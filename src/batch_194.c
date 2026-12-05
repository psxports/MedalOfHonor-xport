#include "batch.h"
#include "xport_trace.h"

/* original LEVEL2P.BIN 8007013C, full 143-word MIPS and Ghidra reviewed */
uint32 level2p_sub_8007013C(uint32 player, uint32 axis, uint32 gated)
{
    uint32 record, modifier, mask, buttons, flags, value, step, limit, current;
    sint32 direction = 0;
    FUNCTION_MARKER(0x8007013Cu, "LEVEL2P.BIN");
    record = 0x800B5E88u + player * 0xD0u + axis * 0x34u;
    modifier = gated ? r_u32(record + 8u) : 0u;
    if (!modifier || sub_8004E288(player, modifier, 0u, r_u32(record + 12u) == 0u)) {
        mask = r_u32(record);
        buttons = r_u32(0x8008FE5Cu + player * 4u);
        if ((buttons & mask) == mask)
            direction = r_u32(record + 0x20u) ? 1 : -1;
        else {
            mask = r_u32(record + 4u);
            if ((buttons & mask) == mask)
                direction = r_u32(record + 0x20u) ? -1 : 1;
        }
    }
    if (!direction) {
        flags = r_u32(record + 0x30u) & 6u;
        if (flags == 2u) w_u32(record + 0x24u, 0u);
        flags = r_u32(record + 0x30u) & 0x18u;
        if (!flags) w_u32(record + 0x2Cu, 0u);
        else if (flags == 8u) {
            step = r_u32(record + 0x28u);
            value = r_u32(record + 0x2Cu) - step * 4u;
            w_u32(record + 0x2Cu, (sint32)value > 0 ? value : 0u);
        }
    } else {
        value = r_u32(record + 0x2Cu);
        step = r_u32(record + 0x28u);
        limit = r_u32(record + 0x1Cu);
        value += step;
        if ((sint32)value > (sint32)limit) value = limit;
        current = r_u32(record + 0x24u);
        if (direction < 0) {
            w_u32(record + 0x2Cu, value);
            current -= value;
            limit = 0u - r_u32(record + 0x1Cu);
            if ((sint32)current <= (sint32)limit) current = limit;
        } else {
            limit = r_u32(record + 0x1Cu);
            w_u32(record + 0x2Cu, value);
            current += value;
            if ((sint32)current > (sint32)limit) current = limit;
        }
        w_u32(record + 0x24u, current);
    }
    return r_u32(record + 0x24u);
}

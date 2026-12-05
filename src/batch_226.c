#include "batch.h"
#include "psx.h"

void sub_8008EE0C(uint32 allocation)
{
    uint32 index, slot = 0x800B7B08;
    FUNCTION_MARKER(0x8008EE0C, "LEVEL.BIN");
    for (index = 0; index < 5; ++index, slot += 0x2814) {
        if (allocation == slot) {
            level_sub_8008EDDC(index);
            return;
        }
    }
}

void sub_8008EE60(uint32 owner, uint32 mode)
{
    uint32 index, slot, maximum, minimum;
    FUNCTION_MARKER(0x8008EE60, "LEVEL.BIN");
    if (!mode) {
        maximum = r_u32(0x800AB8D0);
        minimum = r_u32(0x800AB8CC) - 1;
        w_u32(0x800AB8CC, minimum);
        w_u32(0x800AB8C8, (sint32)minimum < (sint32)maximum ? maximum : minimum);
        sub_8008EE0C(owner);
        return;
    }
    slot = 0x800B7B08;
    for (index = 0; index < 5; ++index, slot += 0x2814) {
        if (owner == slot) {
            w_u32(slot + 0x280C, mode);
            return;
        }
    }
}

static uint32 efa0_bank(uint32 header, uint32 row, uint32 context, uint32 packet, uint32 end, uint32 warm)
{
    uint16 texture[12];
    uint8 color[3];
    uint32 index, type, value;
    sint32 brightness, scale, angle;
    texture[0] = 0;
    texture[3] = r_u16(header + 0x10);
    texture[4] = r_u16(header + 0x12);
    texture[5] = r_u16(header + 0x1C);
    texture[6] = r_u16(header + 0x14);
    texture[7] = r_u16(header + 0x16);
    texture[8] = r_u16(header + 0x18);
    texture[9] = r_u16(header + 0x1A);
    ((uint8 *)texture)[20] = r_u8(header + 0x1E);
    ((uint8 *)texture)[21] = 1;
    ((uint8 *)texture)[22] = 0;
    ((uint8 *)texture)[23] = 0;
    if (!r_u8(header + 1)) return packet;
    index = 0;
    do {
        type = r_u8(row);
        if (type != 6 && r_s16(row + 6) <= 0) {
            brightness = r_s16(row + 0x22);
            color[0] = (uint8)brightness;
            color[1] = (uint8)brightness;
            color[2] = (uint8)brightness;
            if (warm && type == 5) {
                value = (uint8)(brightness - 10);
                color[1] = value > 128 ? 0 : value;
                value = (uint8)(brightness - 15);
                color[2] = value > 128 ? 0 : value;
            }
            texture[1] = r_u16(row + 0xC);
            texture[2] = r_u16(row + 0xE);
            scale = r_s32(header + 4) >> 4;
            angle = r_s16(row + 0xA);
            if (effect_quad_refs_native(0, xport_guest_ref(row + 0x24), scale, angle,
                    xport_host_ref(color), xport_host_ref(texture), context, packet, 4, 0, 0, 1)) {
                packet += 40;
                if (packet > end) return packet;
            }
        }
        ++index;
        row += 60;
    } while (index < r_u8(header + 1));
    return packet;
}

void sub_8008EFA0(uint32 owner, uint32 render_context)
{
    uint32 state, buffer, packet, end, ot, radius, height, x, y, z, axis;
    uint32 flags, header, slot, head, old_packet;
    uint16 vertices[4][3], last_y;
    sint32 depth;
    POLY_FT4 *primitive;
    FUNCTION_MARKER(0x8008EFA0, "LEVEL.BIN");
    state = r_u32(owner + 0x388);
    buffer = r_u32(render_context + 0x221C);
    packet = sub_80053BD4(buffer, &end);
    end -= 40;
    if (packet > end) return;
    if (!r_s16(state))
        packet = efa0_bank(state + 0x44, state + 0x64, render_context, packet, end, 1);
    if (packet <= end && !r_s16(state + 2))
        packet = efa0_bank(state + 0x9C4, state + 0x9E4, render_context, packet, end, 0);
    if (!r_s16(state + 0x20)) goto commit;
    if (packet > end) goto commit;
    radius = r_u16(state + 0x26);
    height = r_u16(state + 0x28);
    ot = r_u32(render_context + 0x2218);
    level_sub_8008D9D8(owner + 0x20C, owner + 0x228, owner + 0x270);
    x = r_u16(state + 0x2C);
    for (axis = 0; axis < 4; ++axis) vertices[axis][0] = x;
    y = r_u16(state + 0x2E);
    vertices[0][1] = y;
    vertices[1][1] = y;
    z = r_u16(state + 0x30);
    vertices[0][2] = (uint16)(z - radius);
    vertices[2][2] = (uint16)(z - radius);
    z = r_u16(state + 0x30);
    vertices[1][2] = (uint16)(z + radius);
    vertices[3][2] = (uint16)(z + radius);
    y = r_u16(state + 0x2E);
    vertices[2][1] = (uint16)(y + height);
    vertices[3][1] = (uint16)(y + height);
    for (axis = 0; axis < 3; ++axis) {
        xport_gte_write_data(axis * 2, vertices[axis][0] | ((uint32)vertices[axis][1] << 16));
        xport_gte_write_data(axis * 2 + 1, vertices[axis][2]);
    }
    xport_gte_execute(0x280030);
    primitive = (POLY_FT4 *)psx_addr(packet, 40);
    SetPolyFT4(primitive);
    w_u8(packet + 0xC, 0xC0);
    w_u8(packet + 0xD, 0xC0);
    w_u8(packet + 0x14, 0xDF);
    w_u8(packet + 0x15, 0xC0);
    w_u8(packet + 0x1C, 0xC0);
    w_u8(packet + 0x1D, 0xDF);
    w_u8(packet + 0x24, 0xDF);
    w_u8(packet + 0x25, 0xDF);
    flags = xport_gte_read_control(31);
    w_u32(0x1F800190, flags);
    if (r_u32(0x1F800190) & 0x7FFD8000) goto commit;
    w_u32(0x1F8001BC, xport_gte_read_data(12));
    w_u32(0x1F8001C0, xport_gte_read_data(13));
    w_u32(0x1F8001C4, xport_gte_read_data(14));
    w_u32(0x1F800198, xport_gte_read_data(19));
    xport_gte_write_data(0, vertices[3][0] | ((uint32)vertices[3][1] << 16));
    xport_gte_write_data(1, vertices[3][2]);
    xport_gte_execute(0x180001);
    w_u16(packet + 0xE, GetClut(0x3F0, 0xF8));
    SetSemiTrans(primitive, 1);
    depth = r_s32(0x1F800198);
    if (depth < 0) goto commit;
    if ((depth >> 4) >= 512) w_u32(0x1F800198, 0x1FD0);
    w_u16(packet + 0x16, 0x4F);
    (void)xport_gte_read_control(31);
    w_u32(0x1F8001C8, xport_gte_read_data(14));
    w_u16(packet + 8, r_u16(0x1F8001BC));
    w_u16(packet + 0xA, r_u16(0x1F8001BE));
    w_u16(packet + 0x10, r_u16(0x1F8001C0));
    w_u16(packet + 0x12, r_u16(0x1F8001C2));
    w_u16(packet + 0x18, r_u16(0x1F8001C4));
    w_u16(packet + 0x1A, r_u16(0x1F8001C6));
    w_u16(packet + 0x20, r_u16(0x1F8001C8));
    last_y = r_u16(0x1F8001CA);
    w_u8(packet + 4, 0x80);
    w_u8(packet + 5, 0x80);
    w_u8(packet + 6, 0x80);
    w_u16(packet + 0x22, last_y);
    if (r_s32(0x1F800198) < 0) w_u32(0x1F800198, 0);
    depth = r_s32(0x1F800198);
    header = r_u32(packet);
    slot = ot + ((uint32)(depth >> 4) << 2);
    head = r_u32(slot);
    w_u32(packet, (header & 0xFF000000) | (head & 0xFFFFFF));
    depth = r_s32(0x1F800198);
    slot = ot + ((uint32)(depth >> 4) << 2);
    head = r_u32(slot);
    old_packet = packet;
    packet += 40;
    w_u32(slot, (head & 0xFF000000) | (old_packet & 0xFFFFFF));
commit:
    sub_80053BF4(packet);
}

#include "batch.h"
#include <string.h>

static void local_motion_refs_native(uint32 owner, XportMemoryRef output_x, XportMemoryRef output_y, XportMemoryRef output_z)
{
    MATRIX matrix;
    VECTOR translation;
    uint32 offset;
    uint32 pool;
    uint32 index;
    uint32 first;
    uint32 second;
    uint32 position;
    uint32 previous;
    uint32 angle;
    uint32 mac[3];
    uint16 x;
    uint16 z;

    memset(&translation, 0, sizeof(translation));
    offset = r_u32(0x80099100);
    pool = 0x80099104 + offset;
    for (index = 0; index < 8; index += 2) {
        first = xport_gte_read_control(index);
        second = xport_gte_read_control(index + 1);
        w_u32(pool + index * 4, first);
        w_u32(pool + (index + 1) * 4, second);
    }
    position = r_u32(owner + 0x20C);
    previous = r_u32(owner + 0x258);
    x = (position - previous) >> 16;
    position = r_u32(owner + 0x214);
    previous = r_u32(owner + 0x260);
    memset(&matrix, 0, sizeof(matrix));
    matrix.m[2][2] = 0x1000;
    matrix.m[1][1] = 0x1000;
    matrix.m[0][0] = 0x1000;
    z = (position - previous) >> 16;
    angle = r_u32(owner + 0x22C);
    w_u32(0x80099100, offset + 0x20);
    RotMatrixY((sint32)(0u - angle) >> 16, &matrix);
    TransMatrix(&matrix, &translation);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    xport_gte_write_data(0, x);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x486012);
    for (index = 0; index < 3; ++index)
        mac[index] = xport_gte_read_data(25 + index);
    if (output_x.kind == XPORT_MEMORY_REF_GUEST)
        w_u32(output_x.guest_address, mac[0] << 16);
    else {
        first = mac[0] << 16;
        memcpy(output_x.host_pointer, &first, sizeof(first));
    }
    if (output_z.kind == XPORT_MEMORY_REF_GUEST)
        w_u32(output_z.guest_address, mac[2] << 16);
    else {
        first = mac[2] << 16;
        memcpy(output_z.host_pointer, &first, sizeof(first));
    }
    position = r_u32(owner + 0x210);
    previous = r_u32(owner + 0x25C);
    if (output_y.kind == XPORT_MEMORY_REF_GUEST)
        w_u32(output_y.guest_address, position - previous);
    else {
        first = position - previous;
        memcpy(output_y.host_pointer, &first, sizeof(first));
    }
    offset = r_u32(0x80099100) - 0x20;
    pool = 0x80099104 + offset;
    second = r_u32(pool + 4);
    w_u32(0x80099100, offset);
    first = r_u32(pool);
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    for (index = 2; index < 8; index += 2) {
        second = r_u32(pool + (index + 1) * 4);
        first = r_u32(pool + index * 4);
        xport_gte_write_control(index, first);
        xport_gte_write_control(index + 1, second);
    }
}

void level2p_sub_80074C50(uint32 owner, uint32 unused, uint32 output_x, uint32 output_y, uint32 output_z)
{
    FUNCTION_MARKER(0x80074C50, "LEVEL2P.BIN");

    local_motion_refs_native(owner, xport_guest_ref(output_x), xport_guest_ref(output_y), xport_guest_ref(output_z));
}

void local_motion_native_outputs(uint32 owner, uint32 unused, uint32 *output_x, uint32 *output_y, uint32 *output_z)
{

    local_motion_refs_native(owner, xport_host_ref(output_x), xport_host_ref(output_y), xport_host_ref(output_z));
}


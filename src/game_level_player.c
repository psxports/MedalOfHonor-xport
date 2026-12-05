#include <string.h>
#include "batch.h"
#include "game_draft_signatures.h"
#include "game_level_signatures.h"
#include "xport_trace.h"
#include "psx.h"
#include <stdlib.h>

void level_sub_80044470(uint32 object)
{
    SVECTOR output;
    uint32 data, timer, value, callback, handle, related, model, first, second;
    uint32 third, fourth, flags, random, speed, channel, x, y, z;
    FUNCTION_MARKER(0x80044470, "LEVEL.BIN");
    data = r_u32(object + 0x388);
    timer = (r_u16(data + 0x3A) - 1) & 0xFFFF;
    w_u16(data + 0x3A, timer);
    if (!timer && r_u32(object + 8)) { level_sub_8006B8F0(object); return; }
    timer = r_u8(data + 0x40);
    if (timer)
    {
        timer = (timer - 1) & 0xFF;
        w_u8(data + 0x40, timer);
        if (!timer) w_u32(object + 0x14, r_u32(data + 0x3C));
    }
    sub_8004CDB0(object);
    if (r_u32(object + 8) == 0x13F3) sub_80044120(object);
    if (r_u16(data + 0x38) & 0x40)
    {
        timer = r_u8(data + 0x41);
        if (timer)
        {
            timer = (timer - 1) & 0xFF;
            w_u8(data + 0x41, timer);
            if (!timer)
            {
                callback = r_u32(data + 0x44);
                if (!callback)
                {
                    if (r_u16(data + 0x38) & 0x100)
                    {
                        w_u16(object + 0x368, 0);
                        w_u16(object + 0x366, 0);
                        w_u16(object + 0x364, 0);
                        sub_800719C0(object, 8, 10, 0x55, 0x10000, 0x1000, 0x40000, 5, 0);
                        random = sub_8001552C();
                        value = (random * 5u >> 15) + 15u;
                        level_sub_80073BA8(object + 0x20C, 5, value, 40, 25, 80, 30,
                            0x3FF, 0x3F, 0x3E0, 0xFF, 1, 0x10000, 0, 0);
                        sub_80042DF8(object);
                    }
                    level_sub_8006B8F0(object);
                    return;
                }
                draft_indirect_call(callback, object);
                if (r_u32(object + 0xC) & 0x80000) return;
            }
        }
    }
    handle = r_u32(object + 0x30);
    related = handle ? r_u32(0x8009D678 + (handle & 0xFFFF) * 4) : 0;
    if (related && r_s8(object + 0x34) >= 0)
    {
        handle = r_u32(object + 0x30);
        related = handle ? r_u32(0x8009D678 + (handle & 0xFFFF) * 4) : 0;
        value = r_s8(object + 0x34);
        model = r_u32(related + 0x100);
        level_attachment_point_native(related, model, value, xport_host_ref(&output), xport_guest_ref(0), xport_guest_ref(0));
        w_u32(object + 0x23C, 0);
        w_u32(object + 0x238, 0);
        w_u32(object + 0x234, 0);
        w_u32(object + 0x220, 0);
        w_u32(object + 0x21C, 0);
        w_u32(object + 0x218, 0);
        w_u32(object + 0x200, 0);
        w_u16(data + 0x38, r_u16(data + 0x38) & 0xFDF6);
        return;
    }
    first = r_u32(data + 0x68); second = r_u32(data + 0x74);
    third = r_u32(data + 0x6C); fourth = r_u32(data + 0x78);
    w_u32(data + 0x68, first + second);
    first = r_u32(data + 0x70);
    w_u32(data + 0x6C, third + fourth);
    second = r_u32(data + 0x7C);
    flags = r_u16(data + 0x38);
    w_u32(data + 0x70, first + second);
    if (flags & 0x400)
    {
        if (r_u32(object + 0x284))
        {
            if (flags & 2)
            {
                random = sub_8001552C();
                level_sub_80041CE8(1, ((random << 1) >> 15) + 7u,
                    object, 0x40000, 0, 0x10000, 0x40AC, 0, 0, 0, 0);
            }
            value = r_u32(object + 0x228);
            if (value) w_u32(object + 0x228, (uint32)((sint32)value >> 1));
            value = r_u32(data + 0x78);
            if (value) w_u32(data + 0x78, (uint32)((sint32)value >> 1));
            w_u32(data + 0x70, 0x4000000);
            speed = r_u32(object + 0x200);
            speed -= (sint32)speed >= 0x190000 ? 0x30000 : 0x10000;
            w_u32(object + 0x200, speed);
            if ((sint32)speed >= 0) goto apply_acceleration;
            w_u32(data + 0x70, 0x4000000);
            w_u32(object + 0x220, 0);
            w_u32(object + 0x218, 0);
            w_u32(object + 0x23C, 0);
            w_u32(object + 0x238, 0);
            w_u32(object + 0x234, 0);
            w_u32(object + 0x200, 0);
            flags = r_u16(data + 0x38);
            channel = r_u32(data + 0x30);
            w_u32(data + 0x7C, 0);
            w_u32(data + 0x78, 0);
            w_u32(data + 0x74, 0);
            w_u32(data + 0x68, 0);
            w_u16(data + 0x38, flags & 0xFBFF);
        }
        else channel = r_u32(data + 0x30);
        if ((sint32)channel > 0)
        {
            level_sub_800425C4(channel);
            w_u32(data + 0x30, 0);
        }
    }
apply_acceleration:
    flags = r_u16(data + 0x38);
    if ((flags & 1) && !(flags & 2))
    {
        first = r_u32(object + 0x21C);
        second = r_u32(data + 0x34);
        w_u32(object + 0x21C, first + second);
    }
    if (((flags & 1) && (flags & 2)) || (r_u16(data + 0x38) & 2))
        w_u16(data + 0x38, r_u16(data + 0x38) & 0xFFFD);
    if (r_u16(data + 0x38) & 0x10)
    {
        first = r_u32(data);
        x = r_u32(object + 0x20C);
        y = r_u32(object + 0x210);
        z = r_u32(object + 0x214);
        sub_8006F7AC(first, x, y, z);
        if (!sub_8006EAC0(r_u32(data))) level_sub_8006B8F0(object);
    }
    w_u32(data + 0x80, r_u32(object + 0x200));
}

void level_sub_80087FA0(uint32 object)
{
    uint32 state, lifetime, random, pitch;
    FUNCTION_MARKER(0x80087FA0, "LEVEL.BIN");
    state = r_u32(object + 0x388);
    lifetime = r_u32(state) - 1; w_u32(state, lifetime);
    if (!lifetime) {
        random = sub_8001552C();
        pitch = r_u32(state + 8);
        level_sub_80041CE8(0, (random & 1) | 0x10, object, 0xCCCC, 0, pitch, 0x199B, 0, 0, 0, 0);
        w_u32(0x8009EC60, r_u32(0x8009EC60) - 1);
        level_sub_8006B8F0(object);
    }
}

void level_sub_8004492C(uint32 object, uint32 render)
{
    uint32 data, ordering, matrix, first, second, third, x, y, z, index, packet, flags, bucket, tag, head;
    FUNCTION_MARKER(0x8004492C, "LEVEL.BIN");
    matrix = render + 0x21E4;
    data = r_u32(object + 0x388);
    ordering = r_u32(render + 0x2218);
    first = r_u32(matrix); second = r_u32(matrix + 4);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    first = r_u32(matrix + 8); second = r_u32(matrix + 12); third = r_u32(matrix + 16);
    xport_gte_write_control(2, first); xport_gte_write_control(3, second); xport_gte_write_control(4, third);
    first = r_u32(matrix + 20); second = r_u32(matrix + 24);
    xport_gte_write_control(5, first);
    third = r_u32(matrix + 28);
    xport_gte_write_control(6, second); xport_gte_write_control(7, third);
    x = r_u16(object + 0x20E);
    index = r_u32(render + 0x221C);
    y = r_u16(object + 0x212);
    z = r_u16(object + 0x216);
    packet = data + index * 20 + 4;
    xport_gte_write_data(0, x | (y << 16));
    /* vz0 discards the original unspecified upper half */
    xport_gte_write_data(1, (uint32)(sint32)(sint16)z);
    xport_gte_execute(0x180001);
    w_u32(0x1F800190, xport_gte_read_control(31));
    if (r_s32(0x1F800190) < 0) return;
    w_u32(packet + 8, xport_gte_read_data(14));
    w_u32(0x1F800198, xport_gte_read_data(19));
    first = r_u32(0x1F800198);
    if ((sint32)first < 0 || ((sint32)first >> 4) >= 512) return;
    flags = r_u16(data + 0x38);
    if (flags & 0x2000)
    {
        x = r_u16(data + 0x86);
        w_u16(data + 0x38, flags & 0xDFFF);
        y = r_u16(data + 0x8A);
        z = r_u16(data + 0x8E);
    }
    else
    {
        x = r_u16(object + 0x25A);
        y = r_u16(object + 0x25E);
        z = r_u16(object + 0x262);
    }
    xport_gte_write_data(0, x | (y << 16));
    xport_gte_write_data(1, (uint32)(sint32)(sint16)z);
    xport_gte_execute(0x180001);
    w_u32(0x1F800190, xport_gte_read_control(31));
    if (r_s32(0x1F800190) < 0) return;
    w_u32(packet + 16, xport_gte_read_data(14));
    first = r_u32(0x1F800198);
    tag = r_u32(packet);
    bucket = ordering + (uint32)((sint32)first >> 4) * 4;
    head = r_u32(bucket);
    w_u32(packet, (tag & 0xFF000000) | (head & 0xFFFFFF));
    bucket = ordering + (uint32)(r_s32(0x1F800198) >> 4) * 4;
    head = r_u32(bucket);
    w_u32(bucket, (head & 0xFF000000) | (packet & 0xFFFFFF));
}

void level_sub_80044B0C(uint32 object, uint32 render)
{
    uint8 saved[32];
    uint32 kind, state, matrix, index;
    FUNCTION_MARKER(0x80044B0Cu, "LEVEL.BIN");
    kind = r_u32(object + 8u);
    state = r_u32(object + 0x388u);
    if (kind == 0x13F1u) sub_80046304(object, render);
    if (r_u16(state + 0x38u) & 0x80u) {
        level_sub_8004492C(object, render);
        return;
    }
    if (r_u32(object + 8u) != 0x13F3u) {
        sub_8006A5B4(object, render);
        return;
    }
    matrix = object + 0x340u;
    for (index = 0u; index < sizeof(saved); ++index)
        saved[index] = r_u8(matrix + index);
    sub_8008D918(object + 0x20Cu, state + 0x68u, object + 0x270u, matrix);
    sub_8006A5B4(object, render);
    if (matrix) {
        for (index = 0u; index < sizeof(saved); ++index)
            w_u8(matrix + index, saved[index]);
    }
}



uint32 level_effect_quad_native(XportMemoryRef position, uint32 scale, uint32 rotation, XportMemoryRef color, uint32 texture, uint32 render, uint32 packet, uint32 rate, uint32 depth_bias, uint32 vertical_scale, uint32 centered)
{
    return effect_quad_refs_native(0, position, scale, rotation, color, xport_guest_ref(texture), render,
        packet, rate, depth_bias, vertical_scale, centered);
}

uint32 level_effect_quad_native_texture(uint32 position, uint32 scale, sint32 angle, const uint8 *color, const uint8 *texture, uint32 render, uint32 packet, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered)
{
    return effect_quad_refs_native(0, xport_guest_ref(position), scale, angle, xport_host_ref((void *)color),
        xport_host_ref((void *)texture), render, packet, period, depth_bias, vertical_scale, centered);
}

uint32 level_sub_8006E058(uint32 position, uint32 scale, uint32 rotation, uint32 color, uint32 texture, uint32 render, uint32 packet, uint32 rate, uint32 depth_bias, uint32 vertical_scale, uint32 centered)
{
    FUNCTION_MARKER(0x8006E058, "LEVEL.BIN");
    return level_effect_quad_native(xport_guest_ref(position), scale, rotation, xport_guest_ref(color), texture, render, packet, rate, depth_bias, vertical_scale, centered);
}

uint32 sub_8004CD90(uint32 object, uint32 other, uint32 direction, uint32 distance_out)
{
    FUNCTION_MARKER(0x8004CD90u, "LEVEL.BIN");
    return sub_8004CBC8(object + 0x258u, other, direction, distance_out);
}

uint32 level_sub_80088040(uint32 owner, uint32 position, uint32 kind)
{
    uint32 object, state, random, count, coordinate;
    FUNCTION_MARKER(0x80088040, "LEVEL.BIN");
    if (r_u32(0x8009EC60) >= 5) return 0;
    object = level_sub_8006B5B8(1, 12, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!object) return 0;
    w_u32(object + 8, 0x66); w_u32(object + 12, 0x7020000); w_u32(object + 16, 0x213);
    w_u32(object + 0x36C, 0x80087FA0);
    w_u32(object + 0x374, 0); w_u32(object + 0x370, 0);
    w_u32(object + 0x378, 0); w_u32(object + 0x37C, 0);
    w_u32(object + 0x384, 0x8006A318); w_u32(object + 20, 0);
    w_u32(object + 0x20C, r_u32(position));
    w_u32(object + 0x210, r_u32(position + 4));
    coordinate = r_u32(position + 8);
    state = r_u32(object + 0x388);
    w_u32(object + 0x214, coordinate);
    random = sub_8001552C();
    w_u32(state, (random & 15) + 8);
    level_sub_8006D84C(state + 4, owner);
    count = r_u32(0x8009EC60);
    w_u32(state + 8, kind); w_u32(0x8009EC60, count + 1);
    level_sub_8006B834(object);
    return object;
}

void level_sub_8006DCA0(uint32 effect)
{
    FUNCTION_MARKER(0x8006DCA0, "LEVEL.BIN");
    w_u16(effect + 2, 1);
}

void sub_8004D8DC(uint32 controller, uint32 small_motor, uint32 strength, uint32 duration, uint32 shift)
{
    uint32 mode;
    FUNCTION_MARKER(0x8004D8DCu, "LEVEL.BIN");
    mode = r_u8(0x80093A04u);
    if (mode == 1u) strength = (uint32)((sint32)strength >> 1);
    else if (mode == 2u) strength -= (uint32)((sint32)strength >> 2);
    else if (mode != 3u) return;
    w_u8(0x80093BE8u + controller * 2u, small_motor);
    w_u8(0x80093BE9u + controller * 2u, strength);
    w_u32(0x80093BFCu + controller * 4u, duration);
    w_u32(0x80093BF4u + controller * 4u, (1u << (shift & 31u)) - 1u);
}

void level_sub_8004572C(uint32 object, uint32 red, uint32 green, uint32 blue, uint32 end_red, uint32 end_green, uint32 end_blue)
{
    uint32 data, first, second, third;
    LINE_G2 *line;
    FUNCTION_MARKER(0x8004572C, "LEVEL.BIN");
    data = r_u32(object + 0x388);
    w_u16(data + 0x38, r_u16(data + 0x38) | 0xA0);
    line = psx_addr(data + 4, sizeof(LINE_G2));
    setLineG2(line);
    line = psx_addr(data + 0x18, sizeof(LINE_G2));
    setLineG2(line);
    w_u8(data + 8, red); w_u8(data + 9, green); w_u8(data + 10, blue);
    w_u8(data + 0x1C, red); w_u8(data + 0x1D, green); w_u8(data + 0x1E, blue);
    w_u8(data + 0x10, end_red); w_u8(data + 0x11, end_green); w_u8(data + 0x12, end_blue);
    w_u8(data + 0x24, end_red); w_u8(data + 0x25, end_green); w_u8(data + 0x26, end_blue);
    first = r_u32(object + 0x20C); second = r_u32(object + 0x210); third = r_u32(object + 0x214);
    w_u32(object + 0x258, first); w_u32(object + 0x25C, second); w_u32(object + 0x260, third);
}

void level_sub_8006B854(uint32 object)
{
    uint32 cursor;
    FUNCTION_MARKER(0x8006B854u, "LEVEL.BIN");
    cursor = r_u32(0x8009D64Cu);
    while (r_u32(cursor + 4u)) cursor = r_u32(cursor + 4u);
    w_u32(object + 4u, 0u);
    w_u32(cursor + 4u, object);
}

void sub_8004CDB0(uint32 object)
{
    uint32 index, record, axis, radius, value, bound;
    FUNCTION_MARKER(0x8004CDB0u, "LEVEL.BIN");
    w_u16(object + 0x308u, 0x7FFFu); w_u16(object + 0x30Au, 0x7FFFu); w_u16(object + 0x30Cu, 0x7FFFu);
    w_u16(object + 0x30Eu, 0x8001u); w_u16(object + 0x310u, 0x8001u); w_u16(object + 0x312u, 0x8001u);
    for (index = 0u; index < r_u16(object + 0x36u); ++index) {
        record = r_u32(object + 0x304u) + index * 0x48u;
        for (axis = 0u; axis < 3u; ++axis) {
            radius = (uint32)(sint32)(sint16)r_u16(record + 0x34u);
            value = r_u32(record + 0x20u + axis * 4u);
            bound = (uint32)(sint32)(sint16)r_u16(object + 0x308u + axis * 2u);
            value -= radius;
            if ((sint32)bound < (sint32)value) value = bound;
            w_u16(object + 0x308u + axis * 2u, value);
        }
        for (axis = 0u; axis < 3u; ++axis) {
            radius = (uint32)(sint32)(sint16)r_u16(record + 0x34u);
            value = r_u32(record + 0x20u + axis * 4u);
            bound = (uint32)(sint32)(sint16)r_u16(object + 0x30Eu + axis * 2u);
            value += radius;
            if ((sint32)bound >= (sint32)value) value = bound;
            w_u16(object + 0x30Eu + axis * 2u, value);
        }
    }
}

sint32 level_sub_8006D6A0(uint32 origin, uint32 target)
{
    uint32 x, z, first, second, smaller;
    FUNCTION_MARKER(0x8006D6A0, "LEVEL.BIN");
    x = r_u32(target); first = r_u32(origin);
    z = r_u32(target + 8);
    x -= first;
    second = r_u32(origin + 8);
    if ((sint32)x < 0) x = 0u - x;
    z -= second;
    if ((sint32)z < 0) z = 0u - z;
    smaller = (sint32)z < (sint32)x ? z : x;
    return (sint32)(x + z - (uint32)((sint32)smaller >> 1));
}

void level_sub_80044D18(uint32 origin, uint32 target, uint32 angles, sint32 height)
{
    FUNCTION_MARKER(0x80044D18, "LEVEL.BIN");
    aim_angles_refs_native(xport_guest_ref(origin), xport_guest_ref(target), xport_guest_ref(angles), height);
}

void aim_angles_refs_native(XportMemoryRef origin, XportMemoryRef target, XportMemoryRef angles, sint32 height)
{
    uint32 first, second, third, sum, encoded_angle;
    sint32 x, z, y, angle, length;
    if (target.kind == XPORT_MEMORY_REF_GUEST) first = r_u32(target.guest_address + 8);
    else memcpy(&first, (const uint8 *)target.host_pointer + 8, sizeof(first));
    if (origin.kind == XPORT_MEMORY_REF_GUEST) second = r_u32(origin.guest_address + 8);
    else memcpy(&second, (const uint8 *)origin.host_pointer + 8, sizeof(second));
    z = (sint32)(first - second) >> 16;
    if (target.kind == XPORT_MEMORY_REF_GUEST) first = r_u32(target.guest_address);
    else memcpy(&first, (const uint8 *)target.host_pointer, sizeof(first));
    if (origin.kind == XPORT_MEMORY_REF_GUEST) second = r_u32(origin.guest_address);
    else memcpy(&second, (const uint8 *)origin.host_pointer, sizeof(second));
    x = (sint32)(first - second) >> 16;
    angle = ratan2(x, z);
    encoded_angle = (uint32)angle << 16;
    if (angles.kind == XPORT_MEMORY_REF_GUEST) w_u32(angles.guest_address + 4, encoded_angle);
    else memcpy((uint8 *)angles.host_pointer + 4, &encoded_angle, sizeof(encoded_angle));
    if (target.kind == XPORT_MEMORY_REF_GUEST) first = r_u32(target.guest_address);
    else memcpy(&first, (const uint8 *)target.host_pointer, sizeof(first));
    if (origin.kind == XPORT_MEMORY_REF_GUEST) second = r_u32(origin.guest_address);
    else memcpy(&second, (const uint8 *)origin.host_pointer, sizeof(second));
    x = (sint32)(first - second) >> 16;
    xport_gte_write_data(9, (uint32)x);
    xport_gte_write_data(10, (uint32)x);
    xport_gte_write_data(11, (uint32)z);
    xport_gte_execute(0xA00428);
    if (target.kind == XPORT_MEMORY_REF_GUEST) first = r_u32(target.guest_address + 4);
    else memcpy(&first, (const uint8 *)target.host_pointer + 4, sizeof(first));
    if (origin.kind == XPORT_MEMORY_REF_GUEST) second = r_u32(origin.guest_address + 4);
    else memcpy(&second, (const uint8 *)origin.host_pointer + 4, sizeof(second));
    y = (sint32)(first - second - (uint32)(height >> 1)) >> 16;
    first = xport_gte_read_data(25);
    (void)xport_gte_read_data(26);
    third = xport_gte_read_data(27);
    sum = first + third;
    /* retain the original sqrt call's lzcs side effect */
    xport_gte_write_data(30, sum);
    length = SquareRoot0((sint32)sum);
    angle = ratan2(y, length);
    encoded_angle = 0 - ((uint32)angle << 16);
    if (angles.kind == XPORT_MEMORY_REF_GUEST) w_u32(angles.guest_address, encoded_angle);
    else memcpy(angles.host_pointer, &encoded_angle, sizeof(encoded_angle));
}

void level_sub_80045084(uint32 owner, uint32 object)
{
    uint32 data, moving_data, target, first, second, third, timer;
    sint32 distance, speed;
    FUNCTION_MARKER(0x80045084, "LEVEL.BIN");
    data = r_u32(owner + 0x388);
    moving_data = r_u32(object + 0x388);
    target = data + 0x1A4;
    first = r_u32(data + 0x198); second = r_u32(data + 0x19C); third = r_u32(data + 0x1A0);
    w_u32(object + 0x20C, first); w_u32(object + 0x210, second); w_u32(object + 0x214, third);
    level_sub_80044D18(object + 0x20C, target, object + 0x228, 0);
    distance = level_sub_8006D6A0(object + 0x20C, target);
    speed = r_s32(object + 0x200);
    if (!speed)
    {
        draft_fail_fast("original motion division BREAK 0x1c00", 0x800450FC);
        return;
    }
    if (speed == -1 && distance == (sint32)0x80000000u)
    {
        draft_fail_fast("original motion division BREAK 0x1800", 0x80045114);
        return;
    }
    timer = (uint32)(distance / speed) + 1;
    w_u8(moving_data + 0x40, timer);
    first = r_u32(object + 0x14);
    w_u32(moving_data + 0x3C, first);
    w_u32(object + 0x14, r_u32(object + 0x14) & 0xF7FFFDFFu);
}

void level_sub_800451B0(uint32 owner, uint32 object, uint32 first_bone, uint32 second_bone,
    uint32 explicit_point, uint32 model, uint32 first_offset, uint32 second_offset, uint32 alternate)
{
    FUNCTION_MARKER(0x800451B0, "LEVEL.BIN");
    projectile_aim_point_refs_native(owner, object, first_bone, second_bone, xport_guest_ref(explicit_point),
        model, first_offset, second_offset, alternate);
}

void projectile_aim_point_refs_native(uint32 owner, uint32 object, uint32 first_bone, uint32 second_bone,
    XportMemoryRef explicit_point, uint32 model, uint32 first_offset, uint32 second_offset, uint32 alternate)
{
    uint32 anchor, resource, special;
    SVECTOR first_point, second_point;
    if (alternate) {
        level_sub_80045084(owner, object);
        return;
    }
    if ((r_u32(owner + 0xC) & 1) && (r_u32(r_u32(owner + 0x388)) & 0x100)) {
        anchor = r_u32(0x8009D638);
        sub_80045160(anchor, object + 0x20C);
        sub_80045184(anchor, object + 0x20C, object + 0x228);
        return;
    }
    resource = r_u32(object + 8);
    special = resource == 0x13F3 || (resource == 0x13F1 && (r_u32(owner + 0xC) & 1));
    attachment_anchor_refs_native(owner, xport_guest_ref(object + 0x20C), first_bone, second_bone, model,
        xport_guest_ref(first_offset), xport_guest_ref(second_offset), xport_host_ref(&first_point), xport_host_ref(&second_point));
    if (special) sub_80044EF0(owner, object + 0x228);
    else point_pair_aim_native(object + 0x20C, object + 0x228, explicit_point, xport_host_ref(&first_point), xport_host_ref(&second_point));
}

uint32 level_sub_8004532C(uint32 owner, uint32 resource, uint32 model, uint32 speed, uint32 yaw, uint32 pitch, uint32 roll, uint32 unused, uint32 flags, uint32 effect, uint32 state_size, uint32 offset, uint32 first, uint32 second, uint32 damage, uint32 object_flags, uint32 extra_flags, uint32 final)
{
    FUNCTION_MARKER(0x8004532Cu, "LEVEL.BIN");
    return projectile_create_point_refs_native(owner, resource, model, speed, yaw, pitch, xport_guest_ref(roll),
        unused, flags, effect, state_size, offset, first, second, damage, object_flags, extra_flags, final);
}

uint32 projectile_create_point_refs_native(uint32 owner, uint32 resource, uint32 model, uint32 speed, uint32 yaw, uint32 pitch, XportMemoryRef point, uint32 unused, uint32 flags, uint32 effect, uint32 state_size, uint32 offset, uint32 first, uint32 second, uint32 damage, uint32 object_flags, uint32 extra_flags, uint32 final)
{
    uint32 object, state, value, inherited, index, axis, position[3];
    sint16 rotation[3];
    sint32 source_index, object_x, owner_x, object_z, owner_z, dx, dz, distance, product;

    object = level_sub_8006B5B8(model != 0xFFFFFFFFu, state_size + 0x90u, model,
        model != 0xFFFFFFFFu ? 0x147u : 0u, 2u, 0u, 0u, 0u);
    if (!object) return 0u;
    w_u32(object + 0x36Cu, 0x80044470u);
    w_u32(object + 0x370u, 0x80044B0Cu);
    w_u32(object + 0x374u, 0x80043E38u);
    w_u32(object + 0x378u, 0x80043284u);
    w_u32(object + 0x384u, 0x80044BE4u);
    w_u32(object + 8u, resource);
    value = r_u32(object + 0x10u);
    w_u32(object + 0xCu, object_flags | 0x108u);
    w_u32(object + 0x14u, final);
    w_u32(object + 0x10u, value | 0x200u | extra_flags);
    if ((r_u32(owner + 0xCu) & 1u) && (r_u32(r_u32(owner + 0x388u)) & 0x20000000u))
        flags <<= 2;
    inherited = r_u32(owner + 0xCu);
    value = r_u32(object + 0xCu);
    w_u32(object + 0xF8u, flags);
    w_u32(object + 0xCu, value | (inherited & 4u));
    level_sub_8006D84C(object + 0x30u, 0u);
    state = r_u32(object + 0x388u);
    w_u8(object + 0x34u, 0xFFu);
    w_u16(state + 0x38u, 0u);
    level_sub_8006D84C(state + 0x54u, owner);
    w_u16(state + 0x3Au, effect);
    w_u32(state + 0x2Cu, 0u);
    w_u32(state + 0x30u, 0u);
    w_u8(state + 0x42u, 0u);
    w_u32(state + 0x34u, 0x10000u);
    w_u32(object + 0x218u, 0u);
    w_u32(object + 0x21Cu, 0u);
    w_u32(object + 0x220u, 0u);
    w_u32(object + 0x200u, speed);
    projectile_aim_point_refs_native(owner, object, yaw, pitch, point, offset, first, second, damage);
    w_u32(object + 0x284u, 0u);
    level_sub_8006D84C(state + 0x58u, 0u);
    w_u32(state + 0x44u, 0u);
    sub_8006A76C(object);
    for (axis = 0u; axis < 3u; ++axis) position[axis] = r_u32(object + 0x20Cu + axis * 4u);
    for (axis = 0u; axis < 3u; ++axis) w_u32(object + 0x258u + axis * 4u, position[axis]);
    if (r_u32(owner + 0xCu) & 1u) {
        source_index = r_s8(r_u32(owner + 0x388u) + 0x54u);
        index = r_u8(0x8009E878u + source_index);
        if (r_u16(0x8009366Au + index * 0x44u) & 2u) {
            rotation[0] = (sint16)r_u16(object + 0x344u);
            rotation[1] = (sint16)r_u16(object + 0x34Au);
            rotation[2] = (sint16)r_u16(object + 0x350u);
            object_x = r_s16(object + 0x20Eu);
            owner_x = r_s16(owner + 0x20Eu);
            dx = (sint16)(object_x - owner_x);
            object_z = r_s16(object + 0x216u);
            owner_z = r_s16(owner + 0x216u);
            dz = (sint16)(object_z - owner_z);
            if (dx < 0) dx = -dx;
            if (dz < 0) dz = -dz;
            distance = dx >= dz ? dx + (dz >> 2) : dz + (dx >> 2);
            distance -= distance >> 2;
            for (axis = 0u; axis < 3u; ++axis) {
                product = -rotation[axis] * distance;
                value = r_u32(object + 0x20Cu + axis * 4u);
                w_u32(object + 0x20Cu + axis * 4u, value + ((uint32)(product >> 12) << 16));
            }
        }
    }
    if (model == 0u || model == 0xFFFFFFFFu) {
        w_u32(r_u32(object + 0x304u) + 0x3Cu, 0u);
        w_u32(r_u32(object + 0x304u) + 0x84u, 0u);
    }
    sub_8004CDB0(object);
    level_sub_8006B854(object);
    for (axis = 0u; axis < 3u; ++axis) position[axis] = r_u32(object + 0x20Cu + axis * 4u);
    for (axis = 0u; axis < 3u; ++axis) w_u32(state + 0x84u + axis * 4u, position[axis]);
    return object;
}

uint32 sub_80058420(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, pitch, range, volume, parameter, bank, mode, special;
    uint32 quarter, left, right, gain;
    sint32 sound, voice;
    FUNCTION_MARKER(0x80058420, "LEVEL.BIN");
    value = r_u8(command); sound = (sint32)sub_8005D148(1, flags, value, owner);
    value = r_u32(command + 4); pitch = sub_8005D148(2, flags, value, owner);
    value = r_u32(command + 8); range = sub_8005D148(3, flags, value, owner);
    value = r_u32(command + 0xC); volume = sub_8005D148(4, flags, value, owner);
    value = r_u32(command + 0x10); parameter = sub_8005D148(5, flags, value, owner);
    value = r_u32(command + 0x14); bank = sub_8005D148(6, flags, value, owner);
    if (r_u32(0x80099EB0) || sound < 0) return command + 0x18;
    mode = r_u8(command + 1); special = (mode & 0x20) != 0;
    if (!(mode & 3)) {
        if (bank == 0xFFFFFFFF) {
            value = r_u32(owner + 0x100); value = r_u32(value + 8);
            bank = value ? r_u16(value + 0xC8) : 0;
        }
        voice = level_sub_80041CE8((uint32)(sint32)(sint16)bank, sound, owner, volume, parameter, pitch, range, 0, special, 0, 0);
        w_u32(owner + 0xFC, voice);
        return command + 0x18;
    }
    voice = level_sub_80041CE8(0, sound, owner, volume, parameter, pitch, range, 0, special, 0, 0);
    if (voice < 0) return command + 0x18;
    mode = r_u8(command + 1); quarter = (uint32)((sint32)volume >> 2);
    if (mode & 2) {
        left = 0;
        if (quarter) { value = sub_8001552C(); left = (value * quarter) >> 15; }
        right = 0;
        if (quarter) { value = sub_8001552C(); right = (value * quarter) >> 15; }
    } else { left = quarter; right = quarter; }
    gain = r_u8(0x800939FE);
    if (!gain) { left = 0; right = 0; }
    else if (gain == 1) {
        left = (uint32)((sint32)(sint16)left >> 1);
        right = (uint32)((sint32)(sint16)right >> 1);
    } else if (gain == 3) { left <<= 1; right <<= 1; }
    if ((sint16)left > 0x3FFF) left = 0x3FFF;
    if ((sint16)right > 0x3FFF) right = 0x3FFF;
    /* original SDK masks bit fifteen after the caller's signed clamps */
    SpuSetVoiceVolume(voice, (sint16)(left & 0x7FFF), (sint16)(right & 0x7FFF));
    return command + 0x18;
}

uint32 level_sub_8003FFA4(uint32 object)
{
    uint32 data, flags, mask, angle;
    sint32 first, second, y, x;
    FUNCTION_MARKER(0x8003FFA4u, "LEVEL.BIN");
    data = r_u32(object + 0x38Cu);
    flags = r_u32(data + 8u);
    if ((flags & 0x18u) == 0x18u) {
        first = r_s32(data + 0x10Cu);
        second = r_s32(data + 0x11Cu);
        flags &= second < first ? 0xFFFFFFF7u : 0xFFFFFFEFu;
    }
    if (flags & 4u) {
        w_u32(object + 0x238u, 0u);
        if (flags & 0x10u) {
            if (!(flags & 2u)) {
                y = r_s16(data + 0xF4u);
                x = r_s16(data + 0xF8u);
                angle = (uint32)ratan2(y, x);
                w_u32(object + 0x22Cu, (angle + 0x400u) << 16);
            }
            flags = r_u32(data + 8u);
            mask = 0xFFFFFFFEu;
        } else if (flags & 8u) {
            if (!(flags & 1u)) {
                y = r_s16(data + 0xF4u);
                x = r_s16(data + 0xF8u);
                angle = (uint32)ratan2(y, x);
                w_u32(object + 0x22Cu, (angle - 0x400u) << 16);
            }
            flags = r_u32(data + 8u);
            mask = 0xFFFFFFFDu;
        } else {
            y = r_s16(data + 0xF4u);
            x = r_s16(data + 0xF8u);
            angle = (uint32)ratan2(y, x);
            first = r_s32(data + 0x100u);
            if (first > 0) {
                angle -= 0x400u;
                mask = 0xFFFFFFFDu;
            } else {
                angle += 0x400u;
                mask = 0xFFFFFFFEu;
            }
            flags = r_u32(data + 8u);
            w_u32(data + 8u, flags & mask);
            w_u32(object + 0x22Cu, angle << 16);
            return 0u;
        }
    } else if (flags & 8u) {
        if (!(flags & 1u)) {
            y = r_s16(data + 0x104u);
            x = r_s16(data + 0x108u);
            angle = (uint32)ratan2(y, x);
            w_u32(object + 0x22Cu, (angle - 0x400u) << 16);
        }
        flags = r_u32(data + 8u);
        mask = 0xFFFFFFFDu;
    } else if (flags & 0x10u) {
        if (!(flags & 2u)) {
            y = r_s16(data + 0x114u);
            x = r_s16(data + 0x118u);
            angle = (uint32)ratan2(y, x);
            w_u32(object + 0x22Cu, (angle + 0x400u) << 16);
        }
        flags = r_u32(data + 8u);
        mask = 0xFFFFFFFEu;
    } else {
        return 1u;
    }
    w_u32(data + 8u, flags & mask);
    return 0u;
}

uint32 sub_80056250(uint32 owner, uint32 flags)
{
    uint32 value;
    FUNCTION_MARKER(0x80056250, "LEVEL.BIN");
    if (flags & 1)
    {
        value = r_u32(owner + 0x38);
        w_u32(owner + 0x200, 0);
        w_u32(owner + 0x38, value | 2);
    }
    else
    {
        value = r_u32(owner + 0x3C); w_u32(owner + 0x3C, value | 2);
    }
    return 0;
}

static void attached_vertices(uint32 vertices, uint32 packed)
{
    uint32 first = vertices + (packed & 0x3FFu) * 8u;
    uint32 second = vertices + ((packed >> 7) & 0x1FF8u);
    uint32 third = vertices + ((packed >> 17) & 0x1FF8u);
    xport_gte_write_data(0u, r_u32(first)); xport_gte_write_data(1u, r_u32(first + 4u));
    xport_gte_write_data(2u, r_u32(second)); xport_gte_write_data(3u, r_u32(second + 4u));
    xport_gte_write_data(4u, r_u32(third)); xport_gte_write_data(5u, r_u32(third + 4u));
}

static void attached_scale_color(uint32 packet, uint32 factor, uint32 model)
{
    uint32 products[9], blend;
    products[0] = (uint32)r_u8(packet + 4) * factor;
    products[1] = (uint32)r_u8(packet + 5) * factor;
    products[2] = (uint32)r_u8(packet + 6) * factor;
    products[3] = (uint32)r_u8(packet + 16) * factor;
    products[4] = (uint32)r_u8(packet + 17) * factor;
    products[5] = (uint32)r_u8(packet + 18) * factor;
    products[6] = (uint32)r_u8(packet + 28) * factor;
    products[7] = (uint32)r_u8(packet + 29) * factor;
    w_u8(packet + 4, (uint8)(products[0] >> 7));
    w_u8(packet + 5, (uint8)(products[1] >> 7));
    products[8] = (uint32)r_u8(packet + 30) * factor;
    w_u8(packet + 16, (uint8)(products[3] >> 7));
    w_u8(packet + 17, (uint8)(products[4] >> 7));
    w_u8(packet + 18, (uint8)(products[5] >> 7));
    w_u8(packet + 28, (uint8)(products[6] >> 7));
    w_u8(packet + 6, (uint8)(products[2] >> 7));
    w_u8(packet + 29, (uint8)(products[7] >> 7));
    blend = r_u16(packet + 26);
    w_u8(packet + 30, (uint8)(products[8] >> 7));
    w_u16(packet + 26, (uint16)((blend & 0xFF9F) | ((r_u16(model + 0x68) & 3) << 5)));
}

static void attached_link(uint32 packet)
{
    uint32 bucket, ordering, packet_word, table_word;
    bucket = r_u32(0x1F800198);
    ordering = r_u32(0x1F8001D0);
    ordering += bucket * 4;
    packet_word = r_u32(packet);
    table_word = r_u32(ordering);
    w_u32(packet, (packet_word & 0xFF000000) | (table_word & 0xFFFFFF));
    bucket = r_u32(0x1F800198);
    ordering = r_u32(0x1F8001D0);
    ordering += bucket * 4;
    table_word = r_u32(ordering);
    w_u32(ordering, (table_word & 0xFF000000) | (packet & 0xFFFFFF));
}

uint32 sub_80081CDC(uint32 model, uint32 ordering, uint32 index, uint32 pass, sint32 *depth)
{
    uint32 vertices, colors, linked, handle, factor, code, packet, limit, scene, list, cursor, current;
    uint32 flags, xy1, xy2, xy3, packed, color1, color2, color3, slot, value, mask, color_index, iteration;
    uint32 count, emitted = 0;
    sint32 fog, minimum, projected, shift, bucket;
    FUNCTION_MARKER(0x80081CDC, "LEVEL.BIN");
    scene = r_u32(0x8009CC64);
    vertices = r_u32(model + 0x2C);
    fog = r_s16(scene + 0xCC);
    linked = r_u32(model + 0x58);
    colors = r_u32(model + 0x48);
    if (!linked)
    {
        handle = r_u32(model + 0x54);
        linked = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
        linked = r_u32(linked + 0x100);
    }
    minimum = (sint16)r_u16(linked + 0xA8);
    code = r_u32(model + 0x68) ? 0x36 : 0x34;
    factor = r_u32(model + 0x6C);
    packet = sub_80053BD4(index, &limit);
    limit -= 40;
    value = r_u32(0x8009CC64);
    flags = r_u32(value + 0xD8);
    w_u32(0x1F8001B0, value + 0xDC);
    w_u32(0x1F8001C0, 0);
    w_u32(0x1F8001C8, 0xFFFFFF);
    w_u32(0x1F8001D0, ordering);
    w_u32(0x1F8001AC, flags != 0);
    list = r_u32(model + (pass ? 0x28 : 0x20));
    count = r_u32(list);
    cursor = list + 4;
    attached_vertices(vertices, r_u32(cursor + 12));
    for (;;)
    {
        if ((sint32)count < 1 || packet >= limit) break;
        xport_gte_execute(0x280030);
        w_u8(packet + 3, 9);
        current = cursor;
        value = r_u32(current);
        packed = r_u32(current + 4);
        flags = r_u32(current + 8);
        cursor += 16;
        count--;
        w_u32(packet + 12, value);
        w_u32(packet + 24, packed);
        w_u32(packet + 36, flags);
        w_u32(0x1F800190, xport_gte_read_flag());
        xport_gte_execute(0x1400006);
        if ((sint32)count > 0) attached_vertices(vertices, r_u32(cursor + 12));
        if ((r_u32(0x1F800190) & 0x80020000) == 0x80000000) continue;
        if ((sint32)xport_gte_read_data(24) <= 0) continue;
        value = r_u16(linked + 0xAA) & 0x7FFF;
        xy1 = xport_gte_read_data(12);
        xy2 = xport_gte_read_data(13);
        xy3 = xport_gte_read_data(14);
        xport_gte_execute(0x158002D);
        projected = (sint32)(xport_gte_read_data(7) << 2);
        if (projected < minimum) projected = minimum;
        shift = (sint32)(value - (uint32)minimum) >> 9;
        bucket = (sint32)((uint32)projected - (uint32)minimum) >> ((uint32)shift & 31);
        flags = r_u32(0x1F8001C0);
        w_u32(0x1F800198, (uint32)bucket);
        if (!flags)
        {
            packed = r_u32(current + 12);
            color1 = r_u32(colors + ((packed & 0x3FF) << 2));
            color2 = r_u32(colors + ((packed >> 8) & 0xFFC));
            color3 = r_u32(colors + ((packed >> 18) & 0xFFC));
            w_u32(0x1F8001B4, color1);
            w_u32(0x1F8001B8, color2);
            w_u32(0x1F8001BC, color3);
        }
        else
        {
            value = r_u32(0x1F8001C8);
            w_u32(0x1F8001B4, value);
            w_u32(0x1F8001B8, value);
            w_u32(0x1F8001BC, value);
        }
        bucket = (sint32)(r_u32(0x1F800198) - 15);
        w_u32(0x1F800198, (uint32)bucket);
        if (bucket <= 0) w_u32(0x1F800198, 1);
        if (r_s32(0x1F800198) >= 512) w_u32(0x1F800198, 511);
        if (!pass && r_u32(0x1F8001AC))
        {
            mask = r_u32(0x1F8001C8);
            for (iteration = 0; iteration < 3; iteration++)
            {
                slot = 0x1F8001B4 + iteration * 4;
                value = r_u32(slot);
                color_index = value & mask;
                if (color_index < 40)
                {
                    packed = r_u32(r_u32(0x1F8001B0) + color_index * 20 + 12);
                    w_u32(slot, (value & 0xFF000000) | (packed & mask));
                }
            }
            if (!fog)
            {
                w_u32(packet + 4, r_u32(0x1F8001B4));
                w_u32(packet + 16, r_u32(0x1F8001B8));
                value = r_u32(0x1F8001BC);
                w_u8(packet + 7, (uint8)code);
                w_u32(packet + 28, value);
            }
        }
        /* without fog or remapping the packet retains its previous colors and code */
        if (fog)
        {
            xport_gte_write_data(20, r_u32(0x1F8001B4));
            xport_gte_write_data(21, r_u32(0x1F8001B8));
            value = r_u32(0x1F8001BC);
            xport_gte_write_data(22, value);
            xport_gte_write_data(6, r_u32(0x1F8001BC));
            xport_gte_execute(0xF8002A);
            w_u32(packet + 4, xport_gte_read_data(20));
            w_u32(packet + 16, xport_gte_read_data(21));
            w_u32(packet + 28, xport_gte_read_data(22));
            w_u8(packet + 7, (uint8)code);
            if (factor != 128) attached_scale_color(packet, factor, model);
            emitted++;
            attached_link(packet);
        }
        else
        {
            attached_link(packet);
            if (factor != 128) attached_scale_color(packet, factor, model);
            emitted++;
        }
        packet += 40;
        w_u32(packet - 32, xy1);
        w_u32(packet - 20, xy2);
        w_u32(packet - 8, xy3);
    }
    if (depth) *depth = minimum;
    sub_80053BF4(packet);
    return (sint32)emitted > 0;
}

void level_sub_8006D398(uint32 part)
{
    MATRIX matrix, *scene;
    VECTOR input, translated;
    const void *source;
    uint32 ty, tz;
    FUNCTION_MARKER(0x8006D398u, "LEVEL.BIN");
    source = psx_addr(part + 0x74, 32);
    if (!source)
        xport_unimplemented_failfast();
    memcpy(&matrix, source, 32);
    scene = (MATRIX *)psx_addr(0x8009C804, 32);
    if (!scene)
        xport_unimplemented_failfast();
    input.vx = matrix.t[0];
    input.vy = matrix.t[1];
    input.vz = matrix.t[2];
    input.pad = 0;
    ApplyMatrixLV(scene, &input, &translated);
    MulMatrix2(scene, &matrix);
    matrix.t[0] = (sint32)((uint32)translated.vx + r_u32(0x8009C818));
    ty = r_u32(0x8009C81C);
    tz = r_u32(0x8009C820);
    matrix.t[1] = (sint32)((uint32)translated.vy + ty);
    matrix.t[2] = (sint32)((uint32)translated.vz + tz);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
}

void level_sub_8006D460(uint32 part, uint32 render_context)
{
    uint32 first, second;
    FUNCTION_MARKER(0x8006D460, "LEVEL.BIN");
    if (!(r_u32(part) & 1)) return;
    if (r_u32(part + 8)) level_sub_8006D398(part);
    else level_sub_8008D9D8(part + 0x3C, part + 0x60, part + 0x24);
    first = r_u32(render_context + 0x2218);
    second = r_u32(render_context + 0x221C);
    sub_800824D0(part + 0x94, first, second, 0x80);
}

void level_sub_8006D4DC(uint32 parts, uint32 render_context)
{
    sint32 count, index;
    uint32 part;
    FUNCTION_MARKER(0x8006D4DC, "LEVEL.BIN");
    part = parts + 4;
    count = r_s32(parts);
    for (index = 0; index < count; ++index, part += 0x144)
        level_sub_8006D460(part, render_context);
}

void sub_8005081C(uint32 owner, uint32 model, uint32 attachment, uint32 bone)
{
    MATRIX matrix = {0};
    SVECTOR point0 = {0}, point1 = {0}, primary = {0}, secondary = {0}, cross = {0};
    VECTOR projected = {0}, rotated = {0}, translation = {0}, scale = {0};
    uint32 first, second, third, value, pointer, offset, a, b, c, d;
    uint32 twice_a, twice_b, twice_d, c_square, d_square, x, y, z, destination;
    FUNCTION_MARKER(0x8005081C, "LEVEL.BIN");
    if (!attachment) return;
    first = r_u32(attachment + 0x3C); second = r_u32(attachment + 0x40); third = r_u32(attachment + 0x44);
    w_u32(attachment + 0x48, first); w_u32(attachment + 0x4C, second); w_u32(attachment + 0x50, third);
    if (r_u32(model + 0x84)) {
        value = r_u32(owner + 0x228); w_u32(attachment + 0x60, value);
        value = r_u32(owner + 0x22C); w_u32(attachment + 0x64, value);
        value = r_u32(owner + 0x230); w_u32(attachment + 0x68, value);
        pointer = r_u32(model + 0x88); offset = bone << 3;
        if (!pointer) return;
        first = r_u32(pointer + offset); second = r_u32(pointer + offset + 4);
        a = (uint32)(sint16)first; b = (uint32)((sint32)first >> 16);
        c = (uint32)(sint16)second; d = (uint32)((sint32)second >> 16);
        xport_gte_write_control(0, (d << 16) | (a & 0xFFFF));
        value = (b << 16) | (c & 0xFFFF);
        xport_gte_write_control(1, value); xport_gte_write_control(3, value);
        xport_gte_write_control(2, ((0 - c) & 0xFFFF) | (d << 16));
        xport_gte_write_control(4, 0 - a);
        twice_a = a << 1; twice_b = b << 1; twice_d = d << 1;
        xport_gte_write_data(0, (d << 17) | (twice_a & 0xFFFF)); xport_gte_write_data(1, 0);
        xport_gte_execute(0x486012); d_square = d * d;
        x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
        xport_gte_write_data(0, twice_b & 0xFFFF); xport_gte_write_data(1, twice_d);
        xport_gte_execute(0x486012);
        matrix.m[0][0] = x - 0x1000; matrix.m[1][0] = y; matrix.m[2][0] = z;
        x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
        c_square = c * c;
        xport_gte_write_data(0, (0 - twice_b) << 16); xport_gte_write_data(1, twice_a);
        xport_gte_execute(0x486012);
        value = (((uint32)((sint32)c_square >> 12) + (uint32)((sint32)d_square >> 12)) << 1) - 0x1000;
        matrix.m[0][1] = x; matrix.m[1][1] = y - 0x1000; matrix.m[2][1] = z;
        x = xport_gte_read_data(25); y = xport_gte_read_data(26);
        matrix.m[0][2] = x; matrix.m[1][2] = y; matrix.m[2][2] = value;
        pointer = r_u32(model + 0x94); matrix.t[0] = r_s16(pointer + offset);
        pointer = r_u32(model + 0x94); matrix.t[1] = r_s16(pointer + offset + 2);
        pointer = r_u32(model + 0x94); matrix.t[2] = r_s16(pointer + offset + 4);
        SetRotMatrix(&matrix); SetTransMatrix(&matrix);
        xport_gte_write_data(0, r_u32(attachment + 0x14)); xport_gte_write_data(1, r_u32(attachment + 0x18));
        xport_gte_execute(0x480012);
        matrix.t[0] = xport_gte_read_data(25); matrix.t[1] = xport_gte_read_data(26); matrix.t[2] = xport_gte_read_data(27);
        projected.vx = matrix.t[0]; projected.vy = matrix.t[1]; projected.vz = matrix.t[2];
        ApplyMatrixLV(psx_addr(owner + 0x340, sizeof(MATRIX)), &projected, &rotated);
        MulMatrix2(psx_addr(owner + 0x340, sizeof(MATRIX)), &matrix);
        x = (uint32)rotated.vx + r_u32(owner + 0x354);
        y = (uint32)rotated.vy + r_u32(owner + 0x358);
        z = (uint32)rotated.vz + r_u32(owner + 0x35C);
        matrix.t[0] = x; matrix.t[1] = y; matrix.t[2] = z;
        w_u32(attachment + 0x3C, x << 16);
        w_u32(attachment + 0x40, (uint32)matrix.t[1] << 16);
        w_u32(attachment + 0x44, (uint32)matrix.t[2] << 16);
    } else {
        attachment_point_native(0x8008DABC, owner, model, bone, &point0, 0, 0);
        w_u32(attachment + 0x3C, (uint32)point0.vx << 16);
        w_u32(attachment + 0x40, (uint32)point0.vy << 16);
        w_u32(attachment + 0x44, (uint32)point0.vz << 16);
        value = r_u32(owner + 0x228); w_u32(attachment + 0x60, value);
        value = r_u32(owner + 0x22C); w_u32(attachment + 0x64, value);
        value = r_u32(owner + 0x230); w_u32(attachment + 0x68, value);
        if (!bone) return;
        value = (uint32)r_s16(attachment + 0x70);
        attachment_point_native(0x8008DABC, owner, model, value, &point0, 0, 0);
        value = (uint32)r_s16(attachment + 0x72);
        attachment_point_native(0x8008DABC, owner, model, value, &point1, 0, 0);
        primary.vx = (uint32)(uint16)point1.vx - (uint16)point0.vx;
        primary.vy = (uint32)(uint16)point1.vy - (uint16)point0.vy;
        primary.vz = (uint32)(uint16)point1.vz - (uint16)point0.vz;
        attachment_normalize_native(&primary);
        value = (uint32)r_s16(attachment + 0x6C);
        attachment_point_native(0x8008DABC, owner, model, value, &point0, 0, 0);
        value = (uint32)r_s16(attachment + 0x6E);
        attachment_point_native(0x8008DABC, owner, model, value, &point1, 0, 0);
        secondary.vx = (uint32)(uint16)point1.vx - (uint16)point0.vx;
        secondary.vy = (uint32)(uint16)point1.vy - (uint16)point0.vy;
        secondary.vz = (uint32)(uint16)point1.vz - (uint16)point0.vz;
        attachment_normalize_native(&secondary);
        xport_gte_write_control(0, primary.vx); xport_gte_write_control(2, primary.vy); xport_gte_write_control(4, primary.vz);
        xport_gte_write_data(9, secondary.vx); xport_gte_write_data(10, secondary.vy); xport_gte_write_data(11, secondary.vz);
        xport_gte_execute(0x178000C);
        cross.vx = xport_gte_read_data(9); cross.vy = xport_gte_read_data(10); cross.vz = xport_gte_read_data(11);
        xport_gte_write_control(0, primary.vx); xport_gte_write_control(2, primary.vy); xport_gte_write_control(4, primary.vz);
        xport_gte_write_data(9, cross.vx); xport_gte_write_data(10, cross.vy); xport_gte_write_data(11, cross.vz);
        xport_gte_execute(0x178000C);
        secondary.vx = xport_gte_read_data(9); secondary.vy = xport_gte_read_data(10); secondary.vz = xport_gte_read_data(11);
        matrix.m[0][0] = secondary.vx; matrix.m[1][0] = secondary.vy; matrix.m[2][0] = secondary.vz;
        matrix.m[0][1] = cross.vx; matrix.m[1][1] = cross.vy; matrix.m[2][1] = cross.vz;
        matrix.m[0][2] = primary.vx; matrix.m[1][2] = primary.vy; matrix.m[2][2] = primary.vz;
        translation.vx = r_s16(attachment + 0x3E); translation.vy = r_s16(attachment + 0x42); translation.vz = r_s16(attachment + 0x46);
        TransMatrix(&matrix, &translation);
        scale.vx = r_s32(attachment + 0x24) >> 4; scale.vy = r_s32(attachment + 0x28) >> 4; scale.vz = r_s32(attachment + 0x2C) >> 4;
        attachment_scale_native(&matrix, &scale);
    }
    destination = attachment + 0x74;
    if (destination) memcpy(psx_addr(destination, sizeof(matrix)), &matrix, sizeof(matrix));
}

void sub_80050E08(uint32 object, uint32 part, uint32 bone)
{
    FUNCTION_MARKER(0x80050E08, "LEVEL.BIN");
    sub_8005081C(object, r_u32(object + 0x100), part, bone);
}

uint32 sub_80082CA8(uint32 model, uint32 draw, uint32 index)
{
    uint32 ordering, flags, word, result, minimum_bits, offset, bucket, previous, next, last;
    sint32 refresh_flags, maximum, minimum, range, step, base;
    FUNCTION_MARKER(0x80082CA8, "LEVEL.BIN");
    refresh_flags = r_s16(model + 0xAA);
    ordering = r_u32(model + index * 4 + 0x4C);
    if (refresh_flags & 0x8000) {
        flags = r_u32(model + 4);
        if (!(flags & 0x20)) {
            ClearOTagR((uint32 *)psx_addr(ordering, 2048), 512);
            flags = r_u32(model + 4);
            w_u32(model + 4, flags | 0x20);
        }
        word = r_u16(model + 0xAA);
        w_u16(model + 0xAA, word & 0x7FFF);
        result = sub_80080DD4(model, ordering, index, 0) != 0;
        word = r_u32(0x1F8003FC);
        w_u32(0x8009E8E4, word);
        return result;
    }
    maximum = r_s16(0x8009E8E4 + 2);
    minimum = r_s16(0x8009E8E4);
    minimum_bits = r_u16(0x8009E8E4);
    range = (maximum - minimum) >> 4;
    step = range < 2 ? 511 : 511 / range;
    base = (sint16)minimum_bits >> 4;
    if (base < 2) base = 2;
    step = (sint16)step;
    offset = 0;
    while ((sint32)offset < 512) {
        bucket = base < 511 ? base : 511;
        previous = offset ? offset - 1 : 0;
        next = offset + (uint32)step;
        if ((sint32)(next - 1) < 511)
            last = ordering + next * 4 - 4;
        else
            last = ordering + 0x7FC;
        sub_80013F98(draw + bucket * 4, last, ordering + previous * 4);
        base = bucket + 1;
        offset += (uint32)step;
    }
    return 0;
}

void sub_8005608C(uint32 owner, uint32 view)
{
    uint32 state, model, block, index, value, parts, ordering_table, buffer;
    FUNCTION_MARKER(0x8005608C, "LEVEL.BIN");
    state = r_u32(owner + 0x388); w_u32(owner + 0x29C, 0);
    value = level_sub_8005CBA8(0xD, owner);
    if (value != 0xFFFFFFFF)
    {
        model = r_u32(owner + 0x100); value = r_u16(model + 0xAA);
        w_u16(model + 0xAA, value | 0x8000);
        sub_8006A5B4(owner, view);
        for (index = 0; index < 3; ++index)
        {
            block = state + 0x1C + index * 0x144;
            if ((r_u32(block) & 0x27) == 1)
            {
                value = r_u32(block + 8); sub_80050E08(owner, block, value);
            }
        }
    }
    value = r_u32(owner + 0x29C);
    if (!value)
    {
        value = level_sub_8005CBA8(0xD, owner);
        if (value != 0xFFFFFFFF) return;
    }
    parts = r_u32(owner + 0x388); level_sub_8006D4DC(parts + 0x18, view);
    if (r_u32(owner + 0x29C))
    {
        (void)r_u32(owner + 0x10);
        model = r_u32(owner + 0x100); ordering_table = r_u32(view + 0x2218);
        buffer = r_u32(view + 0x221C);
        sub_80082CA8(model, ordering_table, buffer);
    }
    if (r_u32(state + 4)) level_sub_80072310(state + 0x3E8, view);
    if (r_u32(state)) sub_800729C0(state + 0x49C, view);
    level_sub_8006DD54(state + 0xB68, view);
}

uint32 sub_8004CBC8(uint32 point, uint32 target, uint32 direction, uint32 distance_output)
{
    FUNCTION_MARKER(0x8004CBC8, "LEVEL.BIN");
    return level2p_sphere_line_refs_native(xport_guest_ref(point), target, xport_guest_ref(direction), xport_guest_ref(distance_output));
}

void steer_vectors_native(uint32 object, XportMemoryRef velocity, XportMemoryRef direction, uint32 turn, uint32 distance, uint32 scaled_turn_offset, uint32 (*update)(uint32))
{
    uint32 data, vx, vy, vz, dx, dy, dz, cross[3], index;
    uint32 numerator, ratio, value, scale, element, amount = turn, angle;
    sint32 divisor, cross_y, threshold;
    sint16 signed_component;
    uint16 component;
    if ((velocity.kind != XPORT_MEMORY_REF_GUEST && velocity.kind != XPORT_MEMORY_REF_HOST) ||
        (direction.kind != XPORT_MEMORY_REF_GUEST && direction.kind != XPORT_MEMORY_REF_HOST))
        abort();
    if ((velocity.kind == XPORT_MEMORY_REF_HOST && !xport_memory_readable(velocity.host_pointer, 6)) ||
        (direction.kind == XPORT_MEMORY_REF_HOST && !xport_memory_readable(direction.host_pointer, 8)))
        abort();
    data = r_u32(object + 0x38Cu);
    if (velocity.kind == XPORT_MEMORY_REF_GUEST) {
        vx = (uint32)(sint32)r_s16(velocity.guest_address);
        vy = (uint32)(sint32)r_s16(velocity.guest_address + 2);
    } else {
        memcpy(&signed_component, velocity.host_pointer, sizeof(signed_component));
        vx = (uint32)(sint32)signed_component;
        memcpy(&signed_component, (const uint8 *)velocity.host_pointer + 2, sizeof(signed_component));
        vy = (uint32)(sint32)signed_component;
    }
    xport_gte_write_control(0u, vx);
    if (velocity.kind == XPORT_MEMORY_REF_GUEST)
        vz = (uint32)(sint32)r_s16(velocity.guest_address + 4);
    else {
        memcpy(&signed_component, (const uint8 *)velocity.host_pointer + 4, sizeof(signed_component));
        vz = (uint32)(sint32)signed_component;
    }
    xport_gte_write_control(2u, vy);
    xport_gte_write_control(4u, vz);
    if (direction.kind == XPORT_MEMORY_REF_GUEST) {
        dx = (uint32)(sint32)r_s16(direction.guest_address);
        dy = (uint32)(sint32)r_s16(direction.guest_address + 2);
        dz = (uint32)(sint32)r_s16(direction.guest_address + 4);
    } else {
        memcpy(&signed_component, direction.host_pointer, sizeof(signed_component));
        dx = (uint32)(sint32)signed_component;
        memcpy(&signed_component, (const uint8 *)direction.host_pointer + 2, sizeof(signed_component));
        dy = (uint32)(sint32)signed_component;
        memcpy(&signed_component, (const uint8 *)direction.host_pointer + 4, sizeof(signed_component));
        dz = (uint32)(sint32)signed_component;
    }
    xport_gte_write_data(9u, dx);
    xport_gte_write_data(10u, dy);
    xport_gte_write_data(11u, dz);
    xport_gte_execute(0x178000Cu);
    cross[0] = xport_gte_read_data(25u);
    cross[1] = xport_gte_read_data(26u);
    cross[2] = xport_gte_read_data(27u);
    divisor = r_s16(data + 0xC2u);
    if (divisor) {
        if (divisor < (sint32)distance) {
            w_u32(object + 0x224u, 0x10000u);
            ratio = r_u32(data + 0xDCu);
            value = r_u16(data + 0xC4u);
            w_u32(data + 0x18u, ratio);
            w_u16(object + 0x2ECu, value);
            value = r_u16(data + 0xC6u);
            w_u16(object + 0x2E8u, value);
            element = data + ((uint32)(sint32)r_s16(data + 0xC0u) << 1);
            value = r_u16(element + 0xD0u);
        } else {
            numerator = distance << 16;
            if (divisor == -1 && numerator == 0x80000000u)
                abort(); /* original division BREAK 0x1800 */
            ratio = (uint32)((sint32)numerator / divisor);
            w_u32(object + 0x224u, ratio);
            value = (uint32)(sint32)r_s16(data + 0xC4u);
            w_u32(data + 0x18u, ratio);
            scale = r_u32(object + 0x224u);
            value *= scale;
            w_u16(object + 0x2ECu, (uint32)((sint32)value >> 16));
            value = (uint32)(sint32)r_s16(data + 0xCAu);
            scale = r_u32(object + 0x224u);
            value *= scale;
            w_u16(object + scaled_turn_offset, (uint32)((sint32)value >> 16));
            value = (uint32)(sint32)r_s16(data + 0xC0u);
            scale = r_u32(object + 0x224u);
            element = data + (value << 1);
            value = (uint32)(sint32)r_s16(element + 0xD0u);
            value *= scale;
            value = (uint32)((sint32)value >> 16);
        }
        w_u16(element + 0xCCu, value);
    }
    for (index = 0u; index < 3u; ++index)
        cross[index] = (uint32)((sint32)cross[index] >> ((sint32)distance < 2001 ? 1 : 2));
    cross_y = (sint32)cross[1];
    if (cross_y < -32) {
        value = r_u32(data + 8u);
        w_u32(data + 8u, value | 2u);
        threshold = (sint32)((uint32)cross_y + (uint32)(sint32)(sint16)turn);
        amount = 0u - amount;
        if (threshold >= 0) amount = (uint16)cross_y;
    } else if (cross_y > 32) {
        value = r_u32(data + 8u);
        w_u32(data + 8u, value | 1u);
        threshold = (sint32)((uint32)cross_y - (uint32)(sint32)(sint16)turn);
        if (threshold <= 0) amount = (uint16)cross_y;
    } else {
        if (direction.kind == XPORT_MEMORY_REF_GUEST) {
            dx = r_u32(direction.guest_address);
            dy = r_u32(direction.guest_address + 4);
        } else {
            memcpy(&dx, direction.host_pointer, sizeof(dx));
            memcpy(&dy, (const uint8 *)direction.host_pointer + 4, sizeof(dy));
        }
        xport_gte_write_control(0u, dx);
        xport_gte_write_control(1u, dy);
        if (velocity.kind == XPORT_MEMORY_REF_GUEST) {
            vx = r_u16(velocity.guest_address);
            vy = r_u16(velocity.guest_address + 2);
            vz = r_u16(velocity.guest_address + 4);
        } else {
            memcpy(&component, velocity.host_pointer, sizeof(component));
            vx = component;
            memcpy(&component, (const uint8 *)velocity.host_pointer + 2, sizeof(component));
            vy = component;
            memcpy(&component, (const uint8 *)velocity.host_pointer + 4, sizeof(component));
            vz = component;
        }
        xport_gte_write_data(9u, vx);
        xport_gte_write_data(10u, vy);
        xport_gte_write_data(11u, vz);
        xport_gte_execute(0x41E012u);
        if ((sint32)xport_gte_read_data(25u) < 0) {
            value = r_u32(data + 8u);
            if (cross_y < 0) {
                amount = 0u - amount;
                w_u32(data + 8u, value | 2u);
            } else {
                w_u32(data + 8u, value | 1u);
            }
        } else {
            amount = 0u;
        }
    }
    if (r_u32(data + 4u) & 4u) {
        (void)r_u32(data + 0x18u);
        (void)r_s16(data + 0xC0u);
        (void)update(object);
    }
    if (r_u32(data + 8u) & 3u) {
        angle = r_u32(object + 0x22Cu) + (amount << 16);
        w_u32(object + 0x22Cu, angle);
        while ((sint32)angle < -0x8000000) angle += 0x10000000u;
        while ((sint32)angle > 0x8000000) angle -= 0x10000000u;
        w_u32(object + 0x22Cu, angle);
    }
}

void sub_80040180(uint32 object, uint32 velocity, uint32 direction, uint32 turn, uint32 distance)
{
    FUNCTION_MARKER(0x80040180, "LEVEL.BIN");
    steer_vectors_native(object, xport_guest_ref(velocity), xport_guest_ref(direction), turn, distance, 0x3C8, level_sub_8003FFA4);
}

uint32 level_sub_800730D4(uint32 object, uint32 effects)
{
    uint32 index, result = 0u, lifetime, x, y, z, floor, velocity, friction, acceleration, limit;
    FUNCTION_MARKER(0x800730D4u, "LEVEL.BIN");
    for (index = 0u; index < 15u; ++index, effects += 0x74u) {
        if (!(r_u32(effects) & 1u)) continue;
        result = 1u;
        lifetime = r_u32(effects + 4u) - 1u;
        w_u32(effects + 4u, lifetime);
        if ((sint32)lifetime <= 0) {
            w_u32(effects, 0u);
            w_u32(effects + 4u, 0u);
            continue;
        }
        x = r_u32(effects + 0x34u);
        y = r_u32(effects + 0x38u);
        z = r_u32(effects + 0x3Cu);
        w_u32(effects + 0x40u, x);
        w_u32(effects + 0x44u, y);
        w_u32(effects + 0x48u, z);
        y = r_u32(effects + 0x38u);
        velocity = r_u32(effects + 0x20u);
        y += velocity;
        w_u32(effects + 0x38u, y);
        floor = r_u32(object + 0x208u);
        if ((sint32)floor < (sint32)y) {
            if (!(r_u32(effects) & 8u)) {
                w_u32(effects + 0x38u, floor);
                w_u32(effects + 0x24u, 0u);
                w_u32(effects + 0x20u, 0u);
                w_u32(effects + 0x1Cu, 0u);
                sub_80072EEC(effects);
                w_u32(effects, (r_u32(effects) & ~6u) | 8u);
            }
            continue;
        }
        if (r_u32(effects) & 8u) continue;
        x = r_u32(effects + 0x34u);
        velocity = r_u32(effects + 0x1Cu);
        w_u32(effects + 0x34u, x + velocity);
        z = r_u32(effects + 0x3Cu);
        velocity = r_u32(effects + 0x24u);
        x = r_u32(effects + 0x1Cu);
        w_u32(effects + 0x3Cu, z + velocity);
        if ((sint32)x > 0) {
            friction = r_u32(effects + 0x14u);
            x -= friction;
            w_u32(effects + 0x1Cu, x);
            if ((sint32)x < 0) w_u32(effects + 0x1Cu, 0u);
        } else if ((sint32)x < 0) {
            x += r_u32(effects + 0x14u);
            w_u32(effects + 0x1Cu, x);
            if ((sint32)x > 0) w_u32(effects + 0x1Cu, 0u);
        }
        velocity = r_u32(effects + 0x24u);
        if ((sint32)velocity > 0) {
            velocity -= r_u32(effects + 0x14u);
            w_u32(effects + 0x24u, velocity);
            if ((sint32)velocity < 0) w_u32(effects + 0x24u, 0u);
        } else if ((sint32)velocity < 0) {
            velocity += r_u32(effects + 0x14u);
            w_u32(effects + 0x24u, velocity);
            if ((sint32)velocity > 0) w_u32(effects + 0x24u, 0u);
        }
        acceleration = r_u32(effects + 0x18u);
        velocity = r_u32(effects + 0x20u) + acceleration;
        limit = acceleration << 1;
        w_u32(effects + 0x20u, velocity);
        if ((sint32)limit < (sint32)velocity) w_u32(effects + 0x20u, limit);
        x = r_u32(effects + 8u);
        velocity = r_u32(effects + 12u);
        w_u32(effects + 8u, x + velocity);
    }
    return result;
}

uint32 sub_80059500(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, channel, result;
    sint16 animation;
    FUNCTION_MARKER(0x80059500, "LEVEL.BIN");
    value = r_u16(command);
    value = sub_8005D148(1, flags, value, owner);
    animation = (sint16)value;
    channel = r_u32(0x80099EB8);
    result = level_sub_8003F454(owner, animation, 1, channel);
    if (!result) return command + 4;
    channel = r_u32(0x80099EB8);
    return r_u32(owner + channel * 0x74 + 0x118);
}

uint32 sub_8005898C(uint32 command)
{
    uint32 context, base, index, target;
    sint32 depth;
    FUNCTION_MARKER(0x8005898C, "LEVEL.BIN");
    context = r_u32(0x80099EC4); depth = r_s16(context + 0x1E);
    if (depth) base = r_u32(context + (((uint32)depth - 1) << 4) + 0x2C);
    else {
        base = r_u32(context + 0x10); base = r_u32(base + 0xC);
    }
    index = r_u16(command);
    context = r_u32(0x80099EC4);
    target = base + (index << 2);
    w_u32(context + 0x14, target);
    return target;
}

uint32 sub_8004D670(uint32 buttons, uint32 mask, uint32 inverted)
{
    FUNCTION_MARKER(0x8004D670u, "LEVEL.BIN");
    return inverted ? (buttons & mask) == 0u : (buttons & mask) == mask;
}

uint32 sub_8004D694(uint32 count, uint32 controller, uint32 mask, uint32 edge, uint32 inverted)
{
    uint32 index, base = 0x80093C04u + controller * 40u;
    FUNCTION_MARKER(0x8004D694u, "LEVEL.BIN");
    count &= 0xFFFFu;
    for (index = 0u; index < count; ++index) {
        if (sub_8004D670(r_u32(base + index * 4u), mask, inverted)) {
            if (!edge || !sub_8004D670(r_u32(base + (index + 1u) * 4u), mask, inverted))
                return 1u;
        }
    }
    return 0u;
}

uint32 sub_8005D138(uint32 index, uint32 owner)
{
    FUNCTION_MARKER(0x8005D138, "LEVEL.BIN");
    return owner + (index << 2) + 0x4C;
}

uint32 sub_80059F38(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, destination, value, current;
    FUNCTION_MARKER(0x80059F38, "LEVEL.BIN");
    operand = r_u32(command + 4);
    field = sub_8005D148(1, flags, operand, owner);
    destination = sub_8005D138(field, owner);
    operand = r_u32(command + 8);
    value = sub_8005D148(2, flags, operand, owner);
    current = r_u32(destination);
    w_u32(destination, current + value);
    return command + 12;
}

uint32 sub_80059C2C(uint32 command)
{
    uint32 context, base, index, target;
    sint32 depth;
    FUNCTION_MARKER(0x80059C2C, "LEVEL.BIN");
    context = r_u32(0x80099EC4); depth = r_s16(context + 0x1E);
    if (depth) base = r_u32(context + (((uint32)depth - 1) << 4) + 0x2C);
    else {
        base = r_u32(context + 0x10); base = r_u32(base + 0xC);
    }
    index = r_u16(command);
    context = r_u32(0x80099EC4);
    target = base + (index << 2);
    w_u32(context + 0x14, target);
    return target;
}

uint32 level_sub_8007B4B8(uint32 object, uint32 flags)
{
    FUNCTION_MARKER(0x8007B4B8u, "LEVEL.BIN");
    if (flags & 0x35u) {
        if (flags & 1u) {
            if (level_sub_8005CBA8(3u, object) & 2u)
                w_u32(object + 0x38u, r_u32(object + 0x38u) | 2u);
            w_u32(object + 0x218u, 0u); w_u32(object + 0x21Cu, 0u); w_u32(object + 0x220u, 0u);
        } else if (flags & 4u) w_u32(object + 0x21Cu, 0u);
    }
    return 0u;
}

static uint32 player_distance_measure(uint32 x, uint32 y, uint32 z)
{
    uint32 temporary;
    x = (sint32)x < 0 ? 0u - x : x; y = (sint32)y < 0 ? 0u - y : y; z = (sint32)z < 0 ? 0u - z : z;
    if ((sint32)x < (sint32)y) { temporary = x; x = y; y = temporary; }
    if ((sint32)x < (sint32)z) { temporary = x; x = z; z = temporary; }
    return x + (uint32)((sint32)(y + z) >> 2);
}

static uint32 player_angle_step(uint32 difference, uint32 distance)
{
    uint32 value = difference & 0xFFFu;
    if (value > 0x800u) value -= 0x1000u;
    if ((sint32)distance <= 0x257FFFF) value = (uint32)((sint32)value >> 2);
    else if ((sint32)distance < 0x6400000) value = (uint32)((sint32)value >> 1);
    else if ((sint32)distance < 0xC800000) value -= (uint32)((sint32)value >> 2);
    if ((sint32)sub_8001DB60(value) < 8) value = (uint32)((sint32)value >> 2);
    return value;
}

static void player_square(const uint32 input[3], uint32 result[3])
{
    xport_gte_write_data(9u, input[0]);
    xport_gte_write_data(10u, input[1]);
    xport_gte_write_data(11u, input[2]);
    xport_gte_execute(0xA00428u);
    result[0] = xport_gte_read_data(25u);
    result[1] = xport_gte_read_data(26u);
    result[2] = xport_gte_read_data(27u);
}

void level_sub_8007E034(uint32 object, uint32 state)
{
    uint32 camera, camera_matrix, flags, mode, first, second, third, fourth, fifth;
    uint32 offset, pool, axis, controls[8], squares[3], words[3], origin[3], target[3];
    uint32 near_point[3], middle[3], anchor[3], transformed[3], delta[3], relative[3];
    uint32 cursor, next, candidate, closest, length;
    uint32 squared_length, denominator, flat_target, flat_anchor, distance, angle, step;
    uint32 x, y, z, ax, az, bx, bz, value, yaw, pitch, first_bone, second_bone;
    uint32 model, point_a, point_b, ray_distance, shape, contact_flags, contact_distance;
    uint8 normal[8], material[40], contact_point[8], contact_normal[8];
    sint32 result;
    MATRIX matrix = {0};
    SVECTOR hit, direction, contact_start, bone_first, bone_second;
    VECTOR target_direction, muzzle_direction;

    FUNCTION_MARKER(0x8007E034u, "LEVEL.BIN");
    if (r_u32(state + 0xA4u) > 400u && !(r_u32(state) & 0x200000u)) {
        w_u32(object + 0x234u, 0u);
        w_u32(object + 0x238u, 0u);
        return;
    }
    flags = r_u32(state);
    if (flags & 0x800000u) {
        mode = r_u32(state + 0x1C8u);
        if (mode < 2u) {
            first = r_u32(state + 0x17Cu);
            second = r_u32(state + 0x178u);
            third = r_u32(state + 0x180u);
            fourth = r_u32(object + 0x228u);
            w_u32(object + 0x234u, second - first * 4u + third - fourth);
            first = r_u32(state + 0x188u);
            second = r_u32(state + 0x184u);
            yaw = second + first * 8u;
        } else {
            first = r_u32(state + 0x178u);
            second = r_u32(state + 0x180u);
            third = r_u32(object + 0x228u);
            w_u32(object + 0x234u, first + second - third);
            yaw = r_u32(state + 0x184u);
        }
        first = r_u32(state + 0x18Cu);
        second = r_u32(object + 0x22Cu);
        w_u32(object + 0x238u, yaw + first - second);
        return;
    }
    camera = r_u32(0x8009D638u);
    camera_matrix = r_u32(camera + 0x388u) + 0x100u;
    memset(&matrix, 0, sizeof(matrix));
    TransposeMatrix((MATRIX *)psx_addr(camera_matrix, 18u), &matrix);
    matrix.m[0][1] = (sint16)((matrix.m[0][1] * 64) / 25);
    matrix.m[1][1] = (sint16)((matrix.m[1][1] * 64) / 25);
    offset = r_u32(0x8009D320u);
    pool = 0x8009D324u + offset;
    matrix.m[2][1] = (sint16)((matrix.m[2][1] * 64) / 25);
    first = (uint32)(sint32)r_s16(state + 0x190u);
    second = (uint32)(sint32)r_s16(state + 0x4Eu);
    third = (uint32)(sint32)r_s16(state + 0x192u);
    fourth = r_u32(camera_matrix + 0x14u);
    fifth = r_u32(camera_matrix + 0x1Cu);
    x = (first - 256u) * 64u - fourth;
    y = (third - (second + 120u)) * 64u;
    z = r_u32(state + 0xA4u) * 64u - fifth;
    y -= r_u32(camera_matrix + 0x18u);
    hit.vx = (sint16)((sint32)x >> 2);
    hit.vy = (sint16)((sint32)y >> 2);
    hit.vz = (sint16)((sint32)z >> 2);
    for (axis = 0u; axis < 8u; axis += 2u) {
        first = xport_gte_read_control(axis);
        second = xport_gte_read_control(axis + 1u);
        w_u32(pool + axis * 4u, first);
        w_u32(pool + axis * 4u + 4u, second);
    }
    w_u32(0x8009D320u, offset + 32u);
    /* control 4 ignores the initialized native padding halfword */
    memcpy(controls, &matrix, sizeof(controls));
    for (axis = 0u; axis < 8u; ++axis) xport_gte_write_control(axis, controls[axis]);
    xport_gte_write_data(0u, (uint16)hit.vx | ((uint32)(uint16)hit.vy << 16));
    xport_gte_write_data(1u, (uint16)hit.vz);
    xport_gte_execute(0x486012u);
    for (axis = 0u; axis < 3u; ++axis) transformed[axis] = xport_gte_read_data(25u + axis);
    offset = r_u32(0x8009D320u) - 32u;
    pool = 0x8009D324u + offset;
    second = r_u32(pool + 4u);
    w_u32(0x8009D320u, offset);
    first = r_u32(pool);
    xport_gte_write_control(0u, first);
    xport_gte_write_control(1u, second);
    for (axis = 2u; axis < 8u; axis += 2u) {
        second = r_u32(pool + axis * 4u + 4u);
        first = r_u32(pool + axis * 4u);
        xport_gte_write_control(axis, first);
        xport_gte_write_control(axis + 1u, second);
    }
    origin[0] = r_u32(camera + 0x20Cu);
    origin[1] = r_u32(camera + 0x210u);
    origin[2] = r_u32(camera + 0x214u);
    result = 0;
    for (axis = 0u; axis < 3u; ++axis) {
        if ((sint32)sub_8001DB60(transformed[axis]) > 0x4000) { result = 1; break; }
    }
    for (axis = 0u; axis < 3u; ++axis) {
        value = transformed[axis];
        x = origin[axis];
        if (result) value = (((uint32)((sint32)value >> 2) << 16) - (uint32)((sint32)x >> 2)) * 2u;
        else value = (uint32)((sint32)((value << 16) - x) >> 1);
        target[axis] = x + value;
        near_point[axis] = x + (uint32)((sint32)(target[axis] - x) >> 3);
        middle[axis] = x + (uint32)((sint32)(target[axis] - x) >> 1);
    }
    result = (sint32)level_ray_query_native(xport_host_ref(near_point), xport_host_ref(origin),
        xport_host_ref(normal), xport_host_ref(&hit), xport_host_ref(&ray_distance),
        xport_host_ref(material), 0u);
    if (result < 0) {
        result = (sint32)level_ray_query_native(xport_host_ref(middle), xport_host_ref(near_point),
            xport_host_ref(normal), xport_host_ref(&hit), xport_host_ref(&ray_distance),
            xport_host_ref(material), 0u);
        if (result < 0) {
            result = (sint32)level_ray_query_native(xport_host_ref(target), xport_host_ref(middle),
                xport_host_ref(normal), xport_host_ref(&hit), xport_host_ref(&ray_distance),
                xport_host_ref(material), 0u);
            if (result < 0) {
                hit.vx = (sint16)(target[0] >> 16);
                hit.vy = (sint16)(target[1] >> 16);
                hit.vz = (sint16)(target[2] >> 16);
            }
        }
    }
    flags = r_u32(state);
    w_u32(state, flags & 0x7FEFFFFFu);
    delta[0] = (uint32)((sint32)hit.vx - (sint16)(origin[0] >> 16));
    delta[1] = (uint32)((sint32)hit.vy - (sint16)(origin[1] >> 16));
    delta[2] = (uint32)((sint32)hit.vz - (sint16)(origin[2] >> 16));
    direction.vx = (sint16)delta[0];
    direction.vy = (sint16)delta[1];
    direction.vz = (sint16)delta[2];
    length = player_distance_measure(delta[0], delta[1], delta[2]);
    words[0] = (uint16)direction.vx; words[1] = (uint16)direction.vy; words[2] = (uint16)direction.vz;
    player_square(words, squares);
    squared_length = squares[0] + squares[1] + squares[2];
    VectorNormalSS(&direction, &direction);
    closest = length;
    cursor = r_u32(0x8009D64Cu);
    while (cursor) {
        next = r_u32(cursor + 4u);
        if (cursor != object && !(r_u32(cursor + 0xCu) & 0x20000000u)
            && !(r_u32(cursor + 0x10u) & 0x206u)
            && sphere_line_native_points(origin, cursor, &direction, NULL)) {
            result = 1;
            flags = r_u32(cursor + 0xCu);
            if (flags & 0x10400u) {
                if (!r_u16(cursor + 0x2EEu)) {
                    result = (sint32)level_shape_line_native_points(origin, &direction, squared_length, cursor, &shape);
                } else {
                    contact_start.vx = (sint16)(origin[0] >> 16);
                    contact_start.vy = (sint16)(origin[1] >> 16);
                    contact_start.vz = (sint16)(origin[2] >> 16);
                    result = (sint32)segment_planes_refs_native(xport_host_ref(&contact_start),
                        xport_host_ref(&hit), cursor, xport_host_ref(&contact_distance),
                        xport_host_ref(contact_point), xport_host_ref(contact_normal),
                        xport_host_ref(&contact_flags), 0x8004B0F0u);
                }
            }
            if (result) {
                first = r_u32(cursor + 0x20Cu);
                delta[0] = (uint32)((sint32)(origin[0] - first) >> 16);
                first = r_u32(cursor + 0x210u);
                delta[1] = (uint32)((sint32)(origin[1] - first) >> 16);
                first = r_u32(cursor + 0x214u);
                delta[2] = (uint32)((sint32)(origin[2] - first) >> 16);
                candidate = player_distance_measure(delta[0], delta[1], delta[2]);
                if ((sint32)candidate < (sint32)closest) {
                    closest = candidate;
                    if ((sint32)candidate >= 0x4B0 && (r_u32(cursor + 0xCu) & 0x50u)) {
                        flags = r_u32(state) | 0x100000u;
                        w_u32(state, flags);
                        if ((sint32)candidate >= 0xABEu) w_u32(state, flags | 0x80000000u);
                    }
                }
            }
        }
        cursor = next;
    }
    if (closest != length) {
        x = (uint32)(sint32)(sint16)(origin[0] >> 16);
        y = (uint32)(sint32)(sint16)(origin[1] >> 16);
        z = (uint32)(sint32)(sint16)(origin[2] >> 16);
        delta[0] = (uint32)(sint32)hit.vx - x;
        delta[1] = (uint32)(sint32)hit.vy - y;
        delta[2] = (uint32)(sint32)hit.vz - z;
        denominator = player_distance_measure(delta[0], delta[1], delta[2]) + 1u;
        if (!denominator) abort();
        for (axis = 0u; axis < 3u; ++axis) {
            value = delta[axis] * closest;
            if (denominator == 0xFFFFFFFFu && value == 0x80000000u) abort();
            delta[axis] = (uint32)((sint32)value / (sint32)denominator);
        }
        hit.vx = (sint16)(x + delta[0]);
        hit.vy = (sint16)(y + delta[1]);
        hit.vz = (sint16)(z + delta[2]);
    }
    w_u32(state + 0x1A4u, (uint32)(sint32)hit.vx << 16);
    w_u32(state + 0x1A8u, (uint32)(sint32)hit.vy << 16);
    w_u32(state + 0x1ACu, (uint32)(sint32)hit.vz << 16);
    model = r_u32(object + 0x100u);
    model = r_u32(model + 8u);
    first_bone = (uint32)(sint32)r_s16(model + 0xD4u);
    second_bone = (uint32)(sint32)r_s16(model + 0xD6u);
    model = r_u32(object + 0x100u);
    point_a = r_u32(model + 8u) + 0xD8u;
    model = r_u32(object + 0x100u);
    point_b = r_u32(model + 8u) + 0xE0u;
    attachment_anchor_refs_native(object, xport_host_ref(anchor), first_bone, second_bone, 0,
        xport_guest_ref(point_a), xport_guest_ref(point_b), xport_host_ref(&bone_first), xport_host_ref(&bone_second));
    first = r_u32(camera + 0x20Cu);
    second = r_u32(state + 0x1A4u);
    third = r_u32(camera + 0x214u);
    fourth = r_u32(state + 0x1ACu);
    x = first; z = third;
    delta[0] = first - second; delta[2] = third - fourth;
    ax = (uint32)((sint32)delta[0] >> 2);
    az = (uint32)((sint32)delta[2] >> 2);
    if ((sint32)ax < 0) ax = 0u - ax;
    if ((sint32)az < 0) az = 0u - az;
    flat_target = ax + az - (uint32)((sint32)((sint32)ax < (sint32)az ? ax : az) >> 1);
    bx = (uint32)((sint32)(x - anchor[0]) >> 2);
    bz = (uint32)((sint32)(z - anchor[2]) >> 2);
    if ((sint32)bx < 0) bx = 0u - bx;
    if ((sint32)bz < 0) bz = 0u - bz;
    flat_anchor = bx + bz - (uint32)((sint32)((sint32)bx < (sint32)bz ? bx : bz) >> 1);
    first = r_u32(camera + 0x210u);
    second = r_u32(state + 0x1A8u);
    delta[1] = first - second;
    first = r_u32(camera + 0x214u);
    second = r_u32(state + 0x1ACu);
    delta[2] = first - second;
    distance = player_distance_measure(delta[0], delta[1], delta[2]);
    for (axis = 0u; axis < 3u; ++axis) relative[axis] = r_u32(camera + 0x20Cu + axis * 4u) - anchor[axis];
    if ((sint32)flat_target < (sint32)(flat_anchor + 0x140000u)) {
        for (axis = 0u; axis < 3u; ++axis) w_u32(state + 0x198u + axis * 4u, origin[axis]);
        flags = r_u32(state);
        w_u32(state, flags | 0x20000u);
        first = r_u32(camera_matrix);
        second = r_u32(camera_matrix + 4u);
        xport_gte_write_control(0u, first); xport_gte_write_control(1u, second);
        first = r_u32(camera_matrix + 8u);
        second = r_u32(camera_matrix + 12u);
        third = r_u32(camera_matrix + 16u);
        xport_gte_write_control(2u, first); xport_gte_write_control(3u, second); xport_gte_write_control(4u, third);
        first = r_u32(camera_matrix + 20u);
        second = r_u32(camera_matrix + 24u);
        xport_gte_write_control(5u, first);
        third = r_u32(camera_matrix + 28u);
        xport_gte_write_control(6u, second); xport_gte_write_control(7u, third);
        xport_gte_write_data(0u, (uint16)bone_second.vx | ((uint32)(uint16)bone_second.vy << 16));
        xport_gte_write_data(1u, (uint16)bone_second.vz);
        xport_gte_execute(0x180001u);
        value = xport_gte_read_data(14u);
        x = (uint32)((sint32)r_s16(state + 0x190u) - (sint16)value);
        yaw = x << 16;
        if ((sint32)sub_8001DB60(x) < 9) yaw = (uint32)((sint32)yaw >> 1);
        w_u32(object + 0x238u, yaw);
        x = (uint32)((sint32)(sint16)(value >> 16) - r_s16(state + 0x192u));
        if ((sint32)sub_8001DB60(x) >= 9) pitch = (x + (uint32)((sint32)x >> 2)) << 16;
        else if ((sint32)sub_8001DB60(x) > 4) pitch = x << 16;
        else pitch = (uint32)((sint32)(x << 16) >> 1);
    } else {
        flags = r_u32(state);
        for (axis = 0u; axis < 3u; ++axis)
            w_u32(state + 0x198u + axis * 4u, (flags & 0x200000u) ? origin[axis] : anchor[axis]);
        flags = r_u32(state);
        w_u32(state, flags & 0xFFFDFFFFu);
        target_direction.vx = (sint32)hit.vx - bone_first.vx;
        target_direction.vy = (sint32)hit.vy - bone_first.vy;
        target_direction.vz = (sint32)hit.vz - bone_first.vz;
        target_direction.pad = 0;
        muzzle_direction.vx = (sint32)bone_second.vx - bone_first.vx;
        muzzle_direction.vy = (sint32)bone_second.vy - bone_first.vy;
        muzzle_direction.vz = (sint32)bone_second.vz - bone_first.vz;
        muzzle_direction.pad = 0;
        VectorNormal(&target_direction, &target_direction);
        VectorNormal(&muzzle_direction, &muzzle_direction);
        angle = (uint32)ratan2(muzzle_direction.vz, muzzle_direction.vx);
        value = (uint32)ratan2(target_direction.vz, target_direction.vx);
        step = player_angle_step(angle - value, distance);
        w_u32(object + 0x238u, step << 16);
        words[0] = (uint32)muzzle_direction.vx; words[1] = (uint32)muzzle_direction.vy; words[2] = (uint32)muzzle_direction.vz;
        player_square(words, squares);
        value = SquareRoot0((sint32)(squares[0] + squares[2]));
        angle = (uint32)ratan2(muzzle_direction.vy, (sint32)value);
        words[0] = (uint32)target_direction.vx; words[1] = (uint32)target_direction.vy; words[2] = (uint32)target_direction.vz;
        player_square(words, squares);
        value = SquareRoot0((sint32)(squares[0] + squares[2]));
        value = (uint32)ratan2(target_direction.vy, (sint32)value);
        step = player_angle_step(angle - value, distance);
        value = r_u32(object + 0x228u);
        pitch = value + (step << 16);
        if ((sint32)pitch > 0x2AA0000) pitch = 0x2AA0000u;
        if ((sint32)pitch <= -0x2AA0000) pitch = 0xFD560000u;
        pitch = (uint32)((sint32)(value + (pitch << 3) - pitch) >> 3) - value;
    }
    w_u32(object + 0x234u, pitch);
    mode = r_u32(state + 0x1C8u);
    if (mode < 2u) {
        first = r_u32(object + 0x228u); second = r_u32(object + 0x234u);
        third = r_u32(state + 0x17Cu); fourth = r_u32(state + 0x178u);
        w_u32(state + 0x180u, first + second - (fourth - third * 4u));
        first = r_u32(object + 0x22Cu); second = r_u32(object + 0x238u);
        third = r_u32(state + 0x188u); fourth = r_u32(state + 0x184u);
        w_u32(state + 0x18Cu, first + second - (fourth + third * 8u));
    } else {
        first = r_u32(object + 0x228u); second = r_u32(object + 0x234u); third = r_u32(state + 0x178u);
        w_u32(state + 0x180u, first + second - third);
        first = r_u32(object + 0x22Cu); second = r_u32(object + 0x238u); third = r_u32(state + 0x184u);
        w_u32(state + 0x18Cu, first + second - third);
    }
}

uint32 sub_8001DB60(uint32 value)
{
    FUNCTION_MARKER(0x8001DB60u, "SLUS_009.74");
    return (sint32)value < 0 ? 0u - value : value;
}

uint32 sub_8004D590(uint32 controller, uint32 mask, uint32 edge, uint32 released)
{
    uint32 current;
    FUNCTION_MARKER(0x8004D590u, "LEVEL.BIN");
    current = r_u32(0x80093B7Cu + controller * 4u) & mask;
    if (released) {
        if (!edge) return current == 0u;
        if (current) return 0u;
        return (r_u32(0x80093B84u + controller * 4u) & mask) != 0u;
    }
    if (!edge) return current == mask;
    if (current != mask) return 0u;
    return ((r_u32(0x80093B84u + controller * 4u) & mask) ^ mask) != 0u;
}

uint32 level_sub_800760AC(uint32 controller)
{
    FUNCTION_MARKER(0x800760ACu, "LEVEL.BIN");
    return r_u32(0x8009E3A0u + controller * 4u);
}

uint32 level_sub_800759EC(uint32 controller, uint32 axis)
{
    FUNCTION_MARKER(0x800759ECu, "LEVEL.BIN");
    return r_u32(0x800B760Cu + controller * 0xD0u + axis * 0x34u);
}

uint32 sub_80075FB4(uint32 controller, uint32 axis, uint32 gated)
{
    uint32 record, source;
    FUNCTION_MARKER(0x80075FB4, "LEVEL.BIN");
    record = 0x800B74B0 + controller * 160 + axis * 40;
    source = r_u32(record);
    return sub_80075E7C(controller, record, source, gated);
}

uint32 level_sub_80076008(uint32 controller, uint32 axis, uint32 modifier, uint32 enabled)
{
    uint32 record = 0x800B74B0u + controller * 0xA0u;
    FUNCTION_MARKER(0x80076008u, "LEVEL.BIN");
    if (!r_u32(0x8009E398u + controller * 4u)) return 0u;
    return sub_80075E7C(controller, record + modifier * 0x28u, r_u32(record + axis * 0x28u), enabled);
}

uint32 level_sub_80075A30(uint32 controller, uint32 axis, uint32 gated)
{
    uint32 record = 0x800B75F0u + controller * 0xD0u + axis * 0x34u;
    uint32 modifier, mask, buttons, flags, value, step, limit, current;
    sint32 direction = 0;
    FUNCTION_MARKER(0x80075A30u, "LEVEL.BIN");
    modifier = gated ? r_u32(record + 8u) : 0u;
    if (!modifier || sub_8004D590(controller, modifier, 0u, r_u32(record + 12u) == 0u)) {
        mask = r_u32(record); buttons = r_u32(0x80093B7Cu + controller * 4u);
        if ((buttons & mask) == mask) direction = r_u32(record + 0x20u) ? 1 : -1;
        else {
            mask = r_u32(record + 4u);
            if ((buttons & mask) == mask) direction = r_u32(record + 0x20u) ? -1 : 1;
        }
    }
    if (!direction) {
        flags = r_u32(record + 0x30u) & 6u;
        if (flags == 2u) w_u32(record + 0x24u, 0u);
        flags = r_u32(record + 0x30u) & 0x18u;
        if (!flags) w_u32(record + 0x2Cu, 0u);
        else if (flags == 8u) {
            step = r_u32(record + 0x28u); value = r_u32(record + 0x2Cu) - step * 4u;
            w_u32(record + 0x2Cu, (sint32)value > 0 ? value : 0u);
        }
    } else {
        value = r_u32(record + 0x2Cu); step = r_u32(record + 0x28u); limit = r_u32(record + 0x1Cu);
        value += step; if ((sint32)value > (sint32)limit) value = limit;
        current = r_u32(record + 0x24u);
        if (direction < 0) {
            w_u32(record + 0x2Cu, value); current -= value; limit = 0u - r_u32(record + 0x1Cu);
            if ((sint32)current <= (sint32)limit) current = limit;
        } else {
            limit = r_u32(record + 0x1Cu); w_u32(record + 0x2Cu, value); current += value;
            if ((sint32)current > (sint32)limit) current = limit;
        }
        w_u32(record + 0x24u, current);
    }
    return r_u32(record + 0x24u);
}

static uint32 player_axis(uint32 controller, uint32 axis)
{
    uint32 value = level_sub_80075A30(controller, axis, 1u);
    if (!value && r_s8(0x80093B78u + controller)) value = sub_80075FB4(controller, axis, 1u);
    return value;
}

static uint32 player_precision(uint32 state, uint32 value)
{
    uint32 flags = r_u32(state);
    value = (uint32)((sint32)value >> 1) + ((flags & 0x80000u) ? 0u - (uint32)((sint32)value >> 3) : (uint32)((sint32)value >> 4));
    flags = r_u32(state);
    if (flags & 0x100000u) value = (uint32)((sint32)value >> ((sint32)flags < 0 ? 2 : 1));
    return value;
}

static uint32 player_scaled_axis(uint32 state, uint32 value)
{
    uint32 flags = r_u32(state);
    if (flags & 0x100u) return (uint32)((sint32)value >> 3);
    if (r_u32(state + 0x1C8u) < 2u) {
        value = (uint32)((sint32)value >> 1) + ((flags & 0x80000u)
            ? 0u - (uint32)((sint32)value >> 3) : (uint32)((sint32)value >> 4));
        flags = r_u32(state);
        if (flags & 0x100000u) value = (uint32)((sint32)value >> ((sint32)flags < 0 ? 2 : 1));
        return value;
    }
    if (flags & 0x100000u) value = (uint32)((sint32)value >> ((sint32)flags < 0 ? 2 : 1));
    return value;
}

static sint32 player_divide(uint32 numerator, sint32 denominator)
{
    if (!denominator) draft_fail_fast("Player division by zero", 0x8007F300u);
    if (denominator == -1 && numerator == 0x80000000u) draft_fail_fast("Player division overflow", 0x8007F300u);
    return (sint32)numerator / denominator;
}

void level_sub_8007F300(uint32 object, uint32 controller)
{
    uint32 state, camera_object, camera, flags, value, mode, accumulator, position_x, position_y, position_z, object_flags;
    uint32 local, current, product, absolute, quotient, limit_raw;
    sint32 handled = 0, divisor, control_mode;
    sint16 limit;
    FUNCTION_MARKER(0x8007F300u, "LEVEL.BIN");
    state = r_u32(object + 0x388u);
    camera_object = r_u32(0x8009D638u);
    flags = r_u32(state);
    camera = r_u32(camera_object + 0x388u);
    w_u32(state, flags & 0xFFFFFFF3u);
    if (!(flags & 0x20u)) {
        if (r_u32(state + 4u) & 0x20u) {
            position_x = r_u32(state + 0x90u); position_y = r_u32(state + 0x94u); position_z = r_u32(state + 0x98u);
            w_u32(object + 0x20Cu, position_x); w_u32(object + 0x210u, position_y); w_u32(object + 0x214u, position_z);
            w_u32(state + 0x9Cu, 0u); w_u32(object + 12u, r_u32(object + 12u) | 0x20u);
            w_u32(object + 0x10u, r_u32(object + 0x10u) & 0xFFFFFFEFu);
        }
        if (r_u32(state + 0x70u)) handled = (sint32)level_sub_8007F1E0(object, state, controller);
        if (!handled) { local = player_axis(controller, 0u); w_u32(object + 0x200u, 0u - local); }
        local = player_axis(controller, 1u); w_u32(object + 0x218u, local);
    } else {
        if (!(r_u32(state + 4u) & 0x20u)) {
            position_x = r_u32(object + 0x20Cu); position_y = r_u32(object + 0x210u); position_z = r_u32(object + 0x214u);
            w_u32(state + 0x90u, position_x); w_u32(state + 0x94u, position_y); w_u32(state + 0x98u, position_z);
            object_flags = r_u32(object + 12u); value = r_u32(object + 0x10u);
            w_u32(object + 12u, object_flags & 0xFFFFFFDFu); w_u32(object + 0x10u, value | 0x10u);
        }
        w_u32(object + 0x200u, 0u); local = player_axis(controller, 1u);
        position_x = r_u32(state + 0x90u); current = r_u32(object + 0x20Cu); value = r_u32(object + 0x1F0u);
        w_u32(object + 0x1F0u, value + position_x - current);
        position_y = r_u32(state + 0x94u); position_z = r_u32(object + 0x214u);
        w_u32(object + 0x1F4u, 0u); w_u32(object + 0x210u, position_y);
        current = r_u32(state + 0x98u); value = r_u32(object + 0x1F8u);
        w_u32(object + 0x1F8u, value + current - position_z);
        value = (uint32)((sint32)(local * 2u + r_u32(state + 0x9Cu) * 3u) >> 2);
        w_u32(object + 0x218u, value); w_u32(state + 0x9Cu, value);
    }
    mode = r_u32(state + 0x1C8u);
    if (mode < 2u) {
        if (mode != r_u32(state + 0x1CCu)) {
            flags = r_u32(state); w_u32(state + 0x188u, 0u); w_u32(state, flags & 0x7FEFFFFFu);
            w_u32(object + 0x238u, 0u); w_u32(state + 0x17Cu, 0u); w_u32(object + 0x234u, 0u);
        }
        if (level_sub_8007570C(controller, 7u)) level_sub_8007F084(object, state, controller);
        else {
            divisor = (sint32)level_sub_800759EC(controller, 3u);
            local = player_precision(state, player_axis(controller, 3u));
            accumulator = r_u32(state + 0x188u) + (uint32)((sint32)local >> 3);
            quotient = (uint32)player_divide(accumulator << 8, divisor); w_u32(state + 0x188u, accumulator);
            absolute = sub_8001573C((uint32)(sint32)(sint16)quotient);
            limit = (sint16)r_u16(state + 0xB4u);
            limit_raw = r_u16(state + 0xB4u);
            if ((sint32)limit < (sint32)absolute) {
                if ((sint32)r_u32(state + 0x188u) > 0) {
                    product = (uint32)(sint32)(sint16)r_u16(state + 0xB4u) * (uint32)divisor;
                    w_u16(state + 0x190u, (uint16)(limit_raw + 0x100u));
                } else {
                    product = 0u - (uint32)(sint32)(sint16)r_u16(state + 0xB4u) * (uint32)divisor;
                    w_u16(state + 0x190u, (uint16)(0x100u - limit_raw));
                }
                if ((sint32)product < 0) product += 0xFFu;
                w_u32(state + 0x188u, (uint32)((sint32)product >> 8));
                w_u32(state + 0x184u, r_u32(state + 0x184u) + local); w_u32(object + 0x22Cu, r_u32(object + 0x22Cu) + local);
            } else w_u16(state + 0x190u, (uint16)(quotient + 0x100u));
            divisor = (sint32)level_sub_800759EC(controller, 2u);
            local = level_sub_80075A30(controller, 2u, 1u);
            if (!local && r_u8(0x80093B78u + controller)) {
                local = sub_80075FB4(controller, 2u, 1u);
                if (!local) local = level_sub_80076008(controller, 0u, 2u, 1u);
            }
            local = player_precision(state, local); accumulator = r_u32(state + 0x17Cu) + (uint32)((sint32)local >> 3);
            w_u32(state + 0x17Cu, accumulator); quotient = (uint32)player_divide(accumulator * 120u, divisor);
            local = (uint32)((sint32)local >> 1); absolute = sub_8001573C((uint32)(sint32)(sint16)quotient);
            limit = (sint16)r_u16(state + 0xB6u);
            limit_raw = r_u16(state + 0xB6u);
            if ((sint32)limit < (sint32)absolute) {
                if ((sint32)r_u32(state + 0x17Cu) > 0) {
                    product = (uint32)(sint32)(sint16)r_u16(state + 0xB6u) * (uint32)divisor;
                    w_u16(state + 0x192u, (uint16)(limit_raw + 0x83u));
                } else {
                    product = 0u - (uint32)(sint32)(sint16)r_u16(state + 0xB6u) * (uint32)divisor;
                    w_u16(state + 0x192u, (uint16)(0x83u - limit_raw));
                }
                /* original signed multiply-high sequence divides the wrapped product by 120 */
                w_u32(state + 0x17Cu, (uint32)((sint32)product / 120));
                w_u32(state + 0x178u, r_u32(state + 0x178u) - local);
                value = r_u32(object + 0x228u) - local; w_u32(object + 0x228u, value); current = r_u32(state + 0x178u);
                if ((sint32)current > 0x2AA0000) {
                    w_u32(object + 0x228u, value + 0x2AA0000u - current); w_u32(state + 0x178u, 0x2AA0000u);
                    current = r_u32(state + 0x178u);
                }
                if ((sint32)current < -0x2AA0000) {
                    w_u32(object + 0x228u, r_u32(object + 0x228u) - 0x2AA0000u - current); w_u32(state + 0x178u, 0xFD560000u);
                }
                level_sub_8007BADC(object, state, camera);
            } else w_u16(state + 0x192u, (uint16)(quotient + 0x83u));
        }
        level_sub_8007E034(object, state); w_u32(state + 0x1CCu, mode); return;
    }
    if (mode != r_u32(state + 0x1CCu)) {
        flags = r_u32(state); w_u32(state + 0x188u, 0u); w_u32(state, flags & 0x7FEFFFFFu);
        w_u32(object + 0x238u, 0u); w_u32(state + 0x17Cu, 0u); w_u32(object + 0x234u, 0u);
        w_u16(state + 0x190u, mode == 5u ? 0x10Eu : 0x100u); w_u16(state + 0x192u, mode == 5u ? 0x73u : 0x83u);
    }
    local = player_scaled_axis(state, player_axis(controller, 3u));
    if (local + 0x10000u <= 0x20000u) value = (uint32)((sint32)(r_u32(state + 0x188u) + 1u) >> 4);
    else value = (uint32)((sint32)(r_u32(state + 0x188u) * 3u + local) >> 2);
    w_u32(state + 0x188u, value); w_u32(state + 0x184u, r_u32(state + 0x184u) + local);
    control_mode = (sint32)level_sub_800760AC(controller);
    if (control_mode == 1) {
        if (level_sub_8007570C(controller, 7u)) goto recenter;
        goto pitch_axis;
    }
    if (control_mode == 0) {
        if (level_sub_80075778(controller, 7u)) w_u32(state, r_u32(state) ^ 0x10u);
        if (!(r_u32(state) & 0x10u)) {
            local = level_sub_80075A30(controller, 2u, 1u);
            if (!local && r_u8(0x80093B78u + controller)) {
                local = sub_80075FB4(controller, 2u, 1u);
                if (!local && (r_u32(state) & 0x20u)) local = level_sub_80076008(controller, 0u, 2u, 1u);
            }
            w_u32(state + 0x178u, (uint32)((sint32)(r_u32(state + 0x178u) * 3u - local) >> 2));
        }
        goto finish_look;
    }
    if (control_mode != 2) goto finish_look;
    if (level_sub_80075778(controller, 7u)) w_u32(state, r_u32(state) ^ 0x10u);
    flags = r_u32(state);
    if (flags & 0x10u) goto finish_look;
    if (!(flags & 0x20u)) goto recenter;
pitch_axis:
    local = level_sub_80075A30(controller, 2u, 1u);
    if (!local && r_u8(0x80093B78u + controller)) {
        local = sub_80075FB4(controller, 2u, 1u);
        if (!local && (control_mode == 2 || (r_u32(state) & 0x20u))) local = level_sub_80076008(controller, 0u, 2u, 1u);
    }
    local = player_scaled_axis(state, local);
    if (local) {
        local = r_u32(state + 0x178u) - (uint32)((sint32)local >> 1);
        if ((sint32)local > 0x2AA0000) local = 0x2AA0000u;
        if ((sint32)local < -0x2AA0000) local = 0xFD560000u;
        w_u32(state + 0x178u, local);
    }
    goto finish_look;
recenter:
    absolute = sub_8001DB60((uint32)((sint32)r_u32(state + 0x178u) >> 2));
    value = r_u32(state + 0x178u);
    if ((sint32)absolute > 0x27FFFF) value = (uint32)((sint32)(value * 7u + 1u) >> 3);
    else value = (uint32)((sint32)(value * 3u + 1u) >> 2);
    w_u32(state + 0x178u, value);
finish_look:
    if (mode - 7u < 2u) level_sub_8007E034(object, state);
    else { w_u32(object + 0x228u, r_u32(state + 0x178u)); w_u32(object + 0x22Cu, r_u32(state + 0x184u)); }
    level_sub_8007BADC(object, state, camera); w_u32(state + 0x1CCu, mode);
}

uint32 level_sub_8007570C(uint32 controller, uint32 action)
{
    uint32 offset = (controller * 9u + action) * 4u;
    uint32 required, buttons, excluded;
    FUNCTION_MARKER(0x8007570Cu, "LEVEL.BIN");
    required = r_u32(0x800B7790u + offset);
    buttons = r_u32(0x80093B7Cu + controller * 4u);
    excluded = r_u32(0x800B77E0u + offset);
    return (buttons & required) == required && (!excluded || (buttons & excluded) != excluded);
}

uint32 level_sub_80075778(uint32 controller, uint32 action)
{
    uint32 offset = (controller * 9u + action) * 4u;
    uint32 required, buttons, excluded, matched;
    FUNCTION_MARKER(0x80075778u, "LEVEL.BIN");
    required = r_u32(0x800B7790u + offset);
    buttons = r_u32(0x80093B7Cu + controller * 4u);
    excluded = r_u32(0x800B77E0u + offset); matched = buttons & required;
    if (matched != required || (r_u32(0x80093B84u + controller * 4u) & matched) == matched) return 0u;
    return !excluded || (buttons & excluded) != excluded;
}

void level_sub_80075118(uint32 object)
{
    FUNCTION_MARKER(0x80075118u, "LEVEL.BIN");
    w_u32(object + 0x284u, 0u);
}

void level_sub_8007A6B0(uint32 object)
{
    uint32 state, controller, flags, value, camera, current, target, delta, previous, index, kind;
    uint32 changed, selection, camera_y, camera_other_y, fixed, camera_first, camera_second;
    sint16 animation;
    FUNCTION_MARKER(0x8007A6B0u, "LEVEL.BIN");
    state = r_u32(object + 0x388u); controller = r_u8(state + 0x152u);
    value = r_s8(state + 0x153u); previous = r_s8(0x80093B78u + controller);
    if (value != previous)
        level_sub_8007A050(object, state, controller);
    if ((sint32)r_u32(object + 0x210u) > 0x13880000) {
        sub_8004AC58(object, 0x27100000u, 0u);
        draft_missing_call(0x80015B28u, 0x8003D03Cu);
    }
    if (r_u32(object + 0x38u) & 0x4000u) {
        level_sub_80079D10(object, controller, r_u32(state + 0x1C0u));
        goto finish;
    }
    if (!r_u32(object + 0x284u)) w_u32(state, r_u32(state) & 0xFFDFFF9Fu);
    else {
        value = level_sub_8005CBA8(3u, object);
        if (value & 2u) w_u32(object + 0x38u, r_u32(object + 0x38u) | 2u);
        if (!r_u32(object + 0x284u) || !level_sub_8007570C(controller, 8u))
            w_u32(state, r_u32(state) & 0xFFDFFF9Fu);
        else {
            flags = r_u32(state); kind = r_u8(state + 0x55u); w_u32(state, flags | 0x20u);
            if (kind == 5u) {
                w_u32(state, (flags & 0xFFDFFFFFu) | 0x160u); w_u32(state + 0xA8u, 0x98Fu);
            } else if ((flags & 0x400000u) && r_s16(0x80093668u + r_u8(state + 0x55u) * 0x44u)) {
                w_u32(state, (flags & 0xFFFFFFBFu) | 0x200020u); w_u32(state + 0xA8u, 0x1DBu);
            }
        }
    }
    value = level_sub_8007BA20(object, state); w_u32(state + 0x1C8u, value);
    animation = r_s16(object + 0x11Eu);
    if (animation == 2) flags = r_u32(state) | 0x800000u;
    else {
        value = r_u32(state + 0x48u);
        flags = r_u32(state);
        if (animation == 9 || animation == 10 || animation == 13 || animation == 16 ||
            (animation == 8 && (sint32)value > 0)) flags |= 0x800000u;
        else flags &= 0xFF7FFFFFu;
    }
    w_u32(state, flags);
    if (!r_u32(state + 0x13Cu) && !r_u32(state + 0x124u) && level_sub_80075778(controller, 2u))
        level_sub_80080380(object, state);
    changed = level_sub_8005CBA8(0x11u, object);
    if (changed) {
        selection = level_sub_8007A290(object);
        sub_8005C97C(object, 0x11u, 0u);
        index = (sint8)selection;
        w_u8(state + 0x54u, selection);
    } else index = r_s8(state + 0x54u);
    kind = r_u8(0x8009E878u + index);
    if ((kind == 3u || kind == 10u) && !r_u16(state + index * 2u + 0x66u) && !r_u16(state + index * 2u + 0x56u)) {
        selection = level_sub_8007A290(object); w_u8(state + 0x54u, selection);
        changed = 1u;
    }
    if (changed) level_sub_8007DD4C(object);
    if (level_sub_80075778(controller, 5u)) {
        level_sub_80084670(object);
        if (!r_u32(state + 0x13Cu) && !(r_u16(0x8009366Au + r_u8(0x8009E878u + r_s8(state + 0x54u)) * 0x44u) & 1u) &&
            !level_sub_800460F4(object)) sub_8005C97C(object, 0x10u, 1u);
    }
    value = r_u32(state + 0x4Cu); previous = r_u32(state + 0x50u);
    value += previous; w_u32(state + 0x4Cu, value);
    if ((sint32)value > 0xF0000) w_u32(state + 0x4Cu, 0xF0000u);
    value = r_u32(state + 0x4Cu);
    w_u32(state + 0x4Cu, (sint32)value > 0 ? value - 0x7FFFu : ((sint32)value < -0x2000 ? value + 0x1FFFu : 0u));
    value = r_u32(state + 0x50u); w_u32(state + 0x50u, (sint32)value > 0x2000 ? value - 0x2000u : 0u);
    w_u32(state, r_u32(state) & 0xFFFBFFFFu);
    kind = r_u8(state + 0x55u);
    if (kind == 3u || kind == 10u) {
        value = r_u32(state + 0x48u);
        if ((sint32)value > 0) {
            w_u32(state + 0x48u, value - 1u); w_u32(state + 0x128u, 0u);
        } else if (!r_u32(state + 0x124u)) {
            value = level_sub_8007570C(controller, 0u);
            if (value) {
                if (!r_u32(state + 0x128u)) w_u32(state + 0x11Cu, 0u);
                else {
                    previous = r_u32(state + 0x11Cu);
                    if ((sint32)previous < 30) w_u32(state + 0x11Cu, previous + 1u);
                }
            } else if (r_u32(state + 0x128u)) w_u32(object + 0x3Cu, r_u32(object + 0x3Cu) | 2u);
            w_u32(state + 0x128u, value);
        }
    } else {
        value = r_u32(state + 0x48u);
        if ((sint32)value > 0) w_u32(state + 0x48u, value - 1u);
        else {
            value = (sint32)r_u32(state + 0x44u) > 0 ? level_sub_8007570C(controller, 0u) : level_sub_80075778(controller, 0u);
            if (value) w_u32(object + 0x3Cu, r_u32(object + 0x3Cu) | 2u);
        }
    }
    if (!(r_u32(state) & 0x20u) && r_u32(object + 0x284u) && level_sub_80075778(controller, 1u) && !(r_u32(state) & 2u)) {
        level_sub_80075118(object); w_u32(object + 0x21Cu, 0xFFE60000u);
        if (r_u32(state) & 0x10000000u) w_u32(object + 0x21Cu, 0xFFF98000u);
    }
    camera = r_u32(r_u32(0x8009D638u) + 0x388u);
    if (level_sub_80075778(controller, 3u)) {
        flags = r_u32(state);
        if (!(flags & 2u)) {
            w_u32(state, flags | 2u);
            if (r_u32(0x800939F4u) == 5u && r_u32(0x800939F8u) == 4u) w_u32(state + 0x3Cu, 0xFFFFFF6Au);
            else {
                value = r_u32(0x800AA168u); w_u32(state + 0x3Cu, 0xFFFFFFB0u);
                if ((sint32)value < 300) w_u32(0x800AA168u, 300u);
                if (!r_u32(0x8009E830u)) {
                    if ((sint32)r_u32(0x800AA164u) < 2) w_u32(0x800AA164u, 2u);
                    w_u32(0x8009E830u, 1u);
                }
            }
        } else if (!(r_u32(object + 0x10u) & 0x800u)) level_sub_80079718(object, (sint32)controller);
    }
    current = r_u32(camera + 0x94u); target = r_u32(state + 0x3Cu);
    if (current == target) {
        if ((r_u32(state) & 2u) && sub_8006D8AC(object + 0x2Cu)) {
            w_u32(object + 0x2D4u, 0x500000u); w_u16(object + 0x2DAu, 0u);
        }
    } else {
        if ((sint32)(target + 0x12u) < (sint32)current) delta = (uint32)-20;
        else if ((sint32)current < (sint32)(target - 0x12u)) delta = 20u;
        else if ((r_u32(state) & 2u) && (r_u32(object + 0x200u) || r_u32(object + 0x218u) || r_u32(object + 0x238u)))
        {
            current = r_u32(camera + 0x94u); target = r_u32(state + 0x3Cu);
            delta = current - target;
        } else {
            target = r_u32(state + 0x3Cu); current = r_u32(camera + 0x94u);
            delta = target - current;
        }
        camera_y = r_u32(camera + 0x94u); camera_other_y = r_u32(camera + 0x98u);
        camera_y += delta; w_u32(camera + 0x94u, camera_y); fixed = camera_y << 16;
        w_u32(camera + 0x98u, camera_other_y + delta); camera_first = r_u32(camera + 0x1Cu);
        w_u32(camera + 0x4Cu, fixed); w_u32(camera + 0x58u, fixed); camera_second = r_u32(camera + 0x28u);
        w_u32(camera + 0x1Cu, camera_first + (delta << 16)); current = r_u32(camera + 0x94u);
        w_u32(camera + 0x28u, camera_second + (delta << 16));
        if (current == r_u32(state + 0x3Cu) && (r_u32(state) & 2u)) level_sub_800798AC(object, controller);
    }
    if (r_u32(state + 0x70u) && (r_u32(state) & 2u)) level_sub_80079718(object, (sint32)controller);
    level_sub_8007F300(object, controller);
    if (!r_u32(state + 0x70u)) w_u32(object + 12u, r_u32(object + 12u) | 0x20u);
    if (!(r_u32(state) & 0x20u) && (r_u32(object + 0x200u) || r_u32(object + 0x218u))) {
        sub_8005C97C(object, 2u, 1u); w_u32(object + 0x3Cu, r_u32(object + 0x3Cu) | 0x40u);
    } else {
        sub_8005C97C(object, 2u, 0u); w_u32(object + 0x3Cu, r_u32(object + 0x3Cu) | 0x80u);
    }
    index = r_s8(state + 0x54u); kind = r_u8(0x8009E878u + index);
    if (!(r_u16(0x8009366Au + kind * 0x44u) & 1u) && !r_u16(state + index * 2u + 0x66u) &&
        (sint32)r_u32(state + 0x48u) <= 0 && r_u16(state + index * 2u + 0x56u)) level_sub_800460F4(object);
    value = r_u32(state + 0x38u);
    if (value) {
        --value; w_u32(state + 0x38u, value);
        if (value) sub_8004C64C(object, 0xFFFFu, 8, 0, 0);
        else sub_8004C64C(object, 0xFFFFu, -1, -1, -1);
    } else if ((r_u32(r_u32(object + 0x114u)) & 8u) && !r_u16(r_u32(object + 0x100u) + 0x5Eu)) {
        w_u32(state + 0x38u, 4u); sub_8004C64C(object, 0xFFFFu, 8, 0, 0);
    }
    if (r_u16(state + 0x154u)) {
        if (r_u32(state) & 2u) w_u16(state + 0x154u, 0u);
        else {
            value = r_u32(object + 0x218u); previous = r_u32(object + 0x1F0u);
            previous -= (uint32)((sint32)value >> 2);
            value = r_u32(object + 0x21Cu); w_u32(object + 0x1F0u, previous);
            previous = r_u32(object + 0x1F4u); previous -= (uint32)((sint32)value >> 2);
            value = r_u32(object + 0x220u); w_u32(object + 0x1F4u, previous);
            previous = r_u32(object + 0x1F8u); previous -= (uint32)((sint32)value >> 2);
            value = r_u32(object + 0x1F0u); w_u32(object + 0x1F8u, previous);
            delta = r_u32(state + 0x80u); w_u32(object + 0x1F0u, value + delta);
            value = r_u32(object + 0x1F4u); delta = r_u32(state + 0x84u);
            w_u32(object + 0x1F4u, value + delta);
            value = r_u32(object + 0x1F8u); delta = r_u32(state + 0x88u);
            w_u32(object + 0x1F8u, value + delta);
            if (!(r_u16(state + 0x154u) & 1u)) {
                value = r_u32(object + 0x24Cu); previous = r_u32(object + 0x254u);
                w_u32(object + 0x24Cu, (uint32)((sint32)value >> 1));
                value = r_u32(object + 0x250u);
                w_u32(object + 0x254u, (uint32)((sint32)previous >> 1));
                w_u32(object + 0x250u, (uint32)((sint32)value >> 1));
            }
            w_u16(state + 0x154u, (uint16)(r_u16(state + 0x154u) - 1u));
        }
    }
    if (r_u32(state) & 0x200040u) {
        current = r_u32(state + 0xA4u); target = r_u32(state + 0xA8u);
        if (current < target) {
            value = r_u32(state + 0xACu);
            if (value < 0x40u) w_u32(state + 0xACu, value + 2u);
            current = r_u32(state + 0xA4u); delta = r_u32(state + 0xACu); target = r_u32(0x800AA168u);
            w_u32(state + 0xA4u, current + delta); w_u32(0x800AA168u, target + delta);
        }
    } else {
        w_u32(state + 0xA4u, 400u); w_u32(0x800AA168u, (r_u32(r_u32(object + 0x388u)) & 2u) ? 300u : 250u);
        w_u32(state, r_u32(state) & 0xFFFFFEFFu);
    }
    if (r_u32(state + 0xA4u) == 400u) w_u32(state + 0xACu, 1u);
finish:
    level_sub_8003FBFC(object);
    if ((sint32)r_u32(object + 0x288u) < 0) {
        w_u32(object + 0x288u, 1u); w_u32(object + 0x28Cu, 1u); w_u32(object + 0x22Cu, r_u32(object + 0x22Cu) + 0x08000000u);
    }
    level_sub_8003F8F0(object); flags = r_u32(state); previous = r_u32(state + 0x70u); w_u32(state + 4u, flags);
    if (previous) { w_u32(state + 0x74u, previous); w_u32(state + 0x70u, 0u); }
    else if (r_u32(state + 0x74u)) { w_u32(object + 0x21Cu, 0u); w_u32(state + 0x74u, 0u); }
    w_u32(state + 0x8Cu, r_u32(object + 0x284u)); w_u32(state, r_u32(state) & 0xFFFFF1FFu);
}

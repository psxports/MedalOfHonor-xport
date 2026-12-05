#include <string.h>
#include "game_level2p_signatures.h"
#include "xport_trace.h"
#include "psx.h"
#include "batch.h"

void quad_matrix_native(uint32 matrix)
{
    uint32 a, b, c;
    a = r_u32(matrix); b = r_u32(matrix + 4); xport_gte_write_control(0, a); xport_gte_write_control(1, b);
    a = r_u32(matrix + 8); b = r_u32(matrix + 12); c = r_u32(matrix + 16);
    xport_gte_write_control(2, a); xport_gte_write_control(3, b); xport_gte_write_control(4, c);
}

void quad_axis_native(uint32 scalar, uint32 axis, uint32 output)
{
    uint32 a, b, c;
    xport_gte_write_data(8, scalar); a = r_u16(axis); b = r_u16(axis + 2); c = r_u16(axis + 4);
    xport_gte_write_data(9, a); xport_gte_write_data(10, b); xport_gte_write_data(11, c); xport_gte_execute(0x198003D);
    a = xport_gte_read_data(9); b = xport_gte_read_data(10); c = xport_gte_read_data(11);
    w_u16(output, a); w_u16(output + 2, b); w_u16(output + 4, c);
}

void quad_axis_sum_native(uint32 output)
{
    uint32 x, y, z, a, b, c;
    x = r_u16(output); a = r_u16(0x1F8001FC); b = r_u16(0x1F8001FE); c = r_u16(0x1F800200);
    w_u16(output, x + a); y = r_u16(output + 2); z = r_u16(output + 4);
    w_u16(output + 2, y + b); w_u16(output + 4, z + c);
}

uint32 effect_quad_refs_native(uint32 image, XportMemoryRef position, uint32 scale, uint32 angle, XportMemoryRef color, XportMemoryRef texture, uint32 scene, uint32 packet, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered)
{
    MATRIX matrix;
    VECTOR scale_vector = {0};
    SVECTOR edge_first = {0}, edge_second = {0};
    PsxGteContext context;
    sint16 component;
    const uint8 *texture_bytes = (const uint8 *)texture.host_pointer;
    uint32 table, value, a, b, c, u, v, offset, depth, page, first, second, slot, result = 0;
    sint32 x, y, z, x_second, y_first, y_second, sx, sy, dx_first, dx_second, dy_first, dy_second;
    period &= 0xFF;
    if (!packet) return 0;
    if (image > 1) draft_fail_fast("Unknown native effect image", image);
    if (texture.kind == XPORT_MEMORY_REF_HOST && (!texture_bytes || texture_bytes[0x15] != 1))
        draft_fail_fast("Native effect texture requires the readonly single-frame descriptor", image);
    table = r_u32(scene + 0x2218);
    value = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u16(texture.guest_address + 2) : (texture_bytes[2] | (texture_bytes[3] << 8)));
    if (centered) value >>= 1;
    edge_second.vx = value;
    edge_first.vx = value;
    value = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u16(texture.guest_address + 4) : (texture_bytes[4] | (texture_bytes[5] << 8)));
    if (centered) value >>= 1;
    edge_second.vy = value;
    edge_first.vy = centered ? 0 - value : 0;
    scale_vector.vx = scale;
    scale_vector.vy = vertical_scale ? vertical_scale : scale;
    /* define private SDK object bytes without recreating a guest frame */
    memset(&matrix, 0, sizeof(matrix));
    matrix.m[2][2] = 0x1000;
    matrix.m[1][1] = 0x1000;
    matrix.m[0][0] = 0x1000;
    /* original scalar rotation does not alter GTE state */
    psx_gte_save_context(&context);
    RotMatrixZ(angle, &matrix);
    psx_gte_restore_context(&context);
    ScaleMatrix(&matrix, &scale_vector);
    SetRotMatrix(&matrix);
    xport_gte_write_data(0, (uint16)edge_first.vx | ((uint32)(uint16)edge_first.vy << 16));
    xport_gte_write_data(1, edge_first.vz);
    xport_gte_execute(0x486012);
    draft_missing_call(0x8001B9F8, packet);
    edge_first.vx = xport_gte_read_data(9);
    edge_first.vy = xport_gte_read_data(10);
    edge_first.vz = xport_gte_read_data(11);
    xport_gte_write_data(0, (uint16)edge_second.vx | ((uint32)(uint16)edge_second.vy << 16));
    xport_gte_write_data(1, edge_second.vz);
    xport_gte_execute(0x486012);
    value = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x14) : texture_bytes[0x14]);
    if (value) draft_missing_call(0x8001BA38, packet, 1);
    edge_second.vx = xport_gte_read_data(9);
    edge_second.vy = xport_gte_read_data(10);
    edge_second.vz = xport_gte_read_data(11);
    y_first = edge_first.vy * 1536 / 960;
    y_second = edge_second.vy * 1536 / 960;
    x_second = edge_second.vx;
    quad_axis_native(edge_first.vx, scene + 0x21E4, 0x1F8001EC); quad_axis_native(y_first, scene + 0x21EA, 0x1F8001FC);
    quad_axis_sum_native(0x1F8001EC);
    quad_axis_native(x_second, scene + 0x21E4, 0x1F8001F4); quad_axis_native(y_second, scene + 0x21EA, 0x1F8001FC);
    quad_axis_sum_native(0x1F8001F4);
    if (position.kind == XPORT_MEMORY_REF_GUEST)
    {
        x = r_s16(position.guest_address + 2);
        y = r_s16(position.guest_address + 6);
        z = r_s16(position.guest_address + 10);
    }
    else
    {
        memcpy(&component, (uint8 *)position.host_pointer + 2, sizeof(component)); x = component;
        memcpy(&component, (uint8 *)position.host_pointer + 6, sizeof(component)); y = component;
        memcpy(&component, (uint8 *)position.host_pointer + 10, sizeof(component)); z = component;
    }
    w_u16(0x1F8001CC, x); w_u16(0x1F8001CE, y); w_u16(0x1F8001D0, z);
    a = r_u16(0x1F8001EC); b = r_u16(0x1F8001EE); w_u16(0x1F8001EC, a + x);
    a = r_u16(0x1F8001F0); w_u16(0x1F8001EE, b + y); b = r_u16(0x1F8001F4); w_u16(0x1F8001F0, a + z);
    a = r_u16(0x1F8001F6); w_u16(0x1F8001F4, b + x); b = r_u16(0x1F8001F8);
    w_u16(0x1F8001F6, a + y); w_u16(0x1F8001F8, b + z);
    quad_matrix_native(scene + 0x21E4);
    a = r_u32(scene + 0x21F8); b = r_u32(scene + 0x21FC); xport_gte_write_control(5, a); c = r_u32(scene + 0x2200);
    xport_gte_write_control(6, b); xport_gte_write_control(7, c);
    a = r_u32(0x1F8001CC); xport_gte_write_data(0, a); a = r_u32(0x1F8001D0); xport_gte_write_data(1, a);
    a = r_u32(0x1F8001EC); xport_gte_write_data(2, a); a = r_u32(0x1F8001F0); xport_gte_write_data(3, a);
    a = r_u32(0x1F8001F4); xport_gte_write_data(4, a); a = r_u32(0x1F8001F8); xport_gte_write_data(5, a); xport_gte_execute(0x280030);
    value = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x15) : texture_bytes[0x15]);
    if (value >= 2) {
        a = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x16) : texture_bytes[0x16]); b = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u16(texture.guest_address + 10) : (texture_bytes[10] | (texture_bytes[11] << 8))); c = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u16(texture.guest_address + 6) : (texture_bytes[6] | (texture_bytes[7] << 8))); u = ((c + a * b) & 0x3F) << 2; w_u8(packet + 12, u);
        v = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 8) : texture_bytes[8]); w_u8(packet + 13, v); offset = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x10) : texture_bytes[0x10]); w_u8(packet + 20, offset + u);
        v = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 8) : texture_bytes[8]); w_u8(packet + 28, u); w_u8(packet + 21, v);
        v = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 8) : texture_bytes[8]); offset = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x12) : texture_bytes[0x12]); w_u8(packet + 29, v + offset);
        offset = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x10) : texture_bytes[0x10]); w_u8(packet + 36, offset + u);
    } else {
        u = ((texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 6) : texture_bytes[6]) & 0x3F) << 2; w_u8(packet + 12, u); v = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 8) : texture_bytes[8]); w_u8(packet + 13, v);
        u = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 6) : texture_bytes[6]); offset = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x10) : texture_bytes[0x10]); w_u8(packet + 20, offset + ((u & 0x3F) << 2));
        v = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 8) : texture_bytes[8]); w_u8(packet + 21, v); u = ((texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 6) : texture_bytes[6]) & 0x3F) << 2; w_u8(packet + 28, u);
        v = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 8) : texture_bytes[8]); offset = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x12) : texture_bytes[0x12]); w_u8(packet + 29, v + offset);
        u = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 6) : texture_bytes[6]); offset = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x10) : texture_bytes[0x10]); w_u8(packet + 36, offset + ((u & 0x3F) << 2));
    }
    v = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 8) : texture_bytes[8]); offset = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x12) : texture_bytes[0x12]); w_u8(packet + 37, v + offset);
    a = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u16(texture.guest_address + 12) : (texture_bytes[12] | (texture_bytes[13] << 8))); b = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u16(texture.guest_address + 14) : (texture_bytes[14] | (texture_bytes[15] << 8))); value = draft_missing_call(0x8001BA18, a, b); w_u16(packet + 14, value);
    value = xport_gte_read_control(31);
    if ((sint32)value >= 0) {
        value = xport_gte_read_data(19); w_u32(0x1F800198, value); depth = r_u32(0x1F800198); depth -= depth_bias + 128; w_u32(0x1F800198, depth);
        value = xport_gte_read_data(12); w_u32(0x1F8001BC, value); value = xport_gte_read_data(13); w_u32(0x1F8001C0, value);
        value = xport_gte_read_data(14); w_u32(0x1F8001C4, value); depth = r_u32(0x1F800198);
        if ((sint32)depth >= 0) {
            if ((depth >> 4) >= 512) w_u32(0x1F800198, 0x1FD0);
            value = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x14) : texture_bytes[0x14]); value = value ? value - 1 : 1;
            a = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u16(texture.guest_address + 8) : (texture_bytes[8] | (texture_bytes[9] << 8))); b = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u16(texture.guest_address + 6) : (texture_bytes[6] | (texture_bytes[7] << 8)));
            page = ((value & 3) << 5) | ((a & 0x100) >> 4) | ((b & 0x3C0) >> 6) | ((a & 0x200) << 2); w_u16(packet + 22, page);
            value = (color.kind == XPORT_MEMORY_REF_GUEST ? r_u8(color.guest_address + 0) : ((uint8 *)color.host_pointer)[0]); dx_first = r_s16(0x1F8001C0); sx = r_s16(0x1F8001BC);
            dx_second = r_s16(0x1F8001C4); dy_first = r_s16(0x1F8001C2); sy = r_s16(0x1F8001BE);
            dy_second = r_s16(0x1F8001C6);
            dx_first -= sx; dx_second -= sx; w_u8(packet + 4, value); value = (color.kind == XPORT_MEMORY_REF_GUEST ? r_u8(color.guest_address + 1) : ((uint8 *)color.host_pointer)[1]); w_u8(packet + 5, value);
            value = (color.kind == XPORT_MEMORY_REF_GUEST ? r_u8(color.guest_address + 2) : ((uint8 *)color.host_pointer)[2]); dy_first -= sy; w_u8(packet + 6, value); dy_second -= sy;
            if (centered) {
                value = r_u16(0x1F8001BC); w_u16(packet + 8, value + dx_first); value = r_u16(0x1F8001BE); w_u16(packet + 10, value + dy_first);
                value = r_u16(0x1F8001BC); w_u16(packet + 16, value + dx_second); value = r_u16(0x1F8001BE); w_u16(packet + 18, value + dy_second);
                value = r_u16(0x1F8001BC); w_u16(packet + 24, value - dx_second); value = r_u16(0x1F8001BE); w_u16(packet + 26, value - dy_second);
                value = r_u16(0x1F8001BC); w_u16(packet + 32, value - dx_first); value = r_u16(0x1F8001BE); w_u16(packet + 34, value - dy_first);
            } else {
                value = r_u16(0x1F8001BC); w_u16(packet + 8, value); value = r_u16(0x1F8001BE); w_u16(packet + 10, value);
                value = r_u16(0x1F8001BC); w_u16(packet + 16, value + dx_first); value = r_u16(0x1F8001BE); w_u16(packet + 18, value);
                value = r_u16(0x1F8001BC); w_u16(packet + 24, value); value = r_u16(0x1F8001BE); w_u16(packet + 26, value + dy_second);
                value = r_u16(0x1F8001BC); w_u16(packet + 32, value + dx_second); value = r_u16(0x1F8001BE); w_u16(packet + 34, value + dy_second);
            }
            depth = r_u32(0x1F800198); first = r_u32(packet); slot = table + ((uint32)((sint32)depth >> 4) << 2); second = r_u32(slot);
            w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF)); depth = r_u32(0x1F800198); result = 1;
            slot = table + ((uint32)((sint32)depth >> 4) << 2); second = r_u32(slot); w_u32(slot, (second & 0xFF000000) | (packet & 0xFFFFFF));
        }
    }
    value = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x15) : texture_bytes[0x15]);
    if (value >= 2) {
        value = r_u32(image ? 0x800968E8 : 0x8009A5E0);
        if (!value) {
            value = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x17) : texture_bytes[0x17]) + 1; w_u8(texture.guest_address + 0x17, value);
            if ((value & 0xFF) == period) {
                value = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x16) : texture_bytes[0x16]); a = (texture.kind == XPORT_MEMORY_REF_GUEST ? r_u8(texture.guest_address + 0x15) : texture_bytes[0x15]); w_u8(texture.guest_address + 0x17, 0); value += 1; w_u8(texture.guest_address + 0x16, value);
                if ((value & 0xFF) == a) w_u8(texture.guest_address + 0x16, 0);
            }
        }
    }
    return result;
}

uint32 level2p_effect_quad_native(XportMemoryRef position, uint32 scale, uint32 angle, XportMemoryRef color, uint32 texture, uint32 scene, uint32 packet, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered)
{
    return effect_quad_refs_native(1, position, scale, angle, color, xport_guest_ref(texture), scene,
        packet, period, depth_bias, vertical_scale, centered);
}

uint32 effect_quad_native_texture(uint32 position, uint32 scale, sint32 angle, const uint8 *color, const uint8 *texture, uint32 render, uint32 packet, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered)
{
    return effect_quad_refs_native(1, xport_guest_ref(position), scale, angle, xport_host_ref((void *)color),
        xport_host_ref((void *)texture), render, packet, period, depth_bias, vertical_scale, centered);
}


uint32 level2p_sub_80069270(uint32 position, uint32 scale, uint32 angle, uint32 color, uint32 texture, uint32 scene, uint32 packet, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered)
{
    FUNCTION_MARKER(0x80069270, "LEVEL2P.BIN");
    return level2p_effect_quad_native(xport_guest_ref(position), scale, angle, xport_guest_ref(color), texture, scene, packet, period, depth_bias, vertical_scale, centered);
}

static uint32 effect_owner_native(uint32 effect)
{
    uint32 handle = r_u32(effect + 0x18);
    return handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
}

void level2p_sub_80068F0C(uint32 effect, uint32 scene)
{
    uint8 color[3];
    SVECTOR point;
    MATRIX matrix;
    uint32 position[3], origin[3];
    uint32 value, angle, model, owner, primary, state, height, rotation, scale, bone, packet;
    uint32 handle;
    sint32 life;
    XportMemoryRef matrix_ref = xport_guest_ref(0);
    FUNCTION_MARKER(0x80068F0C, "LEVEL2P.BIN");
    life = r_s16(effect + 2);
    if (life <= 0)
    {
        w_u16(effect + 2, 0);
        return;
    }
    value = r_u8(effect + 2); color[0] = 0xFFFFFF80 - (value << 5);
    value = r_u8(effect + 2); color[1] = 0xFFFFFF80 - (value << 5);
    value = r_u8(effect + 2); color[2] = 0xFFFFFF80 - (value << 5);
    value = r_u32(0x800993FC);
    model = r_u32(effect + 0x1C);
    angle = ((value & 7) << 9) + (life << 7);
    if (model)
    {
        bone = r_u16(effect);
        level2p_model_point_native(model, bone, xport_host_ref(&point));
    }
    else
    {
        owner = effect_owner_native(effect);
        value = r_u32(owner + 12);
        if (value & 1)
        {
            owner = effect_owner_native(effect);
            state = r_u32(owner + 0x388);
            handle = r_u32(state + 0xA0);
            primary = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
            origin[0] = r_u32(primary + 0x20C);
            state = r_u32(primary + 0x388);
            height = r_u32(state + 0x94);
            value = r_u32(primary + 0x210);
            origin[1] = value - (height << 16);
            origin[2] = r_u32(primary + 0x214);
            owner = effect_owner_native(effect); rotation = owner + 0x228;
            owner = effect_owner_native(effect); scale = owner + 0x270;
            memset(&matrix, 0, sizeof(matrix));
            level2p_matrix_native(xport_host_ref(origin), rotation, scale, xport_host_ref(&matrix));
            matrix_ref = xport_host_ref(&matrix);
        }
        owner = effect_owner_native(effect);
        bone = r_u16(effect);
        model = r_u32(owner + 0x100);
        level2p_attachment_point_native(owner, model, bone, xport_host_ref(&point),
            xport_guest_ref(effect + 4), matrix_ref);
        /* TODO establish the gameplay invariant that guarantees a produced point */
        if (!model) draft_fail_fast("Effect owner has no point-producing model", 0x80068F0C);
    }
    position[0] = (uint32)point.vx << 16;
    position[2] = (uint32)point.vz << 16;
    position[1] = (uint32)point.vy << 16;
    value = r_u32(scene + 0x221C);
    packet = effect + 0x20 + value * 40;
    level2p_effect_quad_native(xport_host_ref(position), 0x800, angle, xport_host_ref(color), effect + 0x70,
        scene, packet, 0, 0, 0, 1);
    value = r_u16(effect + 2);
    w_u16(effect + 2, value - 1);
}

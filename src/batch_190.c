#include "batch.h"
#include <string.h>

/* provenance: status/decomp-audits/families/model-point-native-buffers.json */
void level_model_point_native(uint32 model, uint32 bone, XportMemoryRef output)
{
    MATRIX matrix;
    VECTOR transformed;
    sint32 flags;
    uint32 base, depth, value, saved, index, first, second;
    uint16 component;
    if (!model) return;
    bone <<= 3;
    base = r_u32(model + 0xC0);
    component = r_u16(base + bone);
    if (output.kind == XPORT_MEMORY_REF_GUEST) w_u16(output.guest_address, component);
    else memcpy(output.host_pointer, &component, sizeof(component));
    base = r_u32(model + 0xC0);
    depth = r_u32(0x8009D320);
    component = r_u16(base + bone + 2);
    if (output.kind == XPORT_MEMORY_REF_GUEST) w_u16(output.guest_address + 2, component);
    else memcpy((uint8 *)output.host_pointer + 2, &component, sizeof(component));
    base = r_u32(model + 0xC0);
    component = r_u16(base + bone + 4);
    saved = 0x8009D324 + depth;
    if (output.kind == XPORT_MEMORY_REF_GUEST) w_u16(output.guest_address + 4, component);
    else memcpy((uint8 *)output.host_pointer + 4, &component, sizeof(component));
    for (index = 0; index < 8; index += 2) {
        first = xport_gte_read_control(index);
        second = xport_gte_read_control(index + 1);
        w_u32(saved + index * 4, first);
        w_u32(saved + (index + 1) * 4, second);
    }
    value = r_u32(model + 8);
    w_u32(0x8009D320, depth + 32);
    if (value && (r_u32(model) & 1)) bone_install_controls(model + 0x74);
    else {
        memset(&matrix, 0, sizeof(matrix));
        level_matrix_native(xport_guest_ref(model + 0x3C), model + 0x60, model + 0x24, xport_host_ref(&matrix));
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
    }
    RotTrans(output.kind == XPORT_MEMORY_REF_GUEST ? (SVECTOR *)psx_addr(output.guest_address, sizeof(SVECTOR)) : (SVECTOR *)output.host_pointer, &transformed, &flags);
    depth = r_u32(0x8009D320) - 32;
    saved = 0x8009D324 + depth;
    second = r_u32(saved + 4);
    w_u32(0x8009D320, depth);
    first = r_u32(saved);
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    for (index = 2; index < 8; index += 2) {
        second = r_u32(saved + (index + 1) * 4);
        first = r_u32(saved + index * 4);
        xport_gte_write_control(index, first);
        xport_gte_write_control(index + 1, second);
    }
    component = transformed.vx;
    if (output.kind == XPORT_MEMORY_REF_GUEST) w_u16(output.guest_address, component);
    else memcpy(output.host_pointer, &component, sizeof(component));
    component = transformed.vy;
    if (output.kind == XPORT_MEMORY_REF_GUEST) w_u16(output.guest_address + 2, component);
    else memcpy((uint8 *)output.host_pointer + 2, &component, sizeof(component));
    component = transformed.vz;
    if (output.kind == XPORT_MEMORY_REF_GUEST) w_u16(output.guest_address + 4, component);
    else memcpy((uint8 *)output.host_pointer + 4, &component, sizeof(component));
}

uint32 sub_8008E38C(uint32 model, uint32 bone, uint32 output)
{
    FUNCTION_MARKER(0x8008E38C, "LEVEL.BIN");
    level_model_point_native(model, bone, xport_guest_ref(output));
    return output;
}

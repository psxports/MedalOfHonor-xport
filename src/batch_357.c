#include "batch.h"
#include <string.h>

/* full original 97-word MIPS and complete Ghidra used as the structural baseline */
uint32 sub_80083728(uint32 object, uint32 position, uint32 rotation, uint32 resource, uint32 kind)
{
    /* legacy repair: define every byte of the private descriptor, including its identity */
    uint32 geometry[25] = {0};
    uint8 *bytes = (uint8 *)geometry;
    uint32 model, identity, created;
    uint16 half;
    FUNCTION_MARKER(0x80083728, "LEVEL.BIN");
    model = r_u32(object + 0x1C); model = r_u32(model + 4);
    identity = r_u32(model + 0x7C);
    half = (uint16)kind; memcpy(bytes + 0x34, &half, sizeof(half));
    geometry[0x58 / 4] = 1;
    half = 150; memcpy(bytes + 0x5E, &half, sizeof(half));
    geometry[0x60 / 4] = identity;
    model = r_u32(object + 0x1C); model = r_u32(model + 4);
    bytes[0x5C] = r_u8(model + 0x62);
    if (identity == 0x08E34FAC || identity == 0x25C50BD4 || identity == 0x37C82DE4 ||
        identity == 0x6C8F8AA8 || identity == 0x933987E0 || identity == 0x96593A51) {
        half = r_s16(object + 0x20E); memcpy(bytes + 0x10, &half, sizeof(half));
        half = r_s16(object + 0x212); memcpy(bytes + 0x12, &half, sizeof(half));
        half = r_s16(object + 0x216);
        resource = 0xFFFFFFFF;
        memcpy(bytes + 0x14, &half, sizeof(half));
    } else {
        half = r_s16(position + 2); memcpy(bytes + 0x10, &half, sizeof(half));
        half = r_s16(position + 6); memcpy(bytes + 0x12, &half, sizeof(half));
        half = r_s16(position + 10); memcpy(bytes + 0x14, &half, sizeof(half));
        half = r_s16(rotation + 2); memcpy(bytes + 0x18, &half, sizeof(half));
        half = r_s16(rotation + 6); memcpy(bytes + 0x1A, &half, sizeof(half));
        half = r_s16(rotation + 10); memcpy(bytes + 0x1C, &half, sizeof(half));
    }
    identity = geometry[0x60 / 4];
    created = level_pickup_construct_native(xport_host_ref(geometry), identity, resource, object);
    if (created) {
        level_sub_8006B834(created);
        w_u32(created + 0x1C, 0);
    }
    return created;
}

/* full original 45-word MIPS and complete Ghidra used as the structural baseline */
uint32 sub_800838AC(uint32 object, uint32 argument)
{
    /* legacy repair: define every byte of the private descriptor, including its identity */
    uint32 geometry[25] = {0};
    uint8 *bytes = (uint8 *)geometry;
    uint32 model, identity, created;
    uint16 half;
    FUNCTION_MARKER(0x800838AC, "LEVEL.BIN");
    model = r_u32(object + 0x1C); model = r_u32(model + 4);
    identity = r_u32(model + 0x68);
    geometry[0x58 / 4] = 1;
    half = 150; memcpy(bytes + 0x5E, &half, sizeof(half));
    geometry[0x60 / 4] = identity;
    model = r_u32(object + 0x1C); model = r_u32(model + 4);
    bytes[0x5C] = r_u8(model + 0x5D);
    half = r_s16(object + 0x20E); memcpy(bytes + 0x10, &half, sizeof(half));
    half = r_s16(object + 0x212); memcpy(bytes + 0x12, &half, sizeof(half));
    half = r_s16(object + 0x216); memcpy(bytes + 0x14, &half, sizeof(half));
    created = level_pickup_construct_native(xport_host_ref(geometry), identity, argument, object);
    if (created) {
        level_sub_8006B834(created);
        w_u32(created + 0x1C, 0);
    }
    return created;
}

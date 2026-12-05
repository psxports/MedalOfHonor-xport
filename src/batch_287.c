#include "batch.h"
#include <string.h>

static sint32 particle_rgb_byte_native(XportMemoryRef color, uint32 offset)
{
    sint8 value;
    if (color.kind == XPORT_MEMORY_REF_GUEST) return r_s8(color.guest_address + offset);
    memcpy(&value, (const uint8 *)color.host_pointer + offset, sizeof(value));
    return value;
}

uint32 particle_burst_refs_native(uint32 peer_overlay, uint32 position, uint32 direction, uint32 scale,
    sint32 count, uint32 lifetime, uint32 parameter, XportMemoryRef start_color, XportMemoryRef end_color)
{
    SVECTOR input, normal;
    uint32 x, y, z, nx, ny, nz, result;
    sint32 red, green, blue, end_red, end_green, end_blue;
    input.vx = r_s16(direction); input.vy = r_s16(direction + 2); input.vz = r_s16(direction + 4); input.pad = 0;
    xport_gte_bind_normalization_profile(psx_addr(0x8002DCBC, 512), -64, 256, 0);
    VectorNormalSS(&input, &normal);
    xport_gte_write_data(8, scale);
    xport_gte_write_data(9, (uint16)normal.vx);
    xport_gte_write_data(10, (uint16)normal.vy);
    xport_gte_write_data(11, (uint16)normal.vz);
    xport_gte_execute(0x198003D);
    nx = xport_gte_read_data(9); ny = xport_gte_read_data(10); nz = xport_gte_read_data(11);
    normal.vx = (sint16)nx; normal.vy = (sint16)ny; normal.vz = (sint16)nz; normal.pad = 0;
    if ((start_color.kind != XPORT_MEMORY_REF_GUEST &&
            (start_color.kind != XPORT_MEMORY_REF_HOST || !xport_memory_readable(start_color.host_pointer, 3))) ||
        (end_color.kind != XPORT_MEMORY_REF_GUEST &&
            (end_color.kind != XPORT_MEMORY_REF_HOST || !xport_memory_readable(end_color.host_pointer, 3))))
        draft_fail_fast("Invalid native particle RGB input", peer_overlay ? 0x8006C004 : 0x80070DEC);
    red = particle_rgb_byte_native(start_color, 0);
    green = particle_rgb_byte_native(start_color, 1);
    blue = particle_rgb_byte_native(start_color, 2);
    end_red = particle_rgb_byte_native(end_color, 0);
    end_green = particle_rgb_byte_native(end_color, 1);
    end_blue = particle_rgb_byte_native(end_color, 2);
    x = r_u32(position); y = r_u32(position + 4); z = r_u32(position + 8);
    if (peer_overlay)
        result = particle_bank_native_direction(x, y, z, &normal, red, green, blue,
            end_red, end_green, end_blue, count, lifetime, parameter);
    else
        result = level_particle_bank_native_direction(x, y, z, &normal, red, green, blue,
            end_red, end_green, end_blue, count, lifetime, parameter);
    if (result) {
        if (peer_overlay) level2p_sub_80066BA8(result);
        else level_sub_8006B834(result);
    }
    return result;
}

uint32 sub_80070DEC(uint32 position, uint32 direction, uint32 scale, sint32 count,
    uint32 lifetime, uint32 parameter, uint32 start_color, uint32 end_color)
{
    FUNCTION_MARKER(0x80070DEC, "LEVEL.BIN");
    return particle_burst_refs_native(0, position, direction, scale, count, lifetime, parameter,
        xport_guest_ref(start_color), xport_guest_ref(end_color));
}

uint32 particle_burst_native_colors(uint32 position, uint32 direction, uint32 scale, uint32 count,
    uint32 lifetime, uint32 parameter, const uint8 *start_color, const uint8 *end_color)
{
    return particle_burst_refs_native(1, position, direction, scale, (sint32)count, lifetime, parameter,
        xport_host_ref((void *)start_color), xport_host_ref((void *)end_color));
}

uint32 level_particle_burst_native_colors(uint32 position, uint32 direction, uint32 scale, uint32 count,
    uint32 lifetime, uint32 parameter, const uint8 *start_color, const uint8 *end_color)
{
    return particle_burst_refs_native(0, position, direction, scale, (sint32)count, lifetime, parameter,
        xport_host_ref((void *)start_color), xport_host_ref((void *)end_color));
}

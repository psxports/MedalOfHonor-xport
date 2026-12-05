#include "batch.h"
#include "xport_trace.h"

static uint32 particle_bank_direction_refs_native(uint32 peer_overlay, uint32 x, uint32 y, uint32 z, XportMemoryRef direction, uint32 red, uint32 green, uint32 blue, uint32 end_red, uint32 end_green, uint32 end_blue, sint32 count, uint32 lifetime, uint32 parameter)
{
    SVECTOR vector = {0};
    MATRIX matrix = {0};
    uint32 owner, state, raw_count = count, first_offset = 0, second_offset;
    uint32 record, random, scale, first, second, third, end_z, bank;
    sint32 index;
    uint8 first_red = red, first_green = green, first_blue = blue;
    uint8 last_red = end_red, last_green = end_green, last_blue = end_blue;
    if (peer_overlay) owner = level2p_sub_80066934(0, raw_count * 72 + 0x30, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    else owner = level_sub_8006B5B8(0, raw_count * 72 + 0x30, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner) return 0;
    second_offset = raw_count * 36;
    state = r_u32(owner + 0x388);
    w_u32(state + 4, lifetime);
    w_u32(state, raw_count * 2);
    w_u32(state + 8, parameter);
    w_u32(state + 0x2C, state + 0x30);
    w_u32(owner + 8, 0x23);
    w_u32(owner + 0x10, 0x203);
    w_u32(owner + 0x36C, peer_overlay ? 0x8006B4BC : 0x800702A4);
    w_u32(owner + 0x370, peer_overlay ? 0x8006AE08 : 0x8006FBF0);
    w_u32(owner + 0xC, 0);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    w_u32(owner + 0x384, peer_overlay ? 0x800653D8 : 0x8006A318);
    w_u32(owner + 0x20C, x);
    w_u32(owner + 0x210, y);
    w_u32(owner + 0x270, 0x10000);
    w_u32(owner + 0x274, 0x10000);
    w_u32(owner + 0x278, 0x10000);
    w_u32(owner + 0x228, 0);
    w_u32(owner + 0x22C, 0);
    w_u32(owner + 0x230, 0);
    w_u32(owner + 0x284, 0);
    w_u32(owner + 0x214, z);
    w_u16(state + 0x12, 0x20);
    w_u16(state + 0xC, 0x1F);
    w_u16(state + 0xE, 0x1F);
    w_u16(state + 0x10, 0x3F0);
    w_u16(state + 0x14, 0x3F0);
    w_u16(state + 0x16, 0xFC);
    w_u16(state + 0x18, 2);
    w_u16(state + 0x1C, 0x1F);
    w_u16(state + 0x1E, 0x1F);
    w_u16(state + 0x20, 0x3F0);
    w_u16(state + 0x22, 0x40);
    w_u16(state + 0x24, 0x3F0);
    w_u16(state + 0x26, 0xFD);
    w_u16(state + 0x28, 2);
    for (index = 0; index < count; ++index) {
        for (bank = 1; bank <= 2; ++bank) {
            record = r_u32(state + 0x2C);
            record += bank == 1 ? first_offset : second_offset;
            random = sub_8001552C();
            w_u32(record + 4, x + (((random & 15) - 8) << 16));
            w_u32(record + 8, y + ((((random >> 4) & 15) - 8) << 16));
            w_u32(record + 0xC, z + ((((random >> 8) & 15) - 8) << 16));
            random = sub_8001552C();
            scale = ((random & 255) + 32) * 4;
            random = sub_8001552C();
            vector.vx = (random & 31) << 7;
            vector.vy = (random << 2) & 0xF80;
            vector.vz = (random >> 3) & 0xF80;
            RotMatrix(&vector, &matrix);
            if (direction.kind != XPORT_MEMORY_REF_GUEST &&
                (direction.kind != XPORT_MEMORY_REF_HOST || !xport_memory_readable(direction.host_pointer, sizeof(SVECTOR))))
                draft_fail_fast("Invalid native particle direction input", peer_overlay ? 0x8006BB08 : 0x800708F0);
            ApplyMatrixSV(&matrix, direction.kind == XPORT_MEMORY_REF_GUEST
                ? (SVECTOR *)psx_addr(direction.guest_address, sizeof(SVECTOR))
                : (SVECTOR *)direction.host_pointer, &vector);
            xport_gte_write_data(8, scale);
            xport_gte_write_data(9, (uint16)vector.vx);
            xport_gte_write_data(10, (uint16)vector.vy);
            xport_gte_write_data(11, (uint16)vector.vz);
            xport_gte_execute(0x198003D);
            first = xport_gte_read_data(9);
            second = xport_gte_read_data(10);
            third = xport_gte_read_data(11);
            vector.vx = first;
            vector.vy = second;
            vector.vz = third;
            w_u32(record + 0x10, r_u32(record + 4) + ((uint32)vector.vx << 16));
            w_u32(record + 0x14, r_u32(record + 8) + ((uint32)vector.vy << 16));
            w_u8(record + 0x1C, first_red);
            w_u8(record + 0x1D, first_green);
            w_u8(record + 0x1E, first_blue);
            w_u8(record + 0x20, last_red);
            w_u8(record + 0x21, last_green);
            w_u32(record, bank);
            end_z = r_u32(record + 0xC);
            w_u8(record + 0x22, last_blue);
            w_u32(record + 0x18, end_z + ((uint32)vector.vz << 16));
        }
        second_offset += 36;
        first_offset += 36;
    }
    return owner;
}

uint32 sub_800708F0(uint32 x, uint32 y, uint32 z, uint32 direction, uint32 red, uint32 green, uint32 blue, uint32 end_red, uint32 end_green, uint32 end_blue, sint32 count, uint32 lifetime, uint32 parameter)
{
    FUNCTION_MARKER(0x800708F0, "LEVEL.BIN");
    return particle_bank_direction_refs_native(0, x, y, z, xport_guest_ref(direction), red, green, blue,
        end_red, end_green, end_blue, count, lifetime, parameter);
}

uint32 sub_8006BB08(uint32 x, uint32 y, uint32 z, uint32 direction, uint32 red, uint32 green, uint32 blue, uint32 end_red, uint32 end_green, uint32 end_blue, sint32 count, uint32 lifetime, uint32 parameter)
{
    FUNCTION_MARKER(0x8006BB08, "LEVEL2P.BIN");
    return particle_bank_direction_refs_native(1, x, y, z, xport_guest_ref(direction), red, green, blue,
        end_red, end_green, end_blue, count, lifetime, parameter);
}

uint32 level_particle_bank_native_direction(uint32 x, uint32 y, uint32 z, const SVECTOR *direction, sint32 red, sint32 green, sint32 blue, sint32 end_red, sint32 end_green, sint32 end_blue, sint32 count, uint32 lifetime, uint32 parameter)
{
    return particle_bank_direction_refs_native(0, x, y, z, xport_host_ref((void *)direction), red, green, blue,
        end_red, end_green, end_blue, count, lifetime, parameter);
}

uint32 particle_bank_native_direction(uint32 x, uint32 y, uint32 z, const SVECTOR *direction, sint32 red, sint32 green, sint32 blue, sint32 end_red, sint32 end_green, sint32 end_blue, sint32 count, uint32 lifetime, uint32 parameter)
{
    return particle_bank_direction_refs_native(1, x, y, z, xport_host_ref((void *)direction), red, green, blue,
        end_red, end_green, end_blue, count, lifetime, parameter);
}


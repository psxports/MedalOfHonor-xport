#include "batch.h"
#include "xport_trace.h"

uint32 sub_800719C0(uint32 parent, sint32 fire_count, sint32 smoke_count, uint32 radius, uint32 scale, uint32 property, uint32 intensity, uint32 collision_scale, uint32 geometry)
{
    uint32 result, data, item, axis, position, offset, value, flags, descriptor, allocation;
    uint32 x, y, z, first, second, sequence = 0, direction = 1;
    uint32 raw_fire = fire_count, raw_smoke = smoke_count, radius2 = radius << 1;
    sint32 index, random, signed_product, angle = 0, sine_fixed, cosine_fixed, found;
    FUNCTION_MARKER(0x800719C0, "LEVEL.BIN");
    result = level_sub_8006B5B8(0, (raw_fire + raw_smoke + 1) * 60 + 100, 0xFFFFFFFF, 0, 1, 0, 0, 0);
    if (!result) return 0;
    w_u32(result + 8, 0x31);
    w_u32(result + 0x294, 180);
    w_u32(result + 0x290, 180);
    w_u32(result + 0x36C, 0x800715D4);
    w_u32(result + 0x370, 0x80070F24);
    w_u32(result + 0x374, 0x8004C1B4);
    w_u32(result + 0x14, 0x88004451);
    flags = r_u32(result + 0x10);
    data = r_u32(result + 0x388);
    w_u32(result + 0x38, 0);
    w_u32(result + 0xC, 0x1228000);
    w_u32(result + 0x378, 0);
    w_u32(result + 0x384, 0x8007192C);
    w_u32(result + 0x284, 0);
    w_u32(result + 0x10, flags | 0x201);
    if (parent) {
        x = r_u32(parent + 0x20C);
        y = r_u32(parent + 0x210);
        z = r_u32(parent + 0x214);
        w_u32(result + 0x20C, x);
        w_u32(result + 0x210, y);
        w_u32(result + 0x214, z);
        w_u16(result + 0x3CA, r_u16(parent + 0x3CA));
        flags = r_u32(parent + 0x10);
        value = r_u32(result + 0x10);
        w_u32(result + 0x10, value | (flags & 0x100000));
        if (!r_u32(parent + 0x364) && !r_s16(parent + 0x368)) {
            angle = r_s16(parent + 0x22E) + 0x800;
        } else {
            first = r_u32(parent + 0x364);
            second = r_u32(parent + 0x368);
            w_u32(result + 0x364, first);
            w_u32(result + 0x368, second);
            direction = 0;
        }
    } else {
        if (!geometry) {
            sub_80036E44(result);
            return 0;
        }
        value = r_s16(geometry + 0x10);
        w_u32(result + 0x20C, value << 16);
        value = r_s16(geometry + 0x12);
        w_u32(result + 0x210, value << 16);
        value = r_s16(geometry + 0x14);
        w_u16(result + 0x3CA, 0xFFFF);
        w_u32(result + 0x214, value << 16);
        angle = r_s16(geometry + 0x1A) + 0x800;
    }
    if (direction) {
        sine_fixed = rsin(angle) * 65536;
        if (sine_fixed < 0) sine_fixed += 0xFFF;
        sine_fixed = (sine_fixed >> 12) * 40;
        cosine_fixed = rcos(angle) * 65536;
        if (cosine_fixed < 0) cosine_fixed += 0xFFF;
        cosine_fixed = (cosine_fixed >> 12) * 5;
        w_u16(result + 0x364, sine_fixed >> 16);
        w_u16(result + 0x366, 0);
        w_u16(result + 0x368, cosine_fixed >> 13);
    }
    x = r_u32(result + 0x20C);
    y = r_u32(result + 0x210);
    z = r_u32(result + 0x214);
    w_u32(result + 0x258, x);
    w_u32(result + 0x25C, y);
    w_u32(result + 0x260, z);
    sub_8005C97C(result, 0, property);
    item = data + 100;
    w_u32(data, 0);
    w_u32(data + 4, 0);
    w_u16(data + 0x10, fire_count);
    w_u32(data + 0x34, item);
    w_u16(data + 0x12, fire_count);
    w_u32(data + 0xC, 1);
    w_u32(data + 0x1C, 0xF0000);
    w_u32(data + 0x14, 1);
    w_u32(data + 0x20, 0xFFFFFE00);
    w_u16(data + 0x26, 0x20);
    w_u16(data + 0x2A, 0xFF);
    w_u16(data + 0x2C, 0x3F);
    w_u16(data + 0x2E, 0x3F);
    w_u16(data + 0x30, 0x10);
    w_u16(data + 0x24, 0x3E0);
    w_u16(data + 0x28, 0x3E0);
    w_u16(data + 0x32, 2);
    w_u32(data + 0x18, scale);
    for (index = 0; index < fire_count; ++index, item += 60) {
        w_u8(item, 3);
        w_u32(item + 0x20, 0x50000);
        for (axis = 0; axis < 3; ++axis) {
            position = r_u32(result + 0x20C + axis * 4);
            offset = (0 - radius) << 16;
            if (radius2) {
                random = sub_8001552C();
                signed_product = random * radius2;
                offset = (0 - radius + (signed_product >> 15)) << 16;
            }
            w_u32(item + 0x24 + axis * 4, position + offset);
        }
        w_u32(item + 0x30, 0);
        w_u32(item + 0x34, 0);
        w_u32(item + 0x38, 0);
        random = sub_8001552C();
        w_u16(item + 8, (random * 50 >> 15) - 25);
        random = sub_8001552C();
        w_u16(item + 0xA, random >> 3);
        w_u32(item + 0x10, 0x140000);
        w_u32(item + 0x18, 0x400000);
        w_u32(item + 0x14, 0x400000);
        w_u8(item + 2, 5);
        w_u8(item + 1, 5);
        random = sub_8001552C();
        w_u32(item + 0x1C, ((random * 2 >> 15) + 3) << 16);
        random = sub_8001552C();
        w_u16(item + 0xC, ((random * 100 >> 15) + 35) * 2);
        random = sub_8001552C();
        w_u16(item + 0xE, ((random * 100 >> 15) + 35) * 2);
        w_u16(item + 6, sequence);
        random = sub_8001552C();
        sequence += random >> 15;
        w_u8(item + 3, 0);
        w_u16(item + 4, 1);
    }
    w_u16(data + 0x3C, smoke_count);
    w_u32(data + 0x60, item);
    w_u16(data + 0x3E, smoke_count);
    w_u32(data + 0x38, 1);
    w_u32(data + 0x44, scale << 1);
    w_u32(data + 0x48, 0x1E0000);
    w_u32(data + 0x4C, 0xFFFFE000);
    w_u16(data + 0x50, 1000);
    w_u16(data + 0x54, 0x3E0);
    w_u16(data + 0x56, 0xFA);
    w_u16(data + 0x58, 0x1F);
    w_u16(data + 0x5A, 0x1F);
    w_u16(data + 0x5C, 8);
    w_u16(data + 0x52, 0);
    w_u16(data + 0x5E, 2);
    for (index = 0; index < smoke_count; ++index, item += 60) {
        w_u8(item, 3);
        w_u32(item + 0x20, 0);
        for (axis = 0; axis < 3; ++axis) {
            position = r_u32(result + 0x20C + axis * 4);
            offset = (0 - radius) << 16;
            if (radius2) {
                random = sub_8001552C();
                signed_product = random * radius2;
                offset = (0 - radius + (signed_product >> 15)) << 16;
            }
            w_u32(item + 0x24 + axis * 4, position + offset);
        }
        w_u32(item + 0x30, 0);
        w_u32(item + 0x34, 0);
        w_u32(item + 0x38, 0);
        random = sub_8001552C();
        w_u16(item + 8, random * 3 >> 13);
        random = sub_8001552C();
        w_u16(item + 0xA, random >> 3);
        w_u32(item + 0x10, 0x50000);
        random = sub_8001552C();
        value = ((random * 10 >> 15) + 20) << 16;
        w_u8(item + 2, 45);
        w_u8(item + 1, 45);
        w_u32(item + 0x18, value);
        w_u32(item + 0x14, value);
        w_u32(item + 0x1C, 0x50000);
        w_u16(item + 0xC, 120);
        w_u16(item + 0xE, 120);
        random = sub_8001552C();
        w_u16(item + 6, (random * 20 >> 15) + 8);
        w_u8(item + 3, 0);
        w_u16(item + 4, 2);
    }
    descriptor = r_u32(result + 0x304);
    w_u16(result + 0x2E8, radius * 5);
    w_u16(result + 0x36, 1);
    w_u32(descriptor, 0);
    w_u32(r_u32(result + 0x304) + 0x18, 0);
    w_u32(r_u32(result + 0x304) + 8, 5);
    w_u32(r_u32(result + 0x304) + 0xC, 5);
    w_u32(r_u32(result + 0x304) + 0x10, intensity);
    descriptor = r_u32(result + 0x304);
    w_u32(result + 0xF8, intensity);
    w_u32(descriptor + 0x20, r_s16(result + 0x20E));
    descriptor = r_u32(result + 0x304);
    w_u32(descriptor + 0x24, r_s16(result + 0x212));
    descriptor = r_u32(result + 0x304);
    w_u32(descriptor + 0x28, r_s16(result + 0x216));
    w_u32(r_u32(result + 0x304) + 0x34, radius * collision_scale);
    descriptor = r_u32(result + 0x304);
    w_u32(descriptor + 0x30, r_u32(descriptor + 0x34));
    descriptor = r_u32(result + 0x304);
    value = r_u32(descriptor + 0x34);
    w_u32(descriptor + 0x38, value * value);
    found = level_sub_8006A910(0x42A7A5EF);
    if (found >= 0) {
        allocation = sub_80036BF0(0xB0);
        w_u32(r_u32(result + 0x304) + 0x3C, allocation);
        if (allocation) {
            descriptor = r_u32(result + 0x304);
            if (!level_sub_8006B1C4(r_u32(descriptor + 0x3C), 0x42A7A5EF, 0x16, 0)) {
                sub_80036E44(r_u32(r_u32(result + 0x304) + 0x3C));
                w_u32(r_u32(result + 0x304) + (uint32)index * 72 + 0x3C, 0);
            }
        }
    }
    sub_8004CDB0(result);
    level_sub_8006B834(result);
    w_u8(0x800AA188, 0x50);
    w_u8(0x800AA189, 0x28);
    w_u8(0x800AA18A, 10);
    w_u16(0x800AA18C, 0x96);
    w_u32(0x800AA190, 0x57E4);
    w_u32(0x8009D650, result);
    w_u8(0x8009E278, 0);
    w_u32(0x800AA160, 1);
    return result;
}

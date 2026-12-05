#include "batch.h"

/* full ghidra baseline and full original mips reviewed */
uint32 level_sub_80086798(uint32 owner)
{
    uint32 data, value, first, second, index, source, destination, x, y, z, scale, product;
    uint32 count, table, entry, size, record, next, inner, offset, point;
    FUNCTION_MARKER(0x80086798, "LEVEL.BIN");
    data = r_u32(owner + 4);
    w_u32(owner + 0x98, 0);
    if (data) {
        value = r_u16(data); w_u16(owner + 0x96, value);
        value = r_u16(data + 4); w_u16(owner + 0x8C, value);
        first = resource_lwl_lwr(data + 8); second = resource_lwl_lwr(data + 12);
        resource_swl_swr(owner + 0x3C, first); resource_swl_swr(owner + 0x40, second);
        first = resource_lwl_lwr(data + 16); second = resource_lwl_lwr(data + 20);
        resource_swl_swr(owner + 0xCC, first); resource_swl_swr(owner + 0xD0, second);
        source = data; destination = owner;
        for (index = 0; index < 8; ++index, source += 8, destination += 8) {
            first = resource_lwl_lwr(source + 0x18); second = resource_lwl_lwr(source + 0x1C);
            resource_swl_swr(destination + 0x44, first); resource_swl_swr(destination + 0x48, second);
            x = r_s16(destination + 0x44); scale = r_u32(owner + 0xA4); product = x * scale;
            y = r_s16(destination + 0x46); w_u16(destination + 0x44, (sint32)product >> 16);
            scale = r_u32(owner + 0xA8); product = y * scale;
            z = r_s16(destination + 0x48); w_u16(destination + 0x46, (sint32)product >> 16);
            scale = r_u32(owner + 0xAC); product = z * scale;
            w_u16(destination + 0x48, (sint32)product >> 16);
        }
        count = r_u16(owner + 0x96);
        if (!count) { w_u32(owner + 0x98, 0); return 0; }
        table = sub_80036BF0(count << 4);
        w_u32(owner + 0x98, table);
        if (table) {
            record = data + 0x58; count = r_u16(owner + 0x96); index = 0;
            while (index < count) {
                table = r_u32(owner + 0x98); entry = table + (index << 4);
                w_u16(entry, 0xFFFF); w_u16(entry + 2, 0xFFFF);
                next = r_u32(record); size = r_u16(record + 4);
                w_u16(entry + 4, size); w_u32(entry + 8, record + 8);
                value = record + size * 24 + 8;
                size = r_u16(entry + 4);
                w_u32(entry + 12, value);
                inner = 0; offset = 0;
                while (inner < size) {
                    point = r_u32(entry + 8) + offset; value = r_u16(point + 2);
                    if (value != 0xFFFF) {
                        first = r_u32(entry + 12); first = (first - record) >> 2;
                        w_u16(point + 2, value - first);
                    }
                    size = r_u16(entry + 4); ++inner; offset += 24;
                }
                count = r_u16(owner + 0x96); ++index; record += next;
            }
            return 0;
        }
    }
    value = r_u32(owner + 0x98);
    if (value) sub_80036E44(value);
    w_u32(owner + 0x98, 0); w_u32(owner, 0xFFFFFFFF);
    return 0xFFFFFFFF;
}

void level_sub_80086B18(void)
{
    FUNCTION_MARKER(0x80086B18, "LEVEL.BIN");
}

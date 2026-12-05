#include "batch.h"

uint32 sub_8006EAC0(uint32 owner)
{
    sint16 vector[3], normalized[3];
    uint32 direction[3], transformed[3];
    SVECTOR vector_input, vector_output;
    VECTOR vector_direction, vector_transformed;
    sint32 transform_flags;
    uint32 active = 0, index, record, flags, life, x, y, z, vx, vy, vz, value, other;
    uint32 metric, first, second, third, limit, damping, magnitude, axis, field, stack, save;
    uint32 count, cursor, emitted, random, spread, base, centered, factor;
    sint32 threshold, budget;
    FUNCTION_MARKER(0x8006EAC0, "LEVEL.BIN");
    for (index = 0; index < 20; ++index)
    {
        record = owner + 0x3C + index * 56;
        flags = r_u32(record);
        if (!(flags & 1)) continue;
        active = 1;
        life = r_u32(record + 0x28);
        metric = 0xFFFFFFFF;
        if ((sint32)life <= 0) { w_u32(record, flags & 0xFFFFFFFE); continue; }
        if ((sint32)life < 32000) w_u32(record + 0x28, life - 1);
        x = r_u32(record + 0x10); y = r_u32(record + 0x14); z = r_u32(record + 0x18);
        vx = r_u32(record + 4);
        w_u32(record + 0x1C, x);
        vy = r_u32(record + 8);
        w_u32(record + 0x10, x + vx);
        w_u32(record + 0x20, y);
        vz = r_u32(record + 12);
        w_u32(record + 0x24, z);
        w_u32(record + 0x14, y + vy);
        w_u32(record + 0x18, z + vz);
        if (r_u32(owner) & 0x10)
        {
            vx = r_u32(record + 4);
            y = (uint32)(sint32)r_s16(record + 10); z = (uint32)(sint32)r_s16(record + 14);
            xport_gte_write_data(9, (uint32)((sint32)vx >> 16));
            xport_gte_write_data(10, y); xport_gte_write_data(11, z);
            xport_gte_execute(0xA00428);
            first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
            limit = r_u16(owner + 0x500);
            metric = first + second + third;
            if ((sint32)metric < (sint32)limit)
            {
                value = r_u32(owner + 0x4E0);
                if (value) w_u32(record + 4, vx + value);
                value = r_u32(owner + 0x4E4);
                if (value) w_u32(record + 8, r_u32(record + 8) + value);
                value = r_u32(owner + 0x4E8);
                if (value) w_u32(record + 12, r_u32(record + 12) + value);
            }
        }
        else
        {
            value = r_u32(record + 8);
            limit = r_u32(owner + 0x4FC);
            magnitude = (sint32)value < 0 ? 0 - value : value;
            if ((sint32)magnitude < (sint32)limit || (sint32)(value ^ r_u32(owner + 0x4E4)) < 0)
            {
                other = r_u32(owner + 0x4E4);
                if (other) w_u32(record + 8, value + other);
            }
        }
        if (r_u32(owner) & 8)
        {
            if ((sint32)metric < 0)
            {
                x = (uint32)(sint32)r_s16(record + 6);
                y = (uint32)(sint32)r_s16(record + 10); z = (uint32)(sint32)r_s16(record + 14);
                xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
                xport_gte_execute(0xA00428);
                first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
                metric = first + second + third;
            }
            threshold = r_s16(owner + 0x4FA);
            limit = threshold ? (uint32)threshold * (uint32)threshold : 0;
            if ((sint32)limit < (sint32)metric)
            {
                vector[0] = r_s16(record + 6); vector[1] = r_s16(record + 10); vector[2] = r_s16(record + 14);
                vector_input.vx = vector[0]; vector_input.vy = vector[1]; vector_input.vz = vector[2]; vector_input.pad = 0;
                xport_gte_bind_normalization_profile(psx_addr(0x8002DCBC, 512), -64, 256, 0);
                VectorNormalSS(&vector_input, &vector_output);
                normalized[0] = vector_output.vx; normalized[1] = vector_output.vy; normalized[2] = vector_output.vz;
                for (axis = 0; axis < 3; ++axis)
                {
                    factor = (uint32)(r_s32(owner + 0x4F8) >> 12);
                    value = r_u32(record + 4 + axis * 4);
                    w_u32(record + 4 + axis * 4, value - (uint32)(sint32)normalized[axis] * factor);
                }
            }
            else { w_u32(record + 4, 0); w_u32(record + 8, 0); w_u32(record + 12, 0); }
        }
        else
        {
            for (axis = 0; axis < 2; ++axis)
            {
                field = record + (axis ? 12 : 4);
                value = r_u32(field); damping = r_u32(owner + 0x4F8);
                magnitude = (sint32)value < 0 ? 0 - value : value;
                if ((sint32)damping < (sint32)magnitude)
                    w_u32(field, (sint32)value > 0 ? value - damping : value + damping);
                else w_u32(field, 0);
            }
        }
    }
    if (r_u32(owner) & 0x20)
    {
        stack = r_u32(0x8009D320); save = 0x8009D324 + stack;
        for (index = 0; index < 8; index += 2)
        {
            first = xport_gte_read_control(index); second = xport_gte_read_control(index + 1);
            w_u32(save + index * 4, first); w_u32(save + (index + 1) * 4, second);
        }
        w_u32(0x8009D320, stack + 32);
        bone_install_controls(owner + 0x1C);
    }
    budget = r_s16(owner + 0x504);
    value = r_u16(owner + 0x504);
    if (budget > 0)
    {
        active = 1;
        if (r_u32(owner) & 1) w_u16(owner + 0x504, value - 1);
        if (r_u16(owner + 0x502)) w_u16(owner + 0x502, r_u16(owner + 0x502) - 1);
        else
        {
            if (r_u32(owner) & 4) w_u16(owner + 0x504, r_u16(owner + 0x504) - 1);
            spread = r_u16(owner + 0x4A2); count = r_u16(owner + 0x4A0);
            cursor = 0;
            if (spread)
            {
                random = sub_8001552C(); spread = r_u16(owner + 0x4A2);
                count += (uint32)((sint32)(random * spread) >> 15);
            }
            for (emitted = 0; (sint32)emitted < (sint32)count; ++emitted)
            {
                while (cursor < 20 && (r_u32(owner + 0x3C + cursor * 56) & 1)) ++cursor;
                if (cursor >= 20) break;
                record = owner + 0x3C + cursor * 56;
                w_u32(record, r_u32(record) | 1);
                flags = r_u32(owner); ++cursor;
                centered = flags & 0x40;
                if (flags & 0x20)
                {
                    for (axis = 0; axis < 3; ++axis)
                    {
                        field = owner + 0x4BC + axis * 2;
                        spread = r_u16(field);
                        value = centered ? 0 - (uint32)((sint32)(sint16)spread >> 1) : 0;
                        if ((sint16)spread)
                        {
                            random = sub_8001552C(); spread = (uint32)(sint32)r_s16(field);
                            if (centered) value += (uint32)((sint32)(random * spread) >> 15);
                            else value = (random * spread) >> 15;
                        }
                        vector[axis] = (sint16)value;
                    }
                    vector_input.vx = vector[0]; vector_input.vy = vector[1]; vector_input.vz = vector[2]; vector_input.pad = 0;
                    gte_transform_refs_native(xport_host_ref(&vector_input), xport_host_ref(&vector_transformed), xport_host_ref(&transform_flags));
                    transformed[0] = vector_transformed.vx; transformed[1] = vector_transformed.vy; transformed[2] = vector_transformed.vz;
                    for (axis = 0; axis < 2; ++axis)
                    {
                        value = transformed[axis]; base = r_u32(owner + 4 + axis * 4);
                        w_u32(record + 0x10 + axis * 4, base + (value << 16));
                    }
                    value = transformed[2]; base = r_u32(owner + 12);
                    first = r_u32(record + 0x10);
                    w_u32(record + 0x18, base + (value << 16));
                    second = r_u32(record + 0x14); third = r_u32(record + 0x18);
                    w_u32(record + 0x1C, first); w_u32(record + 0x20, second); w_u32(record + 0x24, third);
                    for (axis = 0; axis < 3; ++axis)
                    {
                        field = owner + 0x4B0 + axis * 2;
                        spread = (uint32)(sint32)r_s16(field); base = r_u16(owner + 0x4A4 + axis * 2);
                        if (spread)
                        {
                            random = sub_8001552C(); spread = (uint32)(sint32)r_s16(field);
                            base += (uint32)((sint32)(random * spread) >> 15);
                        }
                        vector[axis] = (sint16)base;
                    }
                    vector_input.vx = vector[0]; vector_input.vy = vector[1]; vector_input.vz = vector[2]; vector_input.pad = 0;
                    gte_transform_refs_native(xport_host_ref(&vector_input), xport_host_ref(&vector_direction), xport_host_ref(&transform_flags));
                    direction[0] = vector_direction.vx; direction[1] = vector_direction.vy; direction[2] = vector_direction.vz;
                }
                else
                {
                    for (axis = 0; axis < 3; ++axis)
                    {
                        field = owner + 0x4BC + axis * 2;
                        spread = (uint32)(sint32)r_s16(field);
                        if (spread)
                        {
                            random = sub_8001552C(); spread = (uint32)(sint32)r_s16(field);
                            base = (uint32)(sint32)r_s16(owner + 6 + axis * 4);
                            value = (uint32)((sint32)(random * spread) >> 15);
                            if (centered) base -= (uint32)((sint32)spread >> 1);
                            value += base;
                        }
                        else value = (uint32)(sint32)r_s16(owner + 6 + axis * 4);
                        w_u32(record + 0x10 + axis * 4, value << 16);
                    }
                    first = r_u32(record + 0x10); second = r_u32(record + 0x14); third = r_u32(record + 0x18);
                    w_u32(record + 0x1C, first); w_u32(record + 0x20, second); w_u32(record + 0x24, third);
                    for (axis = 0; axis < 3; ++axis)
                    {
                        field = owner + 0x4B0 + axis * 2;
                        spread = (uint32)(sint32)r_s16(field);
                        if (spread)
                        {
                            random = sub_8001552C(); spread = (uint32)(sint32)r_s16(field);
                            base = (uint32)(sint32)r_s16(owner + 0x4A4 + axis * 2);
                            direction[axis] = base + (uint32)((sint32)(random * spread) >> 15);
                        }
                        else direction[axis] = (uint32)(sint32)r_s16(owner + 0x4A4 + axis * 2);
                    }
                }
                vector_direction.vx = (sint32)direction[0]; vector_direction.vy = (sint32)direction[1]; vector_direction.vz = (sint32)direction[2]; vector_direction.pad = 0;
                xport_gte_bind_normalization_profile(psx_addr(0x8002DCBC, 512), -64, 256, 0);
                VectorNormalS(&vector_direction, &vector_output);
                normalized[0] = vector_output.vx; normalized[1] = vector_output.vy; normalized[2] = vector_output.vz;
                spread = (uint32)(sint32)r_s16(owner + 0x4CE);
                if (spread)
                {
                    random = sub_8001552C(); spread = (uint32)(sint32)r_s16(owner + 0x4CE);
                    base = (uint32)(sint32)r_s16(owner + 0x4CA);
                    value = base + (uint32)((sint32)(random * spread) >> 15);
                }
                else value = (uint32)(sint32)r_s16(owner + 0x4CA);
                factor = (uint32)((sint32)(value << 16) >> 12);
                for (axis = 0; axis < 3; ++axis)
                    w_u32(record + 4 + axis * 4, (uint32)(sint32)normalized[axis] * factor);
                spread = r_u16(owner + 0x4D2);
                if (spread)
                {
                    random = sub_8001552C(); spread = r_u16(owner + 0x4D2); base = r_u16(owner + 0x4D0);
                    value = base + (uint32)((sint32)(random * spread) >> 15);
                }
                else value = r_u16(owner + 0x4D0);
                w_u32(record + 0x28, value);
                if (r_s32(owner + 0x4D8) > 0)
                {
                    base = r_u32(owner + 0x4D4); random = sub_8001552C(); spread = r_u32(owner + 0x4D8);
                    w_u32(record + 0x30, base + (uint32)((sint32)(random * spread) >> 15));
                }
                if (r_u32(owner) & 2) w_u16(owner + 0x504, r_u16(owner + 0x504) - 1);
                spread = r_u16(owner + 0x49E); base = r_u16(owner + 0x49C);
                if (spread)
                {
                    random = sub_8001552C(); spread = r_u16(owner + 0x49E);
                    base += (uint32)((sint32)(random * spread) >> 15);
                }
                w_u16(owner + 0x502, base);
            }
        }
    }
    if (r_u32(owner) & 0x20)
    {
        stack = r_u32(0x8009D320) - 32; save = 0x8009D324 + stack;
        second = r_u32(save + 4); w_u32(0x8009D320, stack); first = r_u32(save);
        xport_gte_write_control(0, first); xport_gte_write_control(1, second);
        for (index = 2; index < 8; index += 2)
        {
            second = r_u32(save + (index + 1) * 4); first = r_u32(save + index * 4);
            xport_gte_write_control(index, first); xport_gte_write_control(index + 1, second);
        }
    }
    return active;
}

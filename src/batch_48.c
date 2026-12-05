#include "batch.h"
#include "game_draft_signatures.h"
#include "xport_trace.h"

void sub_80054740(uint32 id)
{
    uint32 group = 0, base = 0x80099098, index, entry, descriptor, mode, value, step, mapped_id;
    sint32 limit;
    FUNCTION_MARKER(0x80054740, "LEVEL.BIN");
    while (group < r_u32(0x80098984))
    {
        if (group != r_u32(0x800AA184) && r_u32(base + 0x284))
        {
            entry = base; index = 0;
            while (index < r_u32(base + 0x280))
            {
                descriptor = r_u32(entry);
                if (r_u32(descriptor + 0xC) == id)
                {
                    mode = r_u32(descriptor + 8);
                    switch (mode)
                    {
                    case 0:
                        value = r_u32(entry + 0xC); step = r_u32(entry + 0x10);
                        value += step; w_u32(entry + 0xC, value);
                        limit = r_u16(descriptor + 0x10);
                        if ((sint32)value >= limit)
                        {
                            w_u32(entry + 0xC, limit - 1); w_u32(entry + 0x10, 0);
                        }
                        break;
                    case 1:
                        value = r_u32(entry + 0xC) + 23;
                        w_u32(entry + 0xC, value);
                        limit = r_u16(descriptor + 0x10);
                        if (!limit)
                        {
                            /* TODO: permitted native boundary for the original guest BREAK */
                            draft_fail_fast("Original animation division BREAK 0x1C00", 0x80054888);
                            return;
                        }
                        w_u32(entry + 0xC, (sint32)value % limit);
                        break;
                    case 2:
                        value = r_u32(entry + 0xC) + 1;
                        w_u32(entry + 0xC, value);
                        limit = r_u16(descriptor + 0x10);
                        if ((sint32)value >= limit) w_u32(entry + 0xC, 0);
                        break;
                    case 3:
                        value = r_u32(entry + 0xC); step = r_u32(entry + 0x10);
                        value += step; w_u32(entry + 0xC, value);
                        if ((sint32)value < 0)
                        {
                            w_u32(entry + 0xC, 1); w_u32(entry + 0x10, 1);
                        }
                        else
                        {
                            limit = r_u16(descriptor + 0x10);
                            if ((sint32)value >= limit)
                            {
                                w_u32(entry + 0xC, limit - 2); w_u32(entry + 0x10, 0xFFFFFFFF);
                            }
                        }
                        break;
                    }
                    mapped_id = r_u32(descriptor + 0xC);
                    if (mapped_id < 99) w_u8(0x80099AB8 + mapped_id, r_u8(entry + 0xC));
                    sub_80054498(entry, group);
                }
                entry += 20; ++index;
            }
        }
        base += 0x288; ++group;
    }
}

void sub_80054990(uint32 id, uint32 frame)
{
    uint32 group = 0, base = 0x80099098, index, entry, descriptor, mapped_id;
    FUNCTION_MARKER(0x80054990, "LEVEL.BIN");
    while (group < r_u32(0x80098984))
    {
        if (group != r_u32(0x800AA184) && r_u32(base + 0x284))
        {
            entry = base; index = 0;
            while (index < r_u32(base + 0x280))
            {
                descriptor = r_u32(entry);
                if (r_u32(descriptor + 0xC) == id)
                {
                    w_u32(entry + 0xC, frame);
                    mapped_id = r_u32(descriptor + 0xC);
                    if (mapped_id < 99) w_u8(0x80099AB8 + mapped_id, r_u8(entry + 0xC));
                    sub_80054498(entry, group);
                }
                entry += 20; ++index;
            }
        }
        base += 0x288; ++group;
    }
}

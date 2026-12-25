#include "batch.h"
#include "xport_trace.h"

/* full LEVEL MIPS and complete Ghidra: 5380C(41),538B0(23),5390C(8),5392C(8),5394C(23 words) */
void sub_8005380C(uint32 id)
{
    uint32 count, index = 0, last;
    FUNCTION_MARKER(0x8005380C, "LEVEL.BIN");
    count = r_u32(0x80098620);
    if ((sint32)count <= 0) return;
    for (; (sint32)index < (sint32)count; ++index)
        if (r_u32(0x8009892C + (index << 2)) == id) break;
    if (index == count) return;
    last = r_u32(0x80098620) - 1;
    w_u32(0x80098620, last);
    w_u32(0x800988DC + (index << 2), r_u32(0x800988DC + (last << 2)));
    w_u32(0x80098904 + (index << 2), r_u32(0x80098904 + (last << 2)));
    w_u32(0x8009892C + (index << 2), r_u32(0x8009892C + (last << 2)));
}

void sub_800538B0(uint32 id)
{
    uint32 count, index;
    FUNCTION_MARKER(0x800538B0, "LEVEL.BIN");
    count = r_u32(0x80098620);
    if ((sint32)count <= 0) return;
    for (index = 0; (sint32)index < (sint32)count; ++index)
    {
        if (r_u32(0x8009892C + (index << 2)) == id)
        {
            w_u32(0x800988DC + (index << 2), 1);
            return;
        }
    }
}

void sub_8005390C(uint32 id)
{
    FUNCTION_MARKER(0x8005390C, "LEVEL.BIN");
    level_advance_face_animation(id);
}

void sub_8005392C(uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x8005392C, "LEVEL.BIN");
    level_set_face_frame(first, second);
}

uint32 sub_8005394C(uint32 id)
{
    uint32 count, index;
    FUNCTION_MARKER(0x8005394C, "LEVEL.BIN");
    count = r_u32(0x80098620);
    if ((sint32)count <= 0) return 1;
    for (index = 0; (sint32)index < (sint32)count; ++index)
        if (r_u32(0x8009892C + (index << 2)) == id) return r_u32(0x800988DC + (index << 2));
    return 1;
}

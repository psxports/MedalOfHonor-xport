#include "batch.h"
#include "xport_trace.h"

void level_clear_compartment(uint32 index)
{
    FUNCTION_MARKER(0x80053CF0, "LEVEL.BIN");
    if (compartments.loaded[index] != 0xFFFFFFFF) sub_8008C8F4(index);
    compartments.loaded[index] = 0xFFFFFFFFu;
}

void level_release_compartments(uint32 owner)
{
    uint32 index = 0, count;
    FUNCTION_MARKER(0x80053D40, "LEVEL.BIN");
    count = compartments.slot_count;
    if ((sint32)count > 0)
    {
        do
        {
            level_clear_compartment(index); count = compartments.slot_count; ++index;
        } while ((sint32)index < (sint32)count);
    }
    level_clear_file_cache();
    sub_8006A318(owner);
}

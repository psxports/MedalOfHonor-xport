#include "batch.h"

uint32 sub_800536F4(uint32 owner, uint32 instance, uint32 selector)
{
    uint32 entry, callback;
    FUNCTION_MARKER(0x800536F4, "LEVEL.BIN");
    entry = 0x80098630 + (selector << 2);
    callback = r_u32(entry);
    return script_selector_call_native(callback, owner, instance, entry);
}

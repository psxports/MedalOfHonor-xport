#include "batch.h"

uint32 sub_80043AD4(uint32 moving, uint32 other)
{
    FUNCTION_MARKER(0x80043AD4, "LEVEL.BIN");
    return contact_response_native(moving, other, 0);
}

#include "batch.h"

sint32 sub_80015B28(uint32 format, ...)
{
    va_list arguments;
    sint32 result;
    FUNCTION_MARKER(0x80015B28, "SLUS_009.74");
    va_start(arguments, format);
    result = sdk_prnt_guest_native(1, format, arguments);
    va_end(arguments);
    return result;
}

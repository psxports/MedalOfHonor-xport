#include "batch.h"

/* original sha256: 799920273d544b0dc8ca469eaad199fae086c7d7790c043cd2f8e36451844134 */
uint32 sub_8001BE18(uint32 output, uint32 format, ...)
{
    uint32 written;
    va_list arguments;

    FUNCTION_MARKER(0x8001BE18, "SLUS_009.74");
    sprintf_require_native_variadic_profile(output, format);
    va_start(arguments, format);
    written = psx_format_arguments(xport_guest_ref(output), xport_guest_ref(format),
        xport_guest_ref(0x8002E168), sprintf_variadic_argument_native, &arguments);
    va_end(arguments);
    return written;
}

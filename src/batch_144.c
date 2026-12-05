#include "batch.h"
#include "xport_trace.h"

/* the original wrapper sign-extends flags and returns the created object */
uint32 sub_80051EC0(uint32 source, uint32 parameters, sint16 flags, uint32 color, uint32 callback)
{
    FUNCTION_MARKER(0x80051EC0u, "SHELL.BIN");
    return shell_sub_80051EF4(source, parameters, flags, color, callback, 1u);
}

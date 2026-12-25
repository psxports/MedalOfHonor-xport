#include "batch.h"
#include "xport_trace.h"

/* the original wrapper sign-extends flags and returns the created object */
SHELL_MODEL *shell_create_animated_model(const uint8 *data, uint32 bytes, sint16 flags)
{
    FUNCTION_MARKER(0x80051EC0u, "SHELL.BIN");
    return shell_create_model(data, bytes, NULL, (uint32)(sint32)flags, NULL, 0);
}

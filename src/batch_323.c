#include "batch.h"
#include <string.h>

/* original sha256: 0db5c9191712d6d25d5d5ae5073c3c58052c7cd52c8205cd384359b1e2432e14 */
char *sub_8001ABC8(char *destination, uint32 destination_bytes, const char *source, uint32 source_bytes)
{
    char *destination_end;
    const char *source_end;
    uint32 destination_length, copy_bytes;
    FUNCTION_MARKER(0x8001ABC8, "SLUS_009.74");
    if (!destination || !source)
        return 0;
    destination_end = memchr(destination, 0, destination_bytes);
    if (!destination_end)
        xport_unimplemented_failfast();
    source_end = memchr(source, 0, source_bytes);
    if (!source_end)
        xport_unimplemented_failfast();
    if (destination_end == source_end)
        return 0;
    destination_length = destination_end - destination;
    copy_bytes = source_end - source + 1;
    if (copy_bytes > destination_bytes - destination_length)
        xport_unimplemented_failfast();
    memmove(destination_end, source, copy_bytes);
    return destination;
}

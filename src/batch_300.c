#include "batch.h"
#include "xport_trace.h"

FILE_READ_CALLBACK file_set_read_callback(FILE_MODULE owner, FILE_READ_CALLBACK callback)
{
    FILE_READ_CALLBACK previous = asset_reader.callback;
    FUNCTION_MARKER(0x80019640u, "SLUS_009.74");
    file_require_module(owner);
    asset_reader.callback = callback;
    asset_reader.owner = callback ? owner : FILE_MODULE_ANY;
    asset_reader.pending = 0;
    return previous;
}

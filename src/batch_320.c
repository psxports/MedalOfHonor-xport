#include "batch.h"
#include "psx_stream.h"

/* original sha256: 521ff65f16f6e6660bfa7177118f94bdda6c0345060b6dd775db9bd30997a1ce */
void sub_8001F1FC(uint32 mode, uint32 start, uint32 end, uint32 complete_callback, uint32 limit_callback)
{
    FUNCTION_MARKER(0x8001F1FC, "SLUS_009.74");

    STREAM_CALLBACK complete = 0;
    STREAM_CALLBACK limit = 0;
    if (complete_callback)
        complete = stream_callback_guest_native(complete_callback);
    if (limit_callback)
        limit = stream_callback_guest_native(limit_callback);
    StSetStream(mode, start, end, complete, limit);
}

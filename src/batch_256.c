#include "batch.h"

void level2p_sub_8008D008(void)
{
    uint32 counter, armed, completed, buffer;
    FUNCTION_MARKER(0x8008D008, "LEVEL2P.BIN");
    counter = r_u32(0x80096880);
    w_u32(0x80096880, counter + 1);
    armed = r_u32(0x800AAC20);
    completed = r_u32(0x800AAC24);
    if (completed == 0 && (armed & 1))
    {
        w_u32(0x800AAC24, 1);
        w_u32(0x800AAC20, 0);
        buffer = r_u32(0x80098B70);
        buffer = buffer == 0;
        w_u32(0x80098B70, buffer);
        native_put_scanout_disp_env(0x80096AEC + buffer * 20);
    }
}

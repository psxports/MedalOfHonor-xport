#include "batch.h"

/* original sha256: 0a21c5a7eff12c5641a3cbc76802162ccea83461aeb51bec2b464b438e7d610e */
void sub_80025A6C(void)
{
    FUNCTION_MARKER(0x80025A6C, "SLUS_009.74");
    psx_pad_bind_owner_packets(0, 0, 0, 0, 0, 0);
    psx_pad_bind_main_mode_commands(0, 0);
    PadInitDirect(0, 0);
    PadSetAct(0, 0, 0);
    PadSetAct(0x10, 0, 0);
}

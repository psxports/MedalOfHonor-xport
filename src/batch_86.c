#include "batch.h"

void sub_80061600(void)
{
    uint32 handle;
    FUNCTION_MARKER(0x80061600, "LEVEL.BIN");
    printf("Stopping root counter...\n");
    psx_root_counter_stop(0xF2000002u);
    printf("Disabling debug counter event...\n");
    handle = r_u32(0x80093A0C);
    DisableEventPSX(handle);
    printf("Resetting GPU...\n");
    ResetGraph(3);
    printf("Stopping callbacks...\n");
    sub_8001CB6C();
    printf("Closing resource files...\n");
    libds_reset_native();
    sub_8004DE10();
    sound_quit_vm();
    VSync(0);
    VSync(0);
    printf("Done shutting down.\n");
}

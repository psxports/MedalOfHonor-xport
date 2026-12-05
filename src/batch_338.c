#include "batch.h"

/* original sha256: a4f9b1a8f1c5d9f2dd0d9a61385cddb05a5dbf253bcd8746e204c487b575653e */
NATIVE_CALLBACK_INSTALLER sub_80026708(void)
{
    uint32 channel;

    FUNCTION_MARKER(0x80026708, "SLUS_009.74");
    dma_require_native_callback_profile();
    for (channel = 0; channel < 7; ++channel)
        DMACallback(channel, NULL);
    w_u32(0x1F8010F4, 0);
    InterruptCallback(3, sub_80026754);
    return setIntrDMA;
}

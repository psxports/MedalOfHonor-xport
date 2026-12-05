#include "batch.h"
#include <stdio.h>

void sub_80026754(void)
{
    uint32 pending, value;
    sint32 channel;
    PsxInterruptCallback callback;
    FUNCTION_MARKER(0x80026754u, "SLUS_009.74");
    /* native delivery profile: TODO bind one IRQ or direct completion route per transfer */
    dma_require_native_irq_profile();
    pending = (r_u32(0x1F8010F4u) >> 24) & 0x7Fu;
    while (pending) {
        channel = 0;
        while (pending && channel < 7) {
            if (pending & 1u) {
                value = r_u32(0x1F8010F4u);
                w_u32(0x1F8010F4u, value & (0x00FFFFFFu | (1u << (channel + 24))));
                callback = psx_dma_callback_native(channel);
                if (callback) callback();
            }
            pending >>= 1;
            ++channel;
        }
        pending = (r_u32(0x1F8010F4u) >> 24) & 0x7Fu;
    }
    value = r_u32(0x1F8010F4u);
    if ((value & 0xFF000000u) != 0x80000000u) {
        value = r_u32(0x1F8010F4u);
        if (!(value & 0x8000u)) return;
    }
    value = r_u32(0x1F8010F4u);
    printf("DMA bus error: code=%08x\n", value);
    for (channel = 0; channel < 7; ++channel) {
        value = r_u32(0x1F801080u + channel * 16u);
        printf("MADR[%d]=%08x\n", channel, value);
    }
}

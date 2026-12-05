#include "batch.h"
#include "psx_spu.h"

void sub_8002B0F8(sint32 voice, uint32 output)
{
    uint32 envelope;
    FUNCTION_MARKER(0x8002B0F8, "SLUS_009.74");
    if (voice < 0 || voice >= 24)
        xport_unimplemented_failfast();
    if (!spu_mmio_read(NULL, 0x1F801C0C + (uint32)voice * 16, 2, &envelope))
        xport_unimplemented_failfast();
    w_u16(output, (uint16)envelope);
}

uint32 sub_8002B118(sint32 mode, uint32 mask)
{
    FUNCTION_MARKER(0x8002B118, "SLUS_009.74");
    return SpuSetNoiseVoice(mode, mask);
}

uint32 sub_8002B148(void)
{
    FUNCTION_MARKER(0x8002B148, "SLUS_009.74");
    return sub_8002C598(0xCC, 0xCD);
}

uint32 sub_8002B178(sint32 mode, uint32 mask)
{
    FUNCTION_MARKER(0x8002B178, "SLUS_009.74");
    return SpuSetReverbVoice(mode, mask);
}

uint32 sub_8002B1A8(void)
{
    FUNCTION_MARKER(0x8002B1A8, "SLUS_009.74");
    return sub_8002C598(0xCA, 0xCB);
}

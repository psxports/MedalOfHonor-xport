#include "batch.h"
#include "psx_spu.h"

/* original sha256: cab26e63c91e7d58cb47a2a238928e246fcb35b00a651b4cc426f1c5da604c38 */
void sound_close_vab(sint16 bank)
{
    SpuVabNativeView view;

    FUNCTION_MARKER(0x80020418, "SLUS_009.74");
    if ((uint16)bank >= 16)
        return;

    vab_require_native_close_profile(bank);
    if (!spu_vab_native_view(bank, &view))
        return;

    if (spu_vab_close_sticky(bank) == 0xFFFFFFFF)
        xport_unimplemented_failfast();
    if (sub_80029448() == 1)
        sub_80029420(0);
}

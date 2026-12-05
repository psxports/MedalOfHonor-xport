#include "batch.h"

/* original sha256: ab9436f76e9482b349292a032d4ec20f68ac0c3f32ff0eb45519791f6866993c */
NATIVE_CALLBACK_INSTALLER sub_80022390(void)
{
    uint32 slot;
    FUNCTION_MARKER(0x80022390, "SLUS_009.74");
    vsync_require_native_clock_profile();
    psx_vblank_bind(NULL, NULL, 0);
    VSyncCallback(NULL);
    for (slot = 0; slot < 8; ++slot)
        setIntrVSync(slot, NULL);
    InterruptCallback(0, trapIntrVSync);
    return setIntrVSync;
}

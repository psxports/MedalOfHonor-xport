#include "batch.h"

void shell_mix_cd_audio(uint8 volume, uint8 crossmix)
{
    CdlATV attr;
    FUNCTION_MARKER(0x80063188, "SHELL.BIN");
    if (crossmix) {
        attr.val3 = volume;
        attr.val2 = volume;
        attr.val1 = volume;
    } else {
        attr.val3 = 0;
        attr.val1 = 0;
        attr.val2 = volume;
    }
    attr.val0 = volume;
    CdMix(&attr);
}

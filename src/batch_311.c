#include "batch.h"
#include "psx_spu.h"

void sound_stop_sequence_clock(void)
{
    SpuSequenceClock *clock;
    FUNCTION_MARKER(0x800204C8, "SLUS_009.74");
    clock = spu_sequence_clock();
    if (clock->manual)
        return;
    clock->half_rate = 0;
    if (clock->interrupt == 127)
        return;
    (void)EnterCriticalSectionPSX();
    spu_sequence_stop_timer();
    if (clock->direct_vblank)
        clock->direct_vblank = 0;
    else if (clock->interrupt == 0)
        clock->previous_vblank = 0;
    ExitCriticalSection();
    clock->interrupt = 127;
}

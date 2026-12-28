#ifndef MOH_CALLBACKS_H
#define MOH_CALLBACKS_H

#include "psx.h"

typedef struct
{
    uint32 allocation, delay;
} DEFERRED_RELEASE;

typedef struct
{
    uint32 remaining_skips, frame_skips;
    uint32 frames, ticks, vblank_balance, draw_polls;
} LEVEL_TIMING;

extern LEVEL_TIMING level_timing;

uint32 start_root_counter(uint32 counter);
void clear_interrupt_callback(uint32 idx);
void clear_disc_dma_callback(void);
PsxInterruptCallback set_game_vblank(PsxInterruptCallback callback);
PsxInterruptCallback stop_disc_callbacks(void);
void reset_game_callbacks(void);
uint32 stop_module_counter(uint32 counter);
void stop_game_callbacks(void);

#endif

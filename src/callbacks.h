#ifndef MOH_CALLBACKS_H
#define MOH_CALLBACKS_H

#include "psx.h"

typedef struct
{
    uint32 allocation, delay;
} DEFERRED_RELEASE;

typedef struct
{
    uint32 frames, ticks, draw_polls;
    sint32 message_fields;
} LEVEL_TIMING;

extern LEVEL_TIMING level_timing;

void clear_interrupt_callback(uint32 idx);

enum
{
    FIELDS_PER_STEP = 2
};

uint32 begin_game_frame(uint64 *cursor);
void present_game_frame(void);
void run_level_frames(void (*step)(void));
void reset_game_callbacks(void);
void stop_game_callbacks(void);

#endif

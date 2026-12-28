#ifndef MOH_SHELL_INPUT_H
#define MOH_SHELL_INPUT_H

#include "psx.h"

typedef struct
{
    uint8 x, y;
} STICK_POINT;

typedef struct
{
    STICK_POINT points[5];
} STICK_CALIBRATION;

typedef struct
{
    uint8 enabled;
    STICK_CALIBRATION sticks[2];
} PAD_CALIBRATION;

typedef struct
{
    STICK_CALIBRATION *active;
    uint32 player;
    uint32 mode;
    uint32 stick;
    uint8 disconnected;
} SHELL_CALIBRATION;

extern PAD_CALIBRATION pad_calibration[2];
extern SHELL_CALIBRATION shell_calibration;

void shell_clear_events(void);
void shell_start_pads(void);
uint32 shell_pad_connected(uint32 player);
void shell_init_pads(void);
uint32 shell_pad_mode(uint32 player);
const uint8 *shell_stick_axes(uint32 player, uint32 stick);
void shell_update_pad_mode(uint32 player);
uint32 shell_consume_button(uint32 button);
void shell_input_reset(void);
uint32 shell_input_sequence(void);
uint32 shell_advance_sequence(void);
void shell_poll_input(void);
void start_module_pads(void);

#endif

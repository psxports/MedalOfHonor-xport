#ifndef MOH_CONTROLS_H
#define MOH_CONTROLS_H

#include "psx.h"

typedef struct
{
    uint8 minimum, maximum, threshold, samples[2];
} AXIS_CALIBRATION;

typedef struct LEVEL_ANALOG_AXIS
{
    uint32 src, button_mask, button_mode;
    AXIS_CALIBRATION calibration;
    uint32 negative_scale, positive_scale, base_gain, gain, inverted;
} LEVEL_ANALOG_AXIS;

enum
{
    LEVEL_MOVEMENT_GAIN = 0x230000
};

typedef struct
{
    uint32 required, excluded;
} LEVEL_ACTION;

typedef struct
{
    uint32 negative_button, positive_button, modifier, modifier_mode;
    uint32 negative_value, positive_value, base_gain, gain, inverted;
    uint32 value, acceleration, speed, flags;
} LEVEL_DIGITAL_AXIS;

typedef struct
{
    uint8 packet[36], motors[2];
    LEVEL_DIGITAL_AXIS digital[4];
    LEVEL_ACTION actions[9];
    AXIS_CALIBRATION calibration[4];
    LEVEL_ANALOG_AXIS bindings[4];
    uint32 modified_axes, control_mode;
    uint8 axes[4], prev_axes[4];
    uint8 kind, analog;
    uint32 buttons, prev_buttons, sampled_buttons;
    uint32 history[10];
    uint32 align_pending, mode_requested, vibration_enabled;
    uint32 decay_mask, remaining_ticks;
} LEVEL_PAD;

typedef struct
{
    LEVEL_PAD ports[2];
    uint8 vibration_strength;
} LEVEL_INPUT;

extern const uint8 level_axis_response[128];
extern LEVEL_INPUT level_input;

void reset_pad_bindings(void);
uint32 control_mag(uint32 value);

#endif

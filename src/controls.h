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
    LEVEL_PAD ports[4];
    uint8 vibration_strength;
} LEVEL_INPUT;

extern const uint8 level_axis_response[128];
extern LEVEL_INPUT level_input;

void reset_pad_bindings(void);
uint32 control_mag(uint32 value);

#if defined(AP_WIN) || defined(AP_WEB)
uint32 modern_pointer(const XportDesktopInput *input, sint32 *out_x, sint32 *out_y);
#endif
extern uint32 modern_pause_move;
extern uint32 modern_active;
uint32 classic_controls(void);
void modern_capture(uint32 playing);
void modern_reset(void);
void modern_sample(uint32 paused);
uint32 modern_axis(uint32 port, uint32 axis);
uint32 modern_action(uint32 port, uint32 action, uint32 edge);
void modern_weapon(uint32 port, uint32 owner, void (*equip)(uint32), uint32 (*reload)(uint32));
uint32 modern_throw(uint32 owner, uint32 trigger);
uint32 modern_aim(uint32 owner);
#define MOUNT_EYE_BACK 150.0f
#define MOUNT_EYE_HEIGHT 95.0f
void look_basis(float yaw, float pitch, MATRIXF *basis);
uint32 mounted_view(uint32 owner, MATRIXF *basis);
uint32 modern_look(uint32 owner, uint32 preview, MATRIXF *basis);
void modern_camera(uint32 owner, MATRIX *matrix);
void modern_viewmodel(uint32 owner, MATRIX *matrix);

#endif

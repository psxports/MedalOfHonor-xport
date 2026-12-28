#ifndef MOH_LEVEL_CONTROLS_H
#define MOH_LEVEL_CONTROLS_H

#include "psx.h"

void level_stop_controllers(void);
void level_init_controllers(void);
void level_poll_controllers(void);
void level_sample_controllers(void);
void level_set_vibration(uint32 pad_idx, uint32 small_motor, uint32 strength, uint32 duration, uint32 shift);
uint32 level_check_button_history(uint32 count, uint32 pad_idx, uint32 mask, uint32 edge, uint32 inverted);
uint32 level_check_buttons(uint32 pad_idx, uint32 mask, uint32 edge, uint32 released);
uint32 level_update_pause(void);
void level_set_digital_gain(uint32 pad_idx, uint32 slot, uint32 scale, uint32 mode);
uint32 level_get_control_mode(uint32 pad_idx);
uint32 level_digital_gain(uint32 pad_idx, uint32 axis);
uint32 level_read_axis(uint32 pad_idx, uint32 axis, uint32 gated);
uint32 level_read_modified_axis(uint32 pad_idx, uint32 axis, uint32 modifier, uint32 enabled);
uint32 level_read_digital_axis(uint32 pad_idx, uint32 axis, uint32 gated);
uint32 level_action_held(uint32 pad_idx, uint32 action);
uint32 level_action_pressed(uint32 pad_idx, uint32 action);
void level_set_axis_gain(uint32 pad_idx, uint32 slot, uint32 scale, uint32 mode);
void level_configure_pad(uint32 player, uint32 pad_idx);
void level_print_control_layouts(void);

#endif

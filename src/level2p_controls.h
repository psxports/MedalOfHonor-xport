#ifndef MOH_LEVEL2P_CONTROLS_H
#define MOH_LEVEL2P_CONTROLS_H

#include "psx.h"

void multiplayer_stop_controllers(void);
void multiplayer_init_controllers(void);
void multiplayer_poll_controllers(void);
void multiplayer_sample_controllers(void);
void multiplayer_set_vibration(uint32 player, uint32 small_motor, uint32 strength, uint32 ticks, uint32 shift);
uint32 multiplayer_check_button_history(uint32 count, uint32 port, uint32 mask, uint32 edge, uint32 inverse);
uint32 multiplayer_check_buttons(uint32 player, uint32 mask, uint32 edge, uint32 inverted);
uint32 multiplayer_update_pause(void);
uint32 multiplayer_action_pressed(uint32 pad_idx, uint32 action);
uint32 multiplayer_read_digital_axis(uint32 player, uint32 axis, uint32 gated);
uint32 multiplayer_read_modified_axis(uint32 player, uint32 axis, uint32 modifier, uint32 gated);
uint32 multiplayer_get_control_mode(uint32 player);
void multiplayer_log_control_layouts(void);
uint32 multiplayer_action_held(uint32 pad_idx, uint32 action);
uint32 multiplayer_modify_control_layout(uint32 player, uint32 layout, uint32 inverted, uint32 mode);
void multiplayer_set_axis_gain(uint32 player, uint32 axis, uint32 gain, uint32 mode);
void multiplayer_set_digital_gain(uint32 player, uint32 axis, uint32 gain, uint32 mode);
uint32 multiplayer_digital_gain(uint32 player, uint32 axis);
void multiplayer_configure_pad(uint32 owner, uint32 port);
uint32 multiplayer_read_axis(uint32 player, uint32 axis, uint32 gated);

#endif

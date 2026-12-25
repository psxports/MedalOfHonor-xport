#ifndef PAD_SERIAL_H
#define PAD_SERIAL_H

#include "xport.h"

void pad_serial_reset(void);
uint32 pad_poll_vblank(void);
uint32 pad_poll_ports(void);
uint32 pad_select_port(uint32 owner);
uint32 pad_run_step(uint32 owner);
uint32 pad_exchange_byte(uint32 owner, uint32 command);
uint32 pad_send_byte(uint32 owner, uint32 command);
uint32 pad_acknowledge(void);
uint32 pad_wait_receive(void);
uint32 pad_timer_start(uint32 ticks);
uint32 pad_timer_expired(void);
uint32 pad_begin_response(uint32 owner);
uint32 pad_send_command(uint32 owner);
uint32 pad_read_length(uint32 object);
uint32 pad_check_response(uint32 owner);
uint32 pad_read_payload(uint32 owner);

#endif

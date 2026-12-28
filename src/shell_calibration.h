#ifndef MOH_SHELL_CALIBRATION_H
#define MOH_SHELL_CALIBRATION_H

#include "psx.h"
#include "game_types.h"
#include "shell_screens.h"

void calibration_enter(SCREEN_STATE *scr);
void calibration_event(SCREEN_STATE *scr, uint32 event);
void calibration_draw(SCREEN_STATE *scr);
uint32 calibration_input(SCREEN_STATE *scr);
void calibration_leave(SCREEN_STATE *scr);
void calibration_release(SCREEN_STATE *scr);
void calibration_reset_stick(void);
sint32 calibration_create(void);

#endif

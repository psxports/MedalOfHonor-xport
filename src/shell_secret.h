#ifndef MOH_SHELL_SECRET_H
#define MOH_SHELL_SECRET_H

#include "psx.h"
#include "game_types.h"
#include "shell_screens.h"

void secret_enter(SCREEN_STATE *scr);
void secret_leave(SCREEN_STATE *scr);
void secret_release(SCREEN_STATE *scr);
void secret_draw(SCREEN_STATE *scr);
void secret_event(SCREEN_STATE *scr, uint32 event);
uint32 secret_input(SCREEN_STATE *scr);
sint32 secret_create(void);
void enigma_reset(void);
void enigma_open(SCREEN_STATE *scr);
void enigma_clear_letters(SCREEN_STATE *scr);
void enigma_close(SCREEN_STATE *scr);
void enigma_handle_event(SCREEN_STATE *scr, uint32 event);
uint32 enigma_input(SCREEN_STATE *scr);
void enigma_draw(SCREEN_STATE *scr);
sint32 enigma_create(void);
void dwiemp_leave(SCREEN_STATE *scr);
void dwiemp_release(SCREEN_STATE *scr);
void dwiemp_event(SCREEN_STATE *scr, uint32 event);
void dwiemp_draw(SCREEN_STATE *scr);
uint32 dwiemp_input(SCREEN_STATE *scr);
void dwiemp_enter(SCREEN_STATE *scr);
sint32 dwiemp_create(void);
void developer_enter(SCREEN_STATE *scr);
void developer_leave(SCREEN_STATE *scr);
void developer_release(SCREEN_STATE *scr);
void developer_event(SCREEN_STATE *scr, uint32 event);
void developer_draw(SCREEN_STATE *scr);
uint32 developer_input(SCREEN_STATE *scr);
sint32 developer_create(void);

#endif

#ifndef MOH_SHELL_POSTMISSION_H
#define MOH_SHELL_POSTMISSION_H

#include "psx.h"
#include "game_types.h"

typedef struct SHELL_STATISTICS SHELL_STATISTICS;

struct SHELL_STATISTICS
{
    SHELL_STATISTICS *next_release;
    uint32 rows;
    char text[15][7];
    POLY_FT4 (*digits)[2][6];
};

typedef struct
{
    uint32 action;
    uint8 saved, saving, final_stage;
} POSTMISSION_MENU;

void postmission_enter(SCREEN_STATE *scr);
void postmission_leave(SCREEN_STATE *scr);
void postmission_release(SCREEN_STATE *scr);
void postmission_draw(SCREEN_STATE *scr);
void postmission_event(SCREEN_STATE *scr, uint32 event);
uint32 postmission_input(SCREEN_STATE *scr);
sint32 postmission_create(void);
void postmission_evaluation_enter(SCREEN_STATE *scr);
void postmission_evaluation_leave(SCREEN_STATE *scr);
void postmission_evaluation_release(SCREEN_STATE *scr);
void postmission_evaluation_event(SCREEN_STATE *scr, uint32 event);
void postmission_evaluation_draw(SCREEN_STATE *scr);
uint32 postmission_evaluation_input(SCREEN_STATE *scr);
sint32 postmission_evaluation_create(void);
void evaluation_enter(SCREEN_STATE *scr);
void evaluation_leave(SCREEN_STATE *scr);
void evaluation_release(SCREEN_STATE *scr);
void evaluation_event(SCREEN_STATE *scr, uint32 event);
void evaluation_draw(SCREEN_STATE *scr);
uint32 evaluation_input(SCREEN_STATE *scr);
uint32 shell_stat_float_bits(uint32 value);
void shell_write_stat(SHELL_STATISTICS *stats, uint32 row, uint32 value);
void shell_init_stat_grid(SHELL_STATISTICS *stats);
void shell_layout_stat_row(SCREEN_STATE *scr, const char *grp, uint32 row, uint32 frame, uint32 x, uint32 y);
void shell_submit_stat_grid(SHELL_STATISTICS *stats);
sint32 evaluation_create(void);

#endif

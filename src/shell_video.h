#ifndef MOH_SHELL_VIDEO_H
#define MOH_SHELL_VIDEO_H

#include "psx.h"
#include "game_types.h"

typedef struct
{
    uint16 mode, width, x, y, image_width, image_height;
    uint32 final_frame, stream_parameter;
    uint16 volume;
    uint32 (*poll_input)(void);
    uint8 export_frame;
    uint16 export_x, export_y;
} MOVIE_SETTINGS;

typedef struct
{
    char path[28];
    uint32 last_frame;
    uint8 script_flag, framed, present;
    MOVIE_SETTINGS settings;
} SHELL_MOVIE;

typedef struct
{
    uint8 return_to_title, return_to_evaluation, from_gallery, medals, skip_intro;
} MOVIE_ROUTE;

extern MOVIE_ROUTE movie_route;

void movie_init(void);
void movie_scr_draw(SCREEN_STATE *scr);
sint32 shell_play_movie(const SHELL_MOVIE *movie);
void movie_scr_event(SCREEN_STATE *scr);
sint32 shell_configure_movie(SCREEN_STATE *scr, const MOVIE_SETTINGS *desc);
void movie_scr_leave(SCREEN_STATE *scr);
void movie_scr_release(SCREEN_STATE *scr);
uint32 movie_poll_skip(void);
sint32 movie_screens_create(void);
void movie_scr_enter(SCREEN_STATE *scr);

#endif

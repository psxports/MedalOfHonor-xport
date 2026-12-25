#include "batch.h"

uint32 shell_configure_movie(SCREEN_STATE *screen, const MOVIE_SETTINGS *descriptor)
{
    SCREEN_STATE *state;
    FUNCTION_MARKER(0x8004BCD8, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    if (!screen->layers[0]) return 1;
    state = screen;
    if (state && state->movie.present) {
        state->movie.settings = descriptor ? *descriptor : (MOVIE_SETTINGS){
            .width = 320, .image_width = 320, .image_height = 240, .final_frame = 0x7FFFFFFF, .volume = 127
        };
    }
    return 0;
}

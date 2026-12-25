#include "batch.h"

void postmission_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006C018, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}

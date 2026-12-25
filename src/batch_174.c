#include "batch.h"

void evaluation_submit_stat_packets(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80071DE4, "SHELL.BIN");
    shell_submit_stat_grid(screen->statistics);
}

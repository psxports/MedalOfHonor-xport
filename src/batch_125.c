#include <stdio.h>
#include "batch.h"

uint32 movie_is_briefing(SCREEN_STATE *screen)
{
    sint32 index;
    char name[16];
    FUNCTION_MARKER(0x80042710u, "SHELL.BIN");

    for (index = 0; index < 8; ++index) {
        snprintf(name, sizeof(name), "m_i_b%d", index + 1);
        if (shell_find_group(screen, name)) return 1u;
    }
    return 0u;
}

uint32 movie_is_gallery(SCREEN_STATE *screen)
{
    sint32 index;
    char name[16];
    FUNCTION_MARKER(0x80042858u, "SHELL.BIN");

    for (index = 0; index < 8; ++index) {
        snprintf(name, sizeof(name), "m_i_g%d", index + 1);
        if (shell_find_group(screen, name)) return 1u;
    }
    return 0u;
}


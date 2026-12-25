#include "batch.h"
#include <stdlib.h>

void clear_file_cache(void)
{
    while (level_files.first) {
        FILE_ENTRY **last = &level_files.first;
        while ((*last)->next) {
            last = &(*last)->next;
        }
        free(*last);
        *last = NULL;
    }
}

void level_clear_file_cache(void)
{
    FUNCTION_MARKER(0x800496D4, "LEVEL.BIN");
    clear_file_cache();
}

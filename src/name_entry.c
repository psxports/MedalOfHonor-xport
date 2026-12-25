#include "batch.h"

NAME_ENTRY name_entry;

/* full shell MIPS and Ghidra baseline: 21 words */
void name_entry_begin(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80074F9C, "SHELL.BIN");
    shell_load_screen_resource(screen, "data\\scr2\\mpname.rsc", 0);
    name_entry = (NAME_ENTRY){0};
}

/* full shell MIPS and Ghidra baseline: 80 words */
void name_entry_clear_images(SCREEN_STATE *screen)
{
    SHELL_GROUP *item;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x80074FF0, "SHELL.BIN");
    item = shell_find_group(screen, "m_letters_dummy");
    image = item->first_image;
    while (image != 0)
    {
        image->texture = 0;
        image = image->next;
    }
    shell_release_screen_resources(screen);
}

/* full shell MIPS and Ghidra baseline: 12 words */
void name_entry_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80075130, "SHELL.BIN");
    name_entry_clear_images(screen);
}

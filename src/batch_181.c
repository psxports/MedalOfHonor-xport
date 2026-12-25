#include "batch.h"

/* full shell MIPS and Ghidra baseline: 260 words */
void name_entry_select(SCREEN_STATE *screen)
{
    SHELL_GROUP *selected;
    SHELL_IMAGE *selected_image;
    uint32 image_id;
    uint32 cursor;
    SHELL_GROUP *item;
    SHELL_IMAGE *slot;
    SHELL_GROUP *group;
    SHELL_IMAGE *glyph;
    sint32 character;
    FUNCTION_MARKER(0x80075F20, "SHELL.BIN");
    selected = screen->selected;
    selected_image = selected->image;
    image_id = selected_image->index;
    if (image_id == 0x12)
    {
        cursor = name_entry.cursor;
        if ((sint32)cursor < 9 || name_entry.text[cursor] == 0)
        {
            cursor = (sint32)cursor > 0 ? cursor - 1 : 0;
            name_entry.cursor = cursor;
        }
        cursor = name_entry.cursor;
        name_entry.text[cursor] = 0;
        item = shell_find_group(screen, "m_letters_dummy");
        cursor = name_entry.cursor;
        slot = shell_find_image(item, cursor);
        slot->texture = 0;
        return;
    }
    if (image_id == 0x1B)
    {
        if (name_entry.text[0] == 0)
            return;
        shell_session.has_profile = 1;
        for (uint32 i = 0; i < sizeof(name_entry.text); ++i)
        {
            player_progress.name[i] = name_entry.text[i];
            if (!name_entry.text[i])
                break;
        }
        shell_fade_out();
        return;
    }
    group = screen->layers[0];
    cursor = name_entry.cursor;
    character = (sint16)selected_image->width;
    name_entry.text[cursor] = (uint8)character;
    glyph = group->first_image;
    while (glyph != 0)
    {
        if ((sint16)glyph->height == 0x309 && (sint16)glyph->width == character)
        {
            SHELL_TEXTURE_LIST *binding;
            item = shell_find_group(screen, "m_letters_dummy");
            cursor = name_entry.cursor;
            slot = shell_find_image(item, cursor);
            binding = glyph->texture;
            slot->texture = binding;
            break;
        }
        glyph = glyph->next;
    }
    cursor = name_entry.cursor + 1;
    name_entry.cursor = cursor;
    if ((sint32)cursor >= 10)
        name_entry.cursor = 9;
}

/* full shell MIPS and Ghidra baseline: nine words */
void name_entry_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80076330, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}

/* full recovered shell MIPS and fresh Ghidra baseline: 291 words */
uint32 name_entry_input(SCREEN_STATE *screen)
{
    uint8 active;
    FUNCTION_MARKER(0x80076354, "SHELL.BIN");
    active = screen_transition.input_enabled;
    if (active == 0)
        return 0;
    if ((shell_consume_button(7) & 255) != 0)
    {
        SHELL_GROUP *selected = screen->selected;
        SHELL_IMAGE *image = selected->image;
        uint32 image_id = image->index;
        sint32 sample = image_id == 0x12 ? 17 : image_id == 0x1B ? 24 : 15;
        shell_play_sample(sample);
        return 10;
    }
    if ((shell_consume_button(6) & 255) != 0)
    {
        shell_play_sample(6);
        return 11;
    }
    if ((shell_consume_button(0) & 255) != 0 || (shell_consume_button(16) & 255) != 0)
    {
        shell_play_sample(5);
        return 7;
    }
    if ((shell_consume_button(1) & 255) != 0 || (shell_consume_button(17) & 255) != 0)
    {
        shell_play_sample(5);
        return 8;
    }
    if ((shell_consume_button(2) & 255) != 0 || (shell_consume_button(14) & 255) != 0)
    {
        shell_play_sample(5);
        return 6;
    }
    if ((shell_consume_button(3) & 255) != 0 || (shell_consume_button(15) & 255) != 0)
    {
        shell_play_sample(5);
        return 5;
    }
    return 0;
}

#include "batch.h"

void gallery_menu_draw(SCREEN_STATE *screen)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *node, *next;
    uint32 index, selected, hidden, text_value;
    FUNCTION_MARKER(0x8004F5A8, "SHELL.BIN");
    group = screen->layers[0];
    node = shell_find_image(group, 3);
    for (index = 0; index < 10; ++index)
    {
        selected = screen->gallery_selection;
        hidden = 1;
        if (selected != 0xFFFFFFFF && node->index == selected + 3)
            hidden = 0;
        node->hidden = hidden;
        node = node->next;
    }
    node = shell_find_image(group, 13);
    selected = screen->selected->index;
    if (selected == 0 && screen->gallery_selection != 0xFFFFFFFF)
        text_value = 10;
    else
        text_value = 0xFFFFFFFF;
    next = node->next;
    node->color.duration = text_value;
    next->color.duration = text_value;
    shell_draw_screen(screen, 0);
}

uint32 gallery_menu_input(SCREEN_STATE *screen)
{
    SHELL_GROUP *selected;
    FUNCTION_MARKER(0x8004F72C, "SHELL.BIN");
    if (!screen_transition.input_enabled) return 0;
    if (shell_consume_button(6) & 255)
    {
        selected = screen->selected;
        if (!selected->index)
        {
            shell_play_sample(7);
            return 7;
        }
        shell_play_sample(5);
        return 8;
    }
    if (((shell_consume_button(12) & 255) || (shell_consume_button(7) & 255)) &&
        screen->gallery_selection != 0xFFFFFFFF)
    {
        selected = screen->selected;
        if (!selected->index)
        {
            shell_play_sample(5);
            return 9;
        }
        return 2;
    }
    if (((shell_consume_button(1) & 255) || (shell_consume_button(17) & 255) ||
        (shell_consume_button(3) & 255) || (shell_consume_button(15) & 255)) &&
        screen->gallery_selection != 0xFFFFFFFF)
    {
        shell_play_sample(5);
        selected = screen->selected;
        return selected->index ? 10 : 6;
    }
    if (((shell_consume_button(0) & 255) || (shell_consume_button(16) & 255) ||
        (shell_consume_button(2) & 255) || (shell_consume_button(14) & 255)) &&
        screen->gallery_selection != 0xFFFFFFFF)
    {
        shell_play_sample(5);
        selected = screen->selected;
        return selected->index ? 10 : 5;
    }
    return 0;
}

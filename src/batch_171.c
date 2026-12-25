#include "batch.h"
#include <stdlib.h>

void developer_show_missions(SCREEN_STATE *screen)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *image;
    uint32 index;
    FUNCTION_MARKER(0x800700E8, "SHELL.BIN");
    group = screen->layers[0];
    image = shell_find_image(group, 3);
    for (index = 0; index < 16; ++index) {
        image->hidden = 0;
        image = image->next;
    }
}

void developer_show_stages(SCREEN_STATE *screen, uint32 category)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *image;
    uint32 skip, index;
    FUNCTION_MARKER(0x80070178, "SHELL.BIN");
    developer_hide_images(screen);
    group = screen->layers[0];
    image = shell_find_image(group, 19);
    skip = category * 10;
    if ((sint32)skip > 0) {
        for (index = 0; index < skip; ++index) {
            image = image->next;
        }
    }
    for (index = 0; index < 10; ++index) {
        image->hidden = 0;
        image = image->next;
    }
}

void developer_set_page(SCREEN_STATE *screen, uint32 mode, uint32 category)
{
    SHELL_GROUP *first, *item, *selected;
    uint32 index, last, offset;
    static const uint8 enabled[8][4] = {
        {1, 1, 1, 0},
        {1, 1, 1, 1},
        {1, 1, 1, 1},
        {1, 1, 1, 0},
        {1, 1, 1, 1},
        {1, 1, 1, 0},
        {1, 1, 1, 0},
        {1, 1, 1, 1},
    };
    sint32 saved_id;
    FUNCTION_MARKER(0x80070260, "SHELL.BIN");
    first = shell_find_group(screen, "m_dev_i_m0");
    screen->selected = first;
    item = first;
    for (index = 0; index < 12; ++index) {
        item->disabled = 1;
        item = item->next;
    }
    developer_hide_images(screen);
    if (!mode) {
        item = first;
        for (index = 0; index < 8; ++index) {
            item->disabled = 0;
            item = item->next;
        }
        developer_show_missions(screen);
        screen->selection = &developer_menu.category;
        saved_id = (sint32)developer_menu.saved_category;
        selected = 0;
        if (screen && saved_id >= 0) {
            last = screen->group_count - 1;
            if ((sint32)last >= saved_id) {
                selected = screen->first_group;
                while (selected) {
                    if (selected->index == saved_id) break;
                    selected = selected->next;
                }
            }
        }
        screen->selected = selected;
        return;
    }
    item = first;
    for (index = 0; index < 8; ++index) {
        item->disabled = 1;
        item = item->next;
    }
    item = shell_find_group(screen, "m_dev_i_sm0");
    screen->selected = item;
    offset = category << 2;
    /* the reviewed menu has eight four-byte category rows */
    if (offset > 28) abort();
    for (index = 0; index < 4; ++index) {
        item->disabled = enabled[offset >> 2][index] == 0;
        item = item->next;
    }
    developer_show_stages(screen, category);
    screen->selection = NULL;
}

uint32 developer_input(SCREEN_STATE *screen)
{
    uint8 active;
    uint32 category, group, stage;
    FUNCTION_MARKER(0x80070644, "SHELL.BIN");
    active = screen_transition.input_enabled;
    if (!active) return 0;
    if ((uint8)shell_consume_button(7)) {
        shell_play_sample(6);
        if (developer_menu.choosing_stage) {
            category = developer_menu.category;
            group = missions[category].record;
            stage = developer_menu.stage;
            level_selection.level = stage;
            level_selection.mission = group;
            shell_prepare_level(3);
            return 5;
        }
        category = developer_menu.category;
        developer_menu.choosing_stage = 1;
        developer_menu.saved_category = category;
        developer_set_page(screen, 1, category);
    }
    if ((uint8)shell_consume_button(6)) {
        shell_play_sample(7);
        if (developer_menu.choosing_stage != 1) return 6;
        developer_menu.choosing_stage = 0;
        developer_set_page(screen, 0, 0);
    }
    if ((uint8)shell_consume_button(0) || (uint8)shell_consume_button(16)) {
        shell_play_sample(5);
        return 3;
    }
    if ((uint8)shell_consume_button(1) || (uint8)shell_consume_button(17)) {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

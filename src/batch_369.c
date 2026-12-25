#include "batch.h"

uint32 play_menu_input(SCREEN_STATE *screen)
{
    SHELL_GROUP *group, *selected_item, *item;
    SHELL_IMAGE *node, *image10 = 0, *image9 = 0;
    uint32 enabled, visible, selected_kind;
    FUNCTION_MARKER(0x80058444, "SHELL.BIN");
    enabled = screen_transition.input_enabled;
    if (!enabled) return 0;
    group = screen->layers[0];
    if (!group) group = screen->layers[0];
    else if ((sint32)(group->image_count - 1) >= 10) {
        node = group->first_image;
        while (node) {
            if (node->index == 10) {
                image10 = node;
                break;
            }
            node = node->next;
        }
        group = screen->layers[0];
    }
    if (group && (sint32)(group->image_count - 1) >= 9) {
        node = group->first_image;
        while (node) {
            if (node->index == 9) {
                image9 = node;
                break;
            }
            node = node->next;
        }
    }
    visible = (shell_pad_mode(0) == 3 || shell_pad_mode(1) == 3) ? 0 : 1;
    image10->hidden = visible;
    image9->hidden = visible;
    if ((shell_consume_button(12) & 255) || (shell_consume_button(7) & 255)) {
        selected_item = screen->selected;
        selected_kind = selected_item->index;
        if (selected_kind == 3) shell_play_sample(47);
        else if (!selected_kind && (shell_pad_mode(0) == 3 || shell_pad_mode(1) == 3)) {
            shell_play_sample(23);
            return 0;
        } else shell_play_sample(6);
        return 2;
    }
    if (shell_consume_button(6) & 255) {
        item = 0;
        if (screen && (sint32)(screen->group_count - 1) >= 2) {
            item = screen->first_group;
            while (item && item->index != 2) {
                item = item->next;
            }
        }
        screen->selected = item;
        shell_play_sample(7);
        return 2;
    }
    if ((shell_consume_button(2) & 255) || (shell_consume_button(14) & 255)) {
        shell_play_sample(5);
        return 3;
    }
    if ((shell_consume_button(3) & 255) || (shell_consume_button(15) & 255)) {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

uint32 uniform_menu_input(SCREEN_STATE *screen)
{
    uint32 enabled;
    FUNCTION_MARKER(0x8005BE94, "SHELL.BIN");
    enabled = screen_transition.input_enabled;
    if (!enabled) return 0;
    if (shell_consume_button(23) & 255) {
        if (uniform_choices[0].confirmed) return 11;
        if (!uniform_choices[1].confirmed) {
            shell_play_sample(7);
            return 2;
        }
    }
    if (shell_consume_button(31) & 255) {
        if (uniform_choices[1].confirmed) return 12;
        if (!uniform_choices[0].confirmed) {
            shell_play_sample(7);
            return 2;
        }
    }
    if (shell_consume_button(22) & 255) return 9;
    if (shell_consume_button(30) & 255) return 10;
    if (((shell_consume_button(18) & 255) || (shell_consume_button(20) & 255)) && !uniform_choices[0].confirmed) return 6;
    if (((shell_consume_button(19) & 255) || (shell_consume_button(21) & 255)) && !uniform_choices[0].confirmed) return 5;
    if (((shell_consume_button(26) & 255) || (shell_consume_button(28) & 255)) && !uniform_choices[1].confirmed) return 8;
    if (((shell_consume_button(27) & 255) || (shell_consume_button(29) & 255)) && !uniform_choices[1].confirmed) return 7;
    return 0;
}

uint32 war_menu_input(SCREEN_STATE *screen)
{
    SHELL_GROUP *selected_item;
    uint32 enabled, primary, secondary = 0, pressed, selected_kind;
    FUNCTION_MARKER(0x8005CDCC, "SHELL.BIN");
    enabled = screen_transition.input_enabled;
    if (!enabled) return 0;
    if (war_menu.confirming) {
        if (shell_consume_button(6) & 255) {
            shell_play_sample(7);
            return 11;
        }
        if ((shell_consume_button(2) & 255) || (shell_consume_button(14) & 255) ||
            (shell_consume_button(3) & 255) || (shell_consume_button(15) & 255)) {
            shell_play_sample(5);
            return 12;
        }
        if (!((shell_consume_button(22) & 255) || (shell_consume_button(24) & 255) ||
              (shell_consume_button(30) & 255) || (shell_consume_button(32) & 255))) return 0;
        if (war_menu.choice == 5) {
            shell_play_sample(6);
            return 13;
        }
        shell_play_sample(7);
        return 11;
    }
    if (shell_consume_button(6) & 255) {
        shell_play_sample(7);
        return 7;
    }
    primary = shell_consume_button(22) & 255;
    pressed = primary;
    if (!pressed) {
        secondary = shell_consume_button(24) & 255;
        pressed = secondary;
    }
    if (!pressed) pressed = shell_consume_button(30) & 255;
    if (!pressed) pressed = shell_consume_button(32) & 255;
    if (pressed) {
        selected_item = screen->selected;
        selected_kind = selected_item->index;
        switch (selected_kind) {
        case 0: shell_play_sample(34); return 2;
        case 1: shell_play_sample(33); return 2;
        case 2: shell_play_sample(31); return 2;
        case 3: shell_play_sample(32); return 2;
        }
        if (primary || secondary) {
            if (shell_session.unsaved) {
                shell_play_sample(32);
                war_menu.confirming = 1;
                return 10;
            }
            shell_play_sample(6);
            return 2;
        }
        shell_play_sample(23);
        return 0;
    }
    if ((shell_consume_button(2) & 255) || (shell_consume_button(14) & 255)) {
        shell_play_sample(5);
        return 3;
    }
    if ((shell_consume_button(3) & 255) || (shell_consume_button(15) & 255)) {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

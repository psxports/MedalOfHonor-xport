#include "psx.h"
#include "batch.h"
#include "game_shell_signatures.h"
#include "xport_trace.h"

void shell_draw_group_selection(SHELL_GROUP *group, uint32 mode)
{
    SHELL_IMAGE *item;
    FUNCTION_MARKER(0x8004C710u, "SHELL.BIN");
    if (!group)
        return;
    item = group->single_image;
    if (item)
        shell_draw_image(item, mode);
    item = group->image;
    if (item)
        shell_draw_image(item, mode);
    if (group->single_widget)
        shell_draw_widget(group->single_widget);
    if (group->widget)
        shell_draw_widget(group->widget);
}

void shell_draw_selection_when_focused(SHELL_GROUP *group, uint32 mode)
{
    SHELL_IMAGE *current;
    uint32 primary;
    FUNCTION_MARKER(0x8004C7A0, "SHELL.BIN");
    if (!group)
        return;
    primary = group->owner->selected == group;
    current = group->single_image;
    if (current)
        shell_draw_image(current, mode);
    if (primary)
    {
        current = group->image;
        if (current)
            shell_draw_image(current, mode);
    }
    if (group->single_widget)
        shell_draw_widget(group->single_widget);
    if (primary)
    {
        if (group->widget)
            shell_draw_widget(group->widget);
    }
}

void shell_draw_focus_alternatives(SHELL_GROUP *group, uint32 mode)
{
    SHELL_IMAGE *item;
    uint32 primary;
    FUNCTION_MARKER(0x8004C860, "SHELL.BIN");
    if (!group)
        return;
    primary = group->owner->selected == group;
    if (!primary)
    {
        item = group->single_image;
        if (item)
            shell_draw_image(item, mode);
    }
    if (primary)
    {
        item = group->image;
        if (item)
            shell_draw_image(item, mode);
    }
    if (group->owner->selected != group)
    {
        if (group->single_widget)
            shell_draw_widget(group->single_widget);
    }
    if (primary)
    {
        if (group->widget)
            shell_draw_widget(group->widget);
    }
}

void shell_draw_all_with_highlight(SHELL_GROUP *group)
{
    SHELL_IMAGE *item;
    uint32 primary, mode;
    FUNCTION_MARKER(0x8004C948, "SHELL.BIN");
    if (!group)
        return;
    primary = group->owner->selected == group;
    item = group->single_image;
    if (item)
        shell_draw_image(item, primary);
    if (group->single_widget)
        shell_draw_widget(group->single_widget);
    for (item = group->first_image; item; item = item->next)
    {
        mode = item == group->image;
        shell_draw_image(item, mode);
    }
    for (SHELL_WIDGET *widget = group->first_widget; widget; widget = widget->next)
    {
        shell_draw_widget(widget);
    }
}

void shell_draw_list_with_focus(SHELL_GROUP *group)
{
    SHELL_IMAGE *current;
    uint32 mode;
    FUNCTION_MARKER(0x8004CA40, "SHELL.BIN");
    if (!group)
        return;
    current = group->first_image;
    while (current)
    {
        mode = 0;
        if (current == group->image)
            mode = group->owner->selected == group;
        shell_draw_image(current, mode);
        current = current->next;
    }
    for (SHELL_WIDGET *widget = group->first_widget; widget; widget = widget->next)
    {
        shell_draw_widget(widget);
    }
}

void shell_draw_focused_selection(SHELL_GROUP *group)
{
    SHELL_IMAGE *item;
    FUNCTION_MARKER(0x8004CAF4u, "SHELL.BIN");
    if (!group || group != group->owner->selected)
        return;
    item = group->single_image;
    if (item)
        shell_draw_image(item, 1u);
    for (item = group->first_image; item; item = item->next)
    {
        if (item == group->image)
            shell_draw_image(item, 1u);
    }
    for (SHELL_WIDGET *widget = group->first_widget; widget; widget = widget->next)
    {
        if (widget == group->widget)
            shell_draw_widget(widget);
    }
}

void shell_draw_selection_end_color(SHELL_GROUP *group)
{
    SHELL_IMAGE *item;
    uint32 mode;
    FUNCTION_MARKER(0x8004CBC0, "SHELL.BIN");
    if (!group)
        return;
    item = group->single_image;
    if (item)
    {
        mode = group->owner->selected == group ? 2 : 0;
        shell_draw_image(item, mode);
    }
    for (item = group->first_image; item; item = item->next)
    {
        if (item == group->image)
        {
            mode = group->owner->selected == group ? 2 : 0;
            shell_draw_image(item, mode);
        }
    }
    for (SHELL_WIDGET *widget = group->first_widget; widget; widget = widget->next)
    {
        if (widget == group->widget)
            shell_draw_widget(widget);
    }
}

void shell_draw_all_group_items(SHELL_GROUP *group)
{
    SHELL_IMAGE *current;
    FUNCTION_MARKER(0x8004CCAC, "SHELL.BIN");
    if (!group)
        return;
    current = group->single_image;
    if (current)
        shell_draw_image(current, 1);
    if (group->single_widget)
        shell_draw_widget(group->single_widget);
    for (current = group->first_image; current; current = current->next)
    {
        shell_draw_image(current, 1);
    }
    for (SHELL_WIDGET *widget = group->first_widget; widget; widget = widget->next)
    {
        shell_draw_widget(widget);
    }
}

void shell_draw_selected_list_image(SHELL_GROUP *group)
{
    SHELL_IMAGE *item;
    FUNCTION_MARKER(0x8004CD58, "SHELL.BIN");
    if (!group)
        return;
    if (group == group->owner->selected)
    {
        item = group->single_image;
        if (item)
            shell_draw_image(item, 1);
    }
    for (item = group->first_image; item; item = item->next)
    {
        if (item == group->image)
            shell_draw_image(item, 1);
    }
}

void shell_draw_focused_images(SHELL_GROUP *group)
{
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8004CDECu, "SHELL.BIN");
    if (!group || group != group->owner->selected)
        return;
    image = group->single_image;
    if (image)
        shell_draw_image(image, 1u);
    for (image = group->first_image; image; image = image->next)
    {
        shell_draw_image(image, 1u);
    }
}

void shell_draw_current_image(SHELL_GROUP *group)
{
    SHELL_IMAGE *item;
    FUNCTION_MARKER(0x8004CE68, "SHELL.BIN");
    if (!group)
        return;
    if (group == group->owner->selected)
    {
        item = group->single_image;
        if (item)
            shell_draw_image(item, 1);
    }
    item = group->image;
    shell_draw_image(item, 1);
}

void shell_draw_list_when_focused(SHELL_GROUP *group)
{
    SHELL_IMAGE *item;
    FUNCTION_MARKER(0x8004CEC8, "SHELL.BIN");
    if (!group)
        return;
    item = group->single_image;
    if (item)
        shell_draw_image(item, 1);
    if (group == group->owner->selected)
    {
        for (item = group->first_image; item; item = item->next)
        {
            shell_draw_image(item, 1);
        }
    }
}

void shell_draw_highlight_on_focus(SHELL_GROUP *group)
{
    SHELL_IMAGE *item;
    uint32 mode;
    FUNCTION_MARKER(0x8004CF44, "SHELL.BIN");
    if (!group)
        return;
    item = group->single_image;
    if (item)
        shell_draw_image(item, 1);
    item = group->image;
    if (item)
    {
        mode = group == group->owner->selected;
        shell_draw_image(item, mode);
    }
}

uint32 shell_draw_groups(SCREEN_STATE *screen, uint32 override)
{
    SHELL_GROUP *group;
    uint32 mode, active;
    FUNCTION_MARKER(0x8004C51Cu, "SHELL.BIN");
    if (!screen || override >= 16u)
        return (uint32)-2;
    if (override == 4u)
    {
        group = screen->selected;
        if (!group->hidden)
            shell_draw_group_selection(group, 1u);
        return 0u;
    }
    for (group = screen->first_group; group; group = group->next)
    {
        active = group == screen->selected || group->highlight;
        mode = override ? override : group->draw_mode;
        if (group->hidden)
            continue;
        if (mode < 1u || mode > 15u)
            return (uint32)-10;
        if (mode == 7u)
            active = 1u;
        switch (mode)
        {
            case 1:
            case 4:
            case 7:
                shell_draw_group_selection(group, active);
                break;
            case 2:
                shell_draw_selection_when_focused(group, active);
                break;
            case 3:
                shell_draw_focus_alternatives(group, active);
                break;
            case 5:
                shell_draw_all_with_highlight(group);
                break;
            case 6:
                shell_draw_list_with_focus(group);
                break;
            case 8:
                shell_draw_focused_selection(group);
                break;
            case 9:
                shell_draw_selection_end_color(group);
                break;
            case 10:
                shell_draw_all_group_items(group);
                break;
            case 11:
                shell_draw_selected_list_image(group);
                break;
            case 12:
                shell_draw_focused_images(group);
                break;
            case 13:
                shell_draw_current_image(group);
                break;
            case 14:
                shell_draw_list_when_focused(group);
                break;
            case 15:
                shell_draw_highlight_on_focus(group);
                break;
        }
    }
    return 0u;
}

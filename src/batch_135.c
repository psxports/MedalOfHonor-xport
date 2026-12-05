#include "batch.h"

void sub_8004CBC0(uint32 group)
{
    uint32 owner, item, mode;
    FUNCTION_MARKER(0x8004CBC0, "SHELL.BIN");
    if (!group) return;
    item = r_u32(group + 0x70);
    owner = r_u32(group + 0xB8);
    if (item)
    {
        mode = r_u32(owner + 0x1C) == group ? 2 : 0;
        shell_sub_8004CFB4(item, mode);
    }
    for (item = r_u32(group + 0x78); item; item = r_u32(item + 0xD0))
    {
        if (item == r_u32(group + 0x74))
        {
            mode = r_u32(owner + 0x1C) == group ? 2 : 0;
            shell_sub_8004CFB4(item, mode);
        }
    }
    for (item = r_u32(group + 0x90); item; item = r_u32(item + 0x138))
        if (item == r_u32(group + 0x8C)) shell_sub_8004D508(item);
}

void sub_8004CD58(uint32 group)
{
    uint32 item;
    FUNCTION_MARKER(0x8004CD58, "SHELL.BIN");
    if (!group) return;
    if (group == r_u32(r_u32(group + 0xB8) + 0x1C))
    {
        item = r_u32(group + 0x70);
        if (item) shell_sub_8004CFB4(item, 1);
    }
    for (item = r_u32(group + 0x78); item; item = r_u32(item + 0xD0))
        if (item == r_u32(group + 0x74)) shell_sub_8004CFB4(item, 1);
}

void sub_8004CE68(uint32 group)
{
    uint32 item;
    FUNCTION_MARKER(0x8004CE68, "SHELL.BIN");
    if (!group) return;
    if (group == r_u32(r_u32(group + 0xB8) + 0x1C))
    {
        item = r_u32(group + 0x70);
        if (item) shell_sub_8004CFB4(item, 1);
    }
    item = r_u32(group + 0x74);
    shell_sub_8004CFB4(item, 1);
}

void sub_8004CEC8(uint32 group)
{
    uint32 owner, item;
    FUNCTION_MARKER(0x8004CEC8, "SHELL.BIN");
    if (!group) return;
    item = r_u32(group + 0x70);
    owner = r_u32(group + 0xB8);
    if (item) shell_sub_8004CFB4(item, 1);
    if (group == r_u32(owner + 0x1C))
        for (item = r_u32(group + 0x78); item; item = r_u32(item + 0xD0))
            shell_sub_8004CFB4(item, 1);
}

void sub_8004CF44(uint32 group)
{
    uint32 owner, item, mode;
    FUNCTION_MARKER(0x8004CF44, "SHELL.BIN");
    if (!group) return;
    item = r_u32(group + 0x70);
    owner = r_u32(group + 0xB8);
    if (item) shell_sub_8004CFB4(item, 1);
    item = r_u32(group + 0x74);
    if (item)
    {
        mode = group == r_u32(owner + 0x1C);
        shell_sub_8004CFB4(item, mode);
    }
}

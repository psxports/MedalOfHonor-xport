#include "batch.h"

void sub_8004C860(uint32 group, uint32 mode)
{
    uint32 owner, primary, item;
    FUNCTION_MARKER(0x8004C860, "SHELL.BIN");
    if (!group) return;
    owner = r_u32(group + 0xB8);
    primary = r_u32(owner + 0x1C) == group;
    if (!primary)
    {
        item = r_u32(group + 0x70);
        if (item) shell_sub_8004CFB4(item, mode);
    }
    if (primary)
    {
        item = r_u32(group + 0x74);
        if (item) shell_sub_8004CFB4(item, mode);
    }
    if (r_u32(owner + 0x1C) != group)
    {
        item = r_u32(group + 0x88);
        if (item) shell_sub_8004D508(item);
    }
    if (primary)
    {
        item = r_u32(group + 0x8C);
        if (item) shell_sub_8004D508(item);
    }
}

void sub_8004C948(uint32 group)
{
    uint32 primary, item, mode;
    FUNCTION_MARKER(0x8004C948, "SHELL.BIN");
    if (!group) return;
    primary = r_u32(r_u32(group + 0xB8) + 0x1C) == group;
    item = r_u32(group + 0x70);
    if (item) shell_sub_8004CFB4(item, primary);
    item = r_u32(group + 0x88);
    if (item) shell_sub_8004D508(item);
    for (item = r_u32(group + 0x78); item; item = r_u32(item + 0xD0))
    {
        mode = item == r_u32(group + 0x74);
        shell_sub_8004CFB4(item, mode);
    }
    for (item = r_u32(group + 0x90); item; item = r_u32(item + 0x138))
        shell_sub_8004D508(item);
}

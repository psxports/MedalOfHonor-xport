#include "batch.h"

/* full shell MIPS and Ghidra baseline: 197 words */
void postmission_show_hit_group(SCREEN_STATE *screen)
{
    uint32 counts[5];
    uint32 special_count;
    uint32 total_count;
    uint32 maximum = 0;
    uint32 best = 0;
    uint32 index;
    SHELL_GROUP *item;
    uint32 remainder = 0;
    uint32 first_image = 13;
    uint32 image_id;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x80073690, "SHELL.BIN");
    counts[0] = mission_stats.hit_groups[0];
    special_count = mission_stats.part_hits[7];
    counts[3] = mission_stats.hit_groups[3];
    counts[4] = mission_stats.hit_groups[2];
    total_count = mission_stats.hit_groups[1];
    counts[1] = total_count - special_count;
    counts[2] = special_count;
    for (index = 0; index < 5; ++index)
    {
        if (counts[index] >= maximum)
        {
            maximum = counts[index];
            best = index;
        }
    }
    item = shell_find_group(screen, "m_pmeval_gun_pmeval");
    if (maximum == 0)
    {
        item->hidden = 1;
        return;
    }
    /* the existing RNG boundary returns a value in 0..32767 */
    switch (best)
    {
    case 0:
        remainder = random_next() % 5;
        first_image = 13;
        break;
    case 1:
        remainder = random_next() % 4;
        first_image = 5;
        break;
    case 2:
        remainder = random_next() % 4;
        first_image = 9;
        break;
    case 3:
        remainder = random_next() % 3;
        first_image = 2;
        break;
    case 4:
        remainder = random_next() % 2;
        first_image = 0;
        break;
    }
    item->hidden = 0;
    image_id = remainder + first_image;
    image = shell_find_image(item, image_id);
    item->image = image;
}

/* full shell MIPS and Ghidra baseline: 94 words */
void postmission_show_stage(SCREEN_STATE *screen)
{
    uint32 mission;
    uint32 stage;
    SHELL_GROUP *item;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x800739A4, "SHELL.BIN");
    mission = shell_session.mission + 1;
    stage = shell_session.stage + 1;
    item = shell_find_group(screen, "m_pmeval_mission");
    image = item->first_image;
    while (image != 0)
    {
        uint8 hidden = 1;
        if ((uint32)(sint16)image->width == mission)
        {
            if ((uint32)(sint16)image->height == stage)
                hidden = 0;
        }
        image->hidden = hidden;
        image = image->next;
    }
}

/* full shell MIPS and Ghidra baseline: 116 words */
void postmission_show_favorite_weapon(SCREEN_STATE *screen)
{
    uint16 maximum = 0;
    uint32 best = 0;
    uint32 index;
    SHELL_GROUP *item;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x80073B1C, "SHELL.BIN");
    for (index = 0; index < 14; ++index)
    {
        /* the final sample overlaps the high half of the first mission record */
        sint16 count = index < 13 ? (sint16)mission_result.weapons[index].count : (sint16)(missions[0].record >> 16);
        sint32 greater = (sint16)maximum < count;
        uint16 raw_count = index < 13 ? mission_result.weapons[index].count : (uint16)(missions[0].record >> 16);
        if (greater)
        {
            maximum = raw_count;
            best = index;
        }
    }
    item = shell_find_group(screen, "m_pmeval_fav_weapon");
    if ((sint32)((uint32)maximum << 16) <= 0)
    {
        item->hidden = 1;
        return;
    }
    item->hidden = 0;
    image = shell_find_image(item, best);
    item->image = image;
}

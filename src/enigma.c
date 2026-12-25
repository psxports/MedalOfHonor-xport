#include <string.h>

#include "batch.h"

typedef struct
{
    uint32 cursor, timer, cycles;
    char text[11];
    uint8 change_scene, visible, rejected, accepted, armed;
} ENIGMA_STATE;

static ENIGMA_STATE enigma;

void enigma_reset(void)
{
    enigma = (ENIGMA_STATE){0};
}

void enigma_disarm(void)
{
    enigma.armed = 0;
}

static void enigma_enter_symbol(SCREEN_STATE *screen);
static void enigma_apply_code(SCREEN_STATE *screen);
static sint32 enigma_find_code(SCREEN_STATE *screen, const char *name);
static void enigma_select_scene(SCREEN_STATE *screen, uint32 code);
static void enigma_set_flag(SCREEN_STATE *unused, uint32 bit);
static void enigma_unlock_gallery(SCREEN_STATE *screen, uint32 code);
static void enigma_unlock_mission(SCREEN_STATE *screen, uint32 code);
static void enigma_unlock_character(SCREEN_STATE *screen, uint32 code);
static void enigma_unlock_map(SCREEN_STATE *screen, uint32 code);
static void enigma_apply_all(SCREEN_STATE *screen, uint32 code);
static void enigma_enable_captain_dye(SCREEN_STATE *screen, uint32 code);

static const struct
{
    const char *name;
    void (*apply)(SCREEN_STATE *screen, uint32 code);
} codes[] = {
    {"DENNISMODE", enigma_set_flag          },
    {"SPRECHEN",   enigma_set_flag          },
    {"BRADALARM",  enigma_set_flag          },
    {"TRACERON",   enigma_set_flag          },
    {"ICOSIDODEC", enigma_set_flag          },
    {"GOBLUE",     enigma_set_flag          },
    {"BADCOPSHOW", enigma_set_flag          },
    {"MOSTMEDALS", enigma_set_flag          },
    {"INVASION",   enigma_unlock_gallery    },
    {"BIGGRETA",   enigma_unlock_gallery    },
    {"DASBOOT",    enigma_unlock_gallery    },
    {"STUKA",      enigma_unlock_gallery    },
    {"KOMET",      enigma_unlock_gallery    },
    {"TWOSIXTWO",  enigma_unlock_gallery    },
    {"MISSLEAGE",  enigma_unlock_gallery    },
    {"VICTORYDAY", enigma_unlock_gallery    },
    {"COOLCHICK",  enigma_select_scene      },
    {"AJRULES",    enigma_select_scene      },
    {"DWIGALLERY", enigma_select_scene      },
    {"DWIMOHTEAM", enigma_select_scene      },
    {"RETTUNG",    enigma_unlock_mission    },
    {"ZERSTOREN",  enigma_unlock_mission    },
    {"BOOTSINKT",  enigma_unlock_mission    },
    {"SENFGAS",    enigma_unlock_mission    },
    {"SCHWERES",   enigma_unlock_mission    },
    {"SICHERUNG",  enigma_unlock_mission    },
    {"EINSICKERN", enigma_unlock_mission    },
    {"GESAMTHEIT", enigma_unlock_mission    },
    {"GUNTHER",    enigma_unlock_character  },
    {"JIMMY",      enigma_unlock_character  },
    {"ROBBIE",     enigma_unlock_character  },
    {"MANON",      enigma_unlock_character  },
    {"ULF",        enigma_unlock_character  },
    {"HELMUT",     enigma_unlock_character  },
    {"HEINRICH",   enigma_unlock_character  },
    {"WECANDOIT",  enigma_unlock_character  },
    {"EVILKURT",   enigma_unlock_character  },
    {"INTHENAVY",  enigma_unlock_character  },
    {"TIREDJOHAN", enigma_unlock_character  },
    {"DASBOOTY",   enigma_unlock_character  },
    {"MANLYMAN",   enigma_unlock_character  },
    {"SCARYKARL",  enigma_unlock_character  },
    {"HOODDOWN",   enigma_unlock_character  },
    {"ROCKETMAN",  enigma_unlock_character  },
    {"ARTCRITIC",  enigma_unlock_character  },
    {"COOLSHADES", enigma_unlock_character  },
    {"HOODUP",     enigma_unlock_character  },
    {"BIGFATMAN",  enigma_unlock_character  },
    {"FINESTHOUR", enigma_unlock_character  },
    {"HERRZOMBIE", enigma_unlock_character  },
    {"BEACHBALL",  enigma_unlock_character  },
    {"WOOFWOOF",   enigma_unlock_character  },
    {"IKEANDKEN",  enigma_unlock_character  },
    {"NUTCRACKER", enigma_unlock_character  },
    {"SSPIELBERG", enigma_unlock_character  },
    {"PAYBACK",    enigma_unlock_character  },
    {"MACOOCOO",   enigma_unlock_map        },
    {"SPYSCHOOL",  enigma_unlock_map        },
    {"SMPSMDMILK", enigma_apply_all         },
    {"URLINGAMBE", enigma_apply_all         },
    {"CAPTAINDYE", enigma_enable_captain_dye},
};

void enigma_open(SCREEN_STATE *screen)
{
    static const sint32 ids[6] = {29, 31, 30, 32, 34, 33};
    sint32 index;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x80046914, "SHELL.BIN");
    shell_load_screen_resource(screen, "data\\scr2\\menigma.rsc", 0);
    enigma.cursor = 0;
    memset(enigma.text, 0, sizeof(enigma.text));
    for (index = 0; index < 6; ++index)
    {
        image = shell_find_image(screen->layers[0], ids[index]);
        image->hidden = 1;
    }
    enigma.rejected = 0;
    enigma.accepted = 0;
    enigma.change_scene = 0;
}

void enigma_clear_letters(SCREEN_STATE *screen)
{
    SHELL_GROUP *item;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x80046BEC, "SHELL.BIN");
    item = shell_find_group(screen, "m_letters_dummy");
    image = item->first_image;
    while (image)
    {
        image->texture = 0;
        image = image->next;
    }
    shell_release_screen_resources(screen);
}

void enigma_close(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80046D2C, "SHELL.BIN");
    enigma_clear_letters(screen);
}

static void enigma_event_blink(SCREEN_STATE *screen, const sint32 *ids)
{
    SHELL_IMAGE *image;
    uint32 cycles;
    sint32 index;
    enigma.visible = !enigma.visible;
    for (index = 0; index < 3; ++index)
    {
        image = shell_find_image(screen->layers[0], ids[index]);
        image->hidden = !enigma.visible;
    }
    cycles = enigma.cycles;
    enigma.timer = 5;
    enigma.cycles = cycles + 1;
}

void enigma_handle_event(SCREEN_STATE *screen, uint32 event)
{
    static const sint32 accepted_ids[3] = {29, 31, 30};
    static const sint32 rejected_ids[3] = {32, 34, 33};
    SHELL_GROUP *item;
    SHELL_IMAGE *image;
    uint32 timer;
    sint32 index;
    FUNCTION_MARKER(0x80046D5C, "SHELL.BIN");
    if (!screen_transition.complete)
        return;
    if (screen_transition.direction == 2)
    {
        screen->leave = 1;
        if (enigma.change_scene)
            shell_screens.active = shell_find_screen("m_dwiemp");
        else
        {
            item = screen->selected;
            shell_screens.active = item->target;
        }
        return;
    }
    if (enigma.accepted)
    {
        timer = enigma.timer;
        enigma.timer = timer - 1;
        if ((sint32)timer <= 0)
            enigma_event_blink(screen, accepted_ids);
        if ((sint32)enigma.cycles >= 5)
        {
            enigma_apply_code(screen);
            shell_fade_out();
        }
        return;
    }
    if (enigma.rejected)
    {
        timer = enigma.timer;
        enigma.timer = timer - 1;
        if ((sint32)timer <= 0)
            enigma_event_blink(screen, rejected_ids);
        if ((sint32)enigma.cycles >= 5)
        {
            for (index = 0; index < 3; ++index)
            {
                image = shell_find_image(screen->layers[0], rejected_ids[index]);
                image->hidden = 1;
            }
            enigma.rejected = 0;
        }
    }
    if (event == 2)
    {
        shell_fade_out();
        return;
    }
    if (event == 5)
    {
        shell_cycle_image(screen->selected, 1, NULL);
        return;
    }
    if (event == 6)
    {
        shell_cycle_image(screen->selected, 0, NULL);
        return;
    }
    if (event == 8)
    {
        item = screen->selected;
        image = item->image;
        if (!image->next)
        {
            for (index = 0; index < 9; ++index)
            {
                shell_cycle_image(screen->selected, 1, NULL);
            }
        }
        else
        {
            for (index = 0; index < 9; ++index)
            {
                shell_cycle_image(screen->selected, 1, NULL);
            }
            item = screen->selected;
            image = item->image;
            if ((sint32)image->index < 9 || !image->next)
                shell_cycle_image(item, 1, NULL);
        }
        return;
    }
    if (event == 10)
    {
        enigma_enter_symbol(screen);
        return;
    }
    if (event == 7)
    {
        item = screen->selected;
        image = item->image;
        if (!image->next)
        {
            for (index = 0; index < 9; ++index)
            {
                shell_cycle_image(screen->selected, 0, NULL);
            }
            shell_cycle_image(screen->selected, 0, NULL);
        }
        else
        {
            if ((sint32)image->index < 9)
                shell_cycle_image(item, 0, NULL);
            for (index = 0; index < 9; ++index)
            {
                shell_cycle_image(screen->selected, 0, NULL);
            }
        }
    }
}

static void enigma_enter_symbol(SCREEN_STATE *screen)
{
    static const sint32 accepted_ids[3] = {29, 31, 30};
    static const sint32 rejected_ids[3] = {32, 34, 33};
    SHELL_GROUP *selected, *item, *group;
    SHELL_IMAGE *image, *target, *glyph;
    uint32 id, next_index;
    sint32 index, result, position;
    sint16 character;
    FUNCTION_MARKER(0x80047EE4, "SHELL.BIN");
    selected = screen->selected;
    image = selected->image;
    id = image->index;
    if (id == 18)
    {
        index = (sint32)enigma.cursor;
        if (index < 9 || !enigma.text[index])
            enigma.cursor = index > 0 ? (uint32)index - 1 : 0;
        enigma.text[enigma.cursor] = 0;
        item = shell_find_group(screen, "m_letters_dummy");
        target = shell_find_image(item, enigma.cursor);
        target->texture = 0;
        return;
    }
    if (id == 27)
    {
        result = enigma_find_code(screen, enigma.text);
        if (result >= 0)
        {
            for (position = 0; position < 3; ++position)
            {
                target = shell_find_image(screen->layers[0], accepted_ids[position]);
                target->hidden = 0;
            }
            shell_play_sample(16);
            enigma.accepted = 1;
            enigma.rejected = 0;
        }
        else
        {
            for (position = 0; position < 3; ++position)
            {
                target = shell_find_image(screen->layers[0], rejected_ids[position]);
                target->hidden = 0;
            }
            shell_play_sample(22);
            enigma.accepted = 0;
            enigma.rejected = 1;
            enigma.armed = 0;
        }
        enigma.timer = 5;
        enigma.visible = 1;
        enigma.cycles = 0;
        return;
    }

    group = screen->layers[0];
    index = (sint32)enigma.cursor;
    character = (sint16)image->width;
    enigma.text[index] = (char)(uint8)character;
    for (glyph = group->first_image; glyph; glyph = glyph->next)
    {
        if ((sint16)glyph->height == 0x309 && (sint16)glyph->width == character)
        {
            item = shell_find_group(screen, "m_letters_dummy");
            target = shell_find_image(item, enigma.cursor);
            target->texture = glyph->texture;
            break;
        }
    }
    next_index = enigma.cursor + 1;
    enigma.cursor = next_index;
    if ((sint32)next_index >= 10)
        enigma.cursor = 9;
}

static void enigma_apply_code(SCREEN_STATE *screen)
{
    sint32 index;
    FUNCTION_MARKER(0x80048658, "SHELL.BIN");
    index = enigma_find_code(screen, enigma.text);
    /* legacy repair: an unmatched name must not dispatch preceding data */
    if (index < 0)
        return;
    codes[index].apply(screen, (uint32)index);
}

static sint32 enigma_find_code(SCREEN_STATE *screen, const char *name)
{
    sint32 index, row, column;
    uint32 entry;
    FUNCTION_MARKER(0x800486A8, "SHELL.BIN");
    for (index = 0; index < 61; ++index)
    {
        if (!strcmp(name, codes[index].name))
        {
            if (index == 60)
            {
                for (row = 0; row < 8; ++row)
                {
                    entry = missions[row].record;
                    for (column = 0; column < 4; ++column)
                    {
                        if (campaign[entry].stages[column].score >= 0)
                            return -1;
                    }
                }
                return 60;
            }
            if (index != 59 || enigma.armed)
                return index;
        }
    }
    return -1;
}

static void enigma_apply_all(SCREEN_STATE *screen, uint32 code)
{
    uint32 index;
    FUNCTION_MARKER(0x8004893C, "SHELL.BIN");
    if (code == 58)
    {
        enigma.armed = 1;
        return;
    }
    if (code == 59 && !enigma.armed)
        return;
    for (index = 0; index < 58; ++index)
    {
        codes[index].apply(screen, index);
    }
}

static void enigma_select_scene(SCREEN_STATE *screen, uint32 code)
{
    uint32 mode;
    FUNCTION_MARKER(0x800487B4, "SHELL.BIN");

    enigma.change_scene = 1;
    if (code == 17)
        mode = 2;
    else if (code == 16)
        mode = 1;
    else if (code == 19)
        mode = 3;
    else
        mode = 0;
    shell_screens.slides.bonus_mode = mode;
}

static void enigma_unlock_gallery(SCREEN_STATE *screen, uint32 code)
{
    uint32 entry;
    FUNCTION_MARKER(0x80048850, "SHELL.BIN");

    entry = missions[code - 8].record;
    campaign[entry].gallery = 1;
}

static void enigma_unlock_mission(SCREEN_STATE *screen, uint32 code)
{
    uint32 index, entry;
    FUNCTION_MARKER(0x8004889C, "SHELL.BIN");

    index = code - 20;
    if (index == 6)
        return;
    entry = missions[index].record;
    campaign[entry].stages[0].available = 1;
}

static void enigma_unlock_character(SCREEN_STATE *screen, uint32 code)
{
    uint32 flags;
    FUNCTION_MARKER(0x800488F4, "SHELL.BIN");

    flags = player_progress.characters;
    player_progress.characters = flags | (1u << ((code - 28) & 31));
}

static void enigma_unlock_map(SCREEN_STATE *screen, uint32 code)
{
    uint32 flags;
    FUNCTION_MARKER(0x80048918, "SHELL.BIN");

    flags = player_progress.maps;
    player_progress.maps = flags | (1u << ((code - 51) & 31));
}

static void enigma_enable_captain_dye(SCREEN_STATE *screen, uint32 code)
{
    FUNCTION_MARKER(0x80048A00, "SHELL.BIN");

    player_progress.captain_dye = 1;
}

static void enigma_set_flag(SCREEN_STATE *unused, uint32 bit)
{
    uint32 flags;
    FUNCTION_MARKER(0x80048830, "SHELL.BIN");
    flags = player_progress.unlocked_cheats;
    player_progress.unlocked_cheats = flags | (1u << (bit & 31));
}

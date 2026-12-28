#include "shell_secret.h"

#include <stdlib.h>
#include <string.h>

#include "maps.h"
#include "shell_audio.h"
#include "shell_callbacks.h"
#include "shell_gallery.h"
#include "shell_input.h"
#include "shell_progress.h"
#include "shell_render.h"
#include "shell_screens.h"
#include "shell_session.h"

static void secret_refresh_cheats(SCREEN_STATE *scr);

void secret_enter(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80067A9C, "SHELL.BIN");
    shell_load_scr_res(scr, "data\\scr2\\msecret.rsc", 0);
    scr->back_requested = 0;
    secret_refresh_cheats(scr);
}

void secret_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80067AE4, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void secret_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80067B08, "SHELL.BIN");
    secret_leave(scr);
}

static void secret_refresh_cheats(SCREEN_STATE *scr)
{
    SHELL_GROUP *cheat_group;
    SHELL_IMAGE *image;
    uint32 enabled, count;
    FUNCTION_MARKER(0x80067B38, "SHELL.BIN");
    cheat_group = scr->first_grp;
    while (cheat_group)
    {
        if (player_progress.unlocked_cheats & 1u << (cheat_group->idx & 31))
        {
            cheat_group->hidden = 0;
            cheat_group->disabled = 0;
            enabled = player_progress.active_cheats;
            enabled = (enabled & 1u << (cheat_group->idx & 31)) != 0;
            count = cheat_group->image_count - 1;
            image = 0;
            if (enabled && (sint32)count > 0 || !enabled && (sint32)count >= 0)
            {
                image = cheat_group->first_image;
                while (image)
                {
                    if (image->idx == enabled)
                        break;
                    image = image->next;
                }
            }
            cheat_group->image = image;
        }
        else
        {
            cheat_group->hidden = 1;
            cheat_group->disabled = 1;
        }
        cheat_group = cheat_group->next;
    }
    cheat_group = scr->last_grp;
    while (cheat_group)
    {
        if (!cheat_group->disabled)
            scr->sel = cheat_group;
        cheat_group = cheat_group->prev;
    }
}

void secret_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x800684C0, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

static void secret_toggle_sound_and_flag(SCREEN_STATE *scr, SHELL_GROUP *cheat_group)
{
    uint32 mask;
    sint32 sample = 13;
    if (cheat_group->idx == 1)
    {
        sample = cheat_group->image->idx == 1 ? 18 : 19;
    }
    shell_play_sample(sample);
    cheat_group = scr->sel;
    mask = 1u << (cheat_group->idx & 31);
    player_progress.active_cheats = cheat_group->image->idx == 1 ? player_progress.active_cheats | mask : player_progress.active_cheats & ~mask;
}

void secret_event(SCREEN_STATE *scr, uint32 event)
{
    SHELL_GROUP *cheat_group;
    SCREEN_STATE *target;
    FUNCTION_MARKER(0x80067C74, "SHELL.BIN");
    if (!scr_transition.complete)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        if (scr->back_requested)
            target = shell_find_scr("m_title");
        else
        {
            target = scr->sel->target;
        }
        shell_scrs.active = target;
        return;
    }
    if (event == 2)
    {
        shell_fade_out();
        return;
    }
    if (event == 7)
    {
        scr->back_requested = 1;
        shell_fade_out();
        return;
    }
    if (event == 3)
        shell_move_selection(scr, 0);
    if (event == 4)
        shell_move_selection(scr, 1);
    if (event == 5 || event == 6)
    {
        cheat_group = scr->sel;
        if (cheat_group->disabled)
            return;
        if (cheat_group)
        {
            shell_cycle_image(cheat_group, event != 6, NULL);
            cheat_group = scr->sel;
        }
        secret_toggle_sound_and_flag(scr, cheat_group);
    }
}

uint32 secret_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x800684E4, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if (shell_consume_button(12) || shell_consume_button(7))
        return 5;
    if (shell_consume_button(6))
    {
        shell_play_sample(7);
        return 2;
    }
    if (shell_consume_button(0) || shell_consume_button(16) || shell_consume_button(2) || shell_consume_button(14))
    {
        if (!scr->sel->disabled)
            shell_play_sample(5);
        return 3;
    }
    if (shell_consume_button(1) || shell_consume_button(17) || shell_consume_button(3) || shell_consume_button(15))
    {
        if (!scr->sel->disabled)
            shell_play_sample(5);
        return 4;
    }
    return 0;
}

sint32 secret_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x80067820, "SHELL.BIN");
    shell_parse_script("global\\script\\msecret.sst");
    scr = shell_find_scr("m_secret");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 24))
        return -1;
    return 0;
}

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

static void enigma_disarm(void)
{
    enigma.armed = 0;
}

static void enigma_enter_symbol(SCREEN_STATE *scr);
static void enigma_apply_code(SCREEN_STATE *scr);
static sint32 enigma_find_code(SCREEN_STATE *scr, const char *name);
static void enigma_select_scene(SCREEN_STATE *scr, uint32 code);
static void enigma_set_flag(SCREEN_STATE *unused, uint32 bit);
static void enigma_unlock_gallery(SCREEN_STATE *scr, uint32 code);
static void enigma_unlock_mission(SCREEN_STATE *scr, uint32 code);
static void enigma_unlock_character(SCREEN_STATE *scr, uint32 code);
static void enigma_unlock_map(SCREEN_STATE *scr, uint32 code);
static void enigma_apply_all(SCREEN_STATE *scr, uint32 code);
static void enigma_enable_captain_dye(SCREEN_STATE *scr, uint32 code);

static const struct
{
    const char *name;
    void (*apply)(SCREEN_STATE *scr, uint32 code);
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

void enigma_open(SCREEN_STATE *scr)
{
    static const sint32 ids[6] = {29, 31, 30, 32, 34, 33};
    sint32 idx;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x80046914, "SHELL.BIN");
    shell_load_scr_res(scr, "data\\scr2\\menigma.rsc", 0);
    enigma.cursor = 0;
    memset(enigma.text, 0, sizeof(enigma.text));
    for (idx = 0; idx < 6; ++idx)
    {
        image = shell_find_image(scr->layers[0], ids[idx]);
        image->hidden = 1;
    }
    enigma.rejected = 0;
    enigma.accepted = 0;
    enigma.change_scene = 0;
}

void enigma_clear_letters(SCREEN_STATE *scr)
{
    SHELL_GROUP *letters;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x80046BEC, "SHELL.BIN");
    letters = shell_find_grp(scr, "m_letters_dummy");
    image = letters->first_image;
    while (image)
    {
        image->tex = 0;
        image = image->next;
    }
    shell_release_scr_res(scr);
}

void enigma_close(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80046D2C, "SHELL.BIN");
    enigma_clear_letters(scr);
}

static void enigma_event_blink(SCREEN_STATE *scr, const sint32 *ids)
{
    SHELL_IMAGE *image;
    uint32 cycles;
    sint32 idx;
    enigma.visible = !enigma.visible;
    for (idx = 0; idx < 3; ++idx)
    {
        image = shell_find_image(scr->layers[0], ids[idx]);
        image->hidden = !enigma.visible;
    }
    cycles = enigma.cycles;
    enigma.timer = 5;
    enigma.cycles = cycles + 1;
}

void enigma_handle_event(SCREEN_STATE *scr, uint32 event)
{
    static const sint32 accepted_ids[3] = {29, 31, 30};
    static const sint32 rejected_ids[3] = {32, 34, 33};
    SHELL_GROUP *selected_grp;
    SHELL_IMAGE *image;
    uint32 timer;
    sint32 idx;
    FUNCTION_MARKER(0x80046D5C, "SHELL.BIN");
    if (!scr_transition.complete)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        if (enigma.change_scene)
            shell_scrs.active = shell_find_scr("m_dwiemp");
        else
        {
            shell_scrs.active = scr->sel->target;
        }
        return;
    }
    if (enigma.accepted)
    {
        timer = enigma.timer;
        enigma.timer = timer - 1;
        if ((sint32)timer <= 0)
            enigma_event_blink(scr, accepted_ids);
        if ((sint32)enigma.cycles >= 5)
        {
            enigma_apply_code(scr);
            shell_fade_out();
        }
        return;
    }
    if (enigma.rejected)
    {
        timer = enigma.timer;
        enigma.timer = timer - 1;
        if ((sint32)timer <= 0)
            enigma_event_blink(scr, rejected_ids);
        if ((sint32)enigma.cycles >= 5)
        {
            for (idx = 0; idx < 3; ++idx)
            {
                image = shell_find_image(scr->layers[0], rejected_ids[idx]);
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
        shell_cycle_image(scr->sel, 1, NULL);
        return;
    }
    if (event == 6)
    {
        shell_cycle_image(scr->sel, 0, NULL);
        return;
    }
    if (event == 8)
    {
        if (!scr->sel->image->next)
        {
            for (idx = 0; idx < 9; ++idx)
            {
                shell_cycle_image(scr->sel, 1, NULL);
            }
        }
        else
        {
            for (idx = 0; idx < 9; ++idx)
            {
                shell_cycle_image(scr->sel, 1, NULL);
            }
            selected_grp = scr->sel;
            if ((sint32)selected_grp->image->idx < 9 || !selected_grp->image->next)
                shell_cycle_image(selected_grp, 1, NULL);
        }
        return;
    }
    if (event == 10)
    {
        enigma_enter_symbol(scr);
        return;
    }
    if (event == 7)
    {
        selected_grp = scr->sel;
        image = selected_grp->image;
        if (!image->next)
        {
            for (idx = 0; idx < 9; ++idx)
            {
                shell_cycle_image(scr->sel, 0, NULL);
            }
            shell_cycle_image(scr->sel, 0, NULL);
        }
        else
        {
            if ((sint32)image->idx < 9)
                shell_cycle_image(selected_grp, 0, NULL);
            for (idx = 0; idx < 9; ++idx)
            {
                shell_cycle_image(scr->sel, 0, NULL);
            }
        }
    }
}

static void enigma_enter_symbol(SCREEN_STATE *scr)
{
    static const sint32 accepted_ids[3] = {29, 31, 30};
    static const sint32 rejected_ids[3] = {32, 34, 33};
    SHELL_GROUP *letters, *grp;
    SHELL_IMAGE *image, *target, *glyph;
    uint32 next_idx;
    sint32 idx, pos;
    sint16 character;
    FUNCTION_MARKER(0x80047EE4, "SHELL.BIN");
    image = scr->sel->image;
    if (image->idx == 18)
    {
        idx = enigma.cursor;
        if (idx < 9 || !enigma.text[idx])
            enigma.cursor = idx > 0 ? (uint32)idx - 1 : 0;
        enigma.text[enigma.cursor] = 0;
        letters = shell_find_grp(scr, "m_letters_dummy");
        target = shell_find_image(letters, enigma.cursor);
        target->tex = 0;
        return;
    }
    if (image->idx == 27)
    {
        if (enigma_find_code(scr, enigma.text) >= 0)
        {
            for (pos = 0; pos < 3; ++pos)
            {
                target = shell_find_image(scr->layers[0], accepted_ids[pos]);
                target->hidden = 0;
            }
            shell_play_sample(16);
            enigma.accepted = 1;
            enigma.rejected = 0;
        }
        else
        {
            for (pos = 0; pos < 3; ++pos)
            {
                target = shell_find_image(scr->layers[0], rejected_ids[pos]);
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

    grp = scr->layers[0];
    idx = enigma.cursor;
    character = (sint16)image->width;
    enigma.text[idx] = (char)(uint8)character;
    for (glyph = grp->first_image; glyph; glyph = glyph->next)
    {
        if ((sint16)glyph->height == 0x309 && (sint16)glyph->width == character)
        {
            letters = shell_find_grp(scr, "m_letters_dummy");
            target = shell_find_image(letters, enigma.cursor);
            target->tex = glyph->tex;
            break;
        }
    }
    next_idx = enigma.cursor + 1;
    enigma.cursor = next_idx;
    if ((sint32)next_idx >= 10)
        enigma.cursor = 9;
}

static void enigma_apply_code(SCREEN_STATE *scr)
{
    sint32 idx;
    FUNCTION_MARKER(0x80048658, "SHELL.BIN");
    idx = enigma_find_code(scr, enigma.text);
    /* legacy repair: an unmatched name must not dispatch preceding data */
    if (idx < 0)
        return;
    codes[idx].apply(scr, (uint32)idx);
}

static sint32 enigma_find_code(SCREEN_STATE *scr, const char *name)
{
    sint32 idx, row, column;
    uint32 campaign_idx;
    FUNCTION_MARKER(0x800486A8, "SHELL.BIN");
    for (idx = 0; idx < 61; ++idx)
    {
        if (!strcmp(name, codes[idx].name))
        {
            if (idx == 60)
            {
                for (row = 0; row < 8; ++row)
                {
                    campaign_idx = missions[row].record;
                    for (column = 0; column < 4; ++column)
                    {
                        if (campaign[campaign_idx].stages[column].score >= 0)
                            return -1;
                    }
                }
                return 60;
            }
            if (idx != 59 || enigma.armed)
                return idx;
        }
    }
    return -1;
}

static void enigma_apply_all(SCREEN_STATE *scr, uint32 code)
{
    uint32 idx;
    FUNCTION_MARKER(0x8004893C, "SHELL.BIN");
    if (code == 58)
    {
        enigma.armed = 1;
        return;
    }
    if (code == 59 && !enigma.armed)
        return;
    for (idx = 0; idx < 58; ++idx)
    {
        codes[idx].apply(scr, idx);
    }
}

static void enigma_select_scene(SCREEN_STATE *scr, uint32 code)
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
    shell_scrs.slides.bonus_mode = mode;
}

static void enigma_unlock_gallery(SCREEN_STATE *scr, uint32 code)
{
    uint32 campaign_idx;
    FUNCTION_MARKER(0x80048850, "SHELL.BIN");

    campaign_idx = missions[code - 8].record;
    campaign[campaign_idx].gallery = 1;
}

static void enigma_unlock_mission(SCREEN_STATE *scr, uint32 code)
{
    uint32 idx, campaign_idx;
    FUNCTION_MARKER(0x8004889C, "SHELL.BIN");

    idx = code - 20;
    if (idx == 6)
        return;
    campaign_idx = missions[idx].record;
    campaign[campaign_idx].stages[0].available = 1;
}

static void enigma_unlock_character(SCREEN_STATE *scr, uint32 code)
{
    FUNCTION_MARKER(0x800488F4, "SHELL.BIN");

    player_progress.characters |= 1u << (code - 28 & 31);
}

static void enigma_unlock_map(SCREEN_STATE *scr, uint32 code)
{
    FUNCTION_MARKER(0x80048918, "SHELL.BIN");

    player_progress.maps |= 1u << (code - 51 & 31);
}

static void enigma_enable_captain_dye(SCREEN_STATE *scr, uint32 code)
{
    FUNCTION_MARKER(0x80048A00, "SHELL.BIN");

    player_progress.captain_dye = 1;
}

static void enigma_set_flag(SCREEN_STATE *unused, uint32 bit)
{
    FUNCTION_MARKER(0x80048830, "SHELL.BIN");
    player_progress.unlocked_cheats |= 1u << (bit & 31);
}

uint32 enigma_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80048A34, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if (shell_consume_button(6) & 255)
    {
        shell_play_sample(7);
        return 2;
    }
    if (shell_consume_button(7) & 255 || shell_consume_button(12) & 255)
    {
        if (scr->sel->image->idx == 18)
            shell_play_sample(17);
        else if (scr->sel->image->idx != 27)
            shell_play_sample(15);
        return 10;
    }
    if (shell_consume_button(0) & 255 || shell_consume_button(16) & 255)
    {
        shell_play_sample(5);
        return 7;
    }
    if (shell_consume_button(1) & 255 || shell_consume_button(17) & 255)
    {
        shell_play_sample(5);
        return 8;
    }
    if (shell_consume_button(2) & 255 || shell_consume_button(14) & 255)
    {
        shell_play_sample(5);
        return 6;
    }
    if (shell_consume_button(3) & 255 || shell_consume_button(15) & 255)
    {
        shell_play_sample(5);
        return 5;
    }
    return 0;
}

void enigma_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80048A10, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

sint32 enigma_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x80046690, "SHELL.BIN");
    shell_parse_script("global\\script\\menigma.sst");
    scr = shell_find_scr("m_enigma");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 20))
        return -1;
    enigma_disarm();
    return 0;
}

void dwiemp_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006D370, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void dwiemp_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006D394, "SHELL.BIN");
    dwiemp_leave(scr);
}

void dwiemp_event(SCREEN_STATE *scr, uint32 event)
{
    SCREEN_STATE *sel;
    FUNCTION_MARKER(0x8006D3C4, "SHELL.BIN");
    if (!scr_transition.complete)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        if (!scr->back_requested)
        {
            if ((shell_scrs.slides.bonus_mode != 0 || (sint32)shell_scrs.slides.bonus_page < 18) && (shell_scrs.slides.bonus_mode != 3 || (sint32)shell_scrs.slides.bonus_page < 22) && shell_scrs.slides.bonus_mode != 1 && shell_scrs.slides.bonus_mode != 2)
            {
                shell_scrs.active = scr->sel->target;
                return;
            }
        }
        sel = shell_find_scr("m_title");
        shell_scrs.active = sel;
        shell_scrs.slides.bonus_page = 1;
        shell_scrs.slides.bonus_mode = 0;
        return;
    }
    if (event == 2)
    {
        shell_scrs.slides.bonus_page += 1;
    }
    else if (event == 3)
    {
        scr->back_requested = 1;
    }
    else
    {
        return;
    }
    shell_fade_out();
}

void dwiemp_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006D5DC, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

uint32 dwiemp_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006D600, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if ((uint8)shell_consume_button(12) || (uint8)shell_consume_button(7))
    {
        shell_play_sample(6);
        return 2;
    }
    if ((uint8)shell_consume_button(6))
    {
        shell_play_sample(7);
        return 3;
    }
    return 0;
}

void dwiemp_enter(SCREEN_STATE *scr)
{
    uint32 mode;
    sint32 chapter, page;
    FUNCTION_MARKER(0x8006D050, "SHELL.BIN");
    mode = shell_scrs.slides.bonus_mode;
    if (mode == 1)
    {
        chapter = 15;
        page = 1;
    }
    else if (mode == 2)
    {
        chapter = 15;
        page = 2;
    }
    else
    {
        chapter = (sint32)(shell_scrs.slides.bonus_page - 1) / 10 + 1;
        page = (sint32)shell_scrs.slides.bonus_page % 10;
        if (page == 0)
            page = 10;
    }
    shell_load_slide(scr, mode == 3 ? "mdwiteam\\" : "mdwiemp\\", chapter, page);
}

sint32 dwiemp_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x8006CDF8, "SHELL.BIN");
    shell_parse_script("global\\script\\mdwiemp.sst");
    scr = shell_find_scr("m_dwiemp");
    shell_bind_scr(scr, NULL);
    if (!shell_enable_scr(scr, 28))
        return -1;
    shell_scrs.slides.bonus_page = 1;
    shell_scrs.slides.bonus_mode = 0;
    return 0;
}

static void developer_hide_images(SCREEN_STATE *scr);
static void developer_set_page(SCREEN_STATE *scr, uint32 mode, uint32 category);

void developer_enter(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006FCC4, "SHELL.BIN");
    developer_menu.category = 0;
    developer_menu.stage = 0;
    developer_menu.choosing_stage = 0;
    developer_hide_images(scr);
    developer_set_page(scr, developer_menu.choosing_stage, 0);
    shell_load_scr_res(scr, "data\\scr2\\mdev.rsc", 0);
    developer_menu.return_to_title = 0;
}

void developer_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006FD3C, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void developer_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006FD60, "SHELL.BIN");
    developer_leave(scr);
}

void developer_event(SCREEN_STATE *scr, uint32 event)
{
    SCREEN_STATE *dst;
    FUNCTION_MARKER(0x8006FD90, "SHELL.BIN");
    if (!scr_transition.complete)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        if (!developer_menu.return_to_title)
        {
            shell_scrs.exit_requested = 1;
        }
        else
        {
            dst = shell_find_scr("m_title");
            shell_scrs.active = dst;
        }
        return;
    }
    if (event == 2 || event == 5 || event == 6)
    {
        if (event == 6)
            developer_menu.return_to_title = 1;
        shell_fade_out();
        return;
    }
    if (event == 3)
        shell_move_selection(scr, 0);
    if (event == 4)
        shell_move_selection(scr, 1);
    if (developer_menu.choosing_stage == 1)
    {
        developer_menu.stage = scr->sel->idx - 8;
    }
}

static void developer_hide_images(SCREEN_STATE *scr)
{
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8007006C, "SHELL.BIN");
    image = shell_find_image(scr->layers[0], 3);
    while (image)
    {
        image->hidden = 1;
        image = image->next;
    }
}

void developer_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80070620, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

static void developer_show_missions(SCREEN_STATE *scr)
{
    SHELL_IMAGE *image;
    uint32 idx;
    FUNCTION_MARKER(0x800700E8, "SHELL.BIN");
    image = shell_find_image(scr->layers[0], 3);
    for (idx = 0; idx < 16; ++idx)
    {
        image->hidden = 0;
        image = image->next;
    }
}

static void developer_show_stages(SCREEN_STATE *scr, uint32 category)
{
    SHELL_IMAGE *image;
    uint32 skip, idx;
    FUNCTION_MARKER(0x80070178, "SHELL.BIN");
    developer_hide_images(scr);
    image = shell_find_image(scr->layers[0], 19);
    skip = category * 10;
    if ((sint32)skip > 0)
    {
        for (idx = 0; idx < skip; ++idx)
        {
            image = image->next;
        }
    }
    for (idx = 0; idx < 10; ++idx)
    {
        image->hidden = 0;
        image = image->next;
    }
}

static void developer_set_page(SCREEN_STATE *scr, uint32 mode, uint32 category)
{
    SHELL_GROUP *mission_grp, *option_grp, *sel;
    uint32 idx, offset;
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
    FUNCTION_MARKER(0x80070260, "SHELL.BIN");
    mission_grp = shell_find_grp(scr, "m_dev_i_m0");
    scr->sel = mission_grp;
    option_grp = mission_grp;
    for (idx = 0; idx < 12; ++idx)
    {
        option_grp->disabled = 1;
        option_grp = option_grp->next;
    }
    developer_hide_images(scr);
    if (!mode)
    {
        option_grp = mission_grp;
        for (idx = 0; idx < 8; ++idx)
        {
            option_grp->disabled = 0;
            option_grp = option_grp->next;
        }
        developer_show_missions(scr);
        scr->selection = &developer_menu.category;
        sel = 0;
        if (scr && (sint32)developer_menu.saved_category >= 0)
        {
            if ((sint32)(scr->grp_count - 1) >= (sint32)developer_menu.saved_category)
            {
                sel = scr->first_grp;
                while (sel)
                {
                    if (sel->idx == (sint32)developer_menu.saved_category)
                        break;
                    sel = sel->next;
                }
            }
        }
        scr->sel = sel;
        return;
    }
    option_grp = mission_grp;
    for (idx = 0; idx < 8; ++idx)
    {
        option_grp->disabled = 1;
        option_grp = option_grp->next;
    }
    option_grp = shell_find_grp(scr, "m_dev_i_sm0");
    scr->sel = option_grp;
    offset = category << 2;
    /* the reviewed menu has eight four-byte category rows */
    if (offset > 28)
        abort();
    for (idx = 0; idx < 4; ++idx)
    {
        option_grp->disabled = enabled[offset >> 2][idx] == 0;
        option_grp = option_grp->next;
    }
    developer_show_stages(scr, category);
    scr->selection = NULL;
}

uint32 developer_input(SCREEN_STATE *scr)
{
    uint32 category, grp;
    FUNCTION_MARKER(0x80070644, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if ((uint8)shell_consume_button(7))
    {
        shell_play_sample(6);
        if (developer_menu.choosing_stage)
        {
            grp = missions[developer_menu.category].record;
            level_selection.level = developer_menu.stage;
            level_selection.mission = grp;
            shell_prepare_level(3);
            return 5;
        }
        category = developer_menu.category;
        developer_menu.choosing_stage = 1;
        developer_menu.saved_category = category;
        developer_set_page(scr, 1, category);
    }
    if ((uint8)shell_consume_button(6))
    {
        shell_play_sample(7);
        if (developer_menu.choosing_stage != 1)
            return 6;
        developer_menu.choosing_stage = 0;
        developer_set_page(scr, 0, 0);
    }
    if ((uint8)shell_consume_button(0) || (uint8)shell_consume_button(16))
    {
        shell_play_sample(5);
        return 3;
    }
    if ((uint8)shell_consume_button(1) || (uint8)shell_consume_button(17))
    {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

sint32 developer_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x8006FA48, "SHELL.BIN");
    shell_parse_script("global\\script\\mdev.sst");
    scr = shell_find_scr("m_dev");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 20))
        return -1;
    return 0;
}

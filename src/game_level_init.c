#include "game_draft_signatures.h"
#include "batch.h"
#include "game_shell_signatures.h"
#include "xport_trace.h"
#include "psx.h"
#include <stdio.h>
#include <stdlib.h>

void level_sub_8004A634(void)
{
    uint32 mission, level, index, music, sound, difficulty, life, perfect, stereo, auto_aim;
    FUNCTION_MARKER(0x8004A634u, "LEVEL.BIN");
    draft_missing_call(0x8001AF68u);
    w_u8(0x800939FCu, 0u);
    w_u8(0x80093A02u, 1u);
    mission = level_selection.mission;
    w_u8(0x80093A04u, 3u);
    w_u8(0x80093A05u, 0u);
    level = level_selection.level;
    w_u32(0x800939F4u, mission + 1u);
    music = (uint8)game_settings.music_volume;
    sound = game_settings.effects_volume;
    w_u32(0x800939F8u, level + 1u);
    w_u8(0x800939FDu, music);
    difficulty = level_selection.difficulty;
    life = (uint8)level_selection.lives;
    perfect = level_selection.perfect;
    w_u8(0x800939FEu, sound * 42u);
    w_u8(0x800939FFu, difficulty);
    w_u8(0x80093A00u, life);
    w_u8(0x80093A01u, perfect);
    stereo = game_settings.sound_mode;
    auto_aim = (uint8)game_settings.controls[0].auto_aim;
    w_u8(0x80093A03u, stereo == 0u);
    w_u8(0x80093A06u, auto_aim);
    for (index = 0u; index < 13u; ++index) {
        w_u16(0x80093646u + index * 68u, campaign[mission].stages[level].ammo[index]);
        mission_result.weapons[index].ammo = 0xFFFFu;
        mission_result.weapons[index].count = 0u;
    }
    mission_result.completed = 0u;
    mission_result.objectives = 0u;
    mission_result.success = 0u;
    mission_result.health = 0u;
    draft_missing_call(0x80015B28u, 0x8003A18Cu);
    draft_missing_call(0x80015B28u, 0x8003A1B8u, (uint32)r_u8(0x800939FCu));
    draft_missing_call(0x80015B28u, 0x8003A1C4u, r_u32(0x800939F4u));
    draft_missing_call(0x80015B28u, 0x8003A1D0u, r_u32(0x800939F8u));
    draft_missing_call(0x80015B28u, 0x8003A1DCu, (uint32)r_u8(0x800939FDu));
    draft_missing_call(0x80015B28u, 0x8003A1E8u, (uint32)r_u8(0x800939FEu));
    draft_missing_call(0x80015B28u, 0x8003A1F4u, (uint32)r_u8(0x80093A03u));
    draft_missing_call(0x80015B28u, 0x8003A200u, (uint32)r_u8(0x800939FFu));
    draft_missing_call(0x80015B28u, 0x8003A20Cu, (uint32)r_u8(0x80093A00u));
    draft_missing_call(0x80015B28u, 0x8003A218u, (uint32)r_u8(0x80093A02u));
    draft_missing_call(0x80015B28u, 0x8003A224u, (uint32)r_u8(0x80093A01u));
}

void sub_8008A554(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8008A554u, "LEVEL.BIN");
    for (index = 0u; index < 275u; ++index) w_u32(0x800A011Cu - index * 8u, 0u);
    w_u32(0x8009F888u, 0u);
}

void sub_8004DDAC(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8004DDAC, "LEVEL.BIN");
    PadInitDirect((uint8 *)psx_addr(0x80093BA0, 0x22), (uint8 *)psx_addr(0x80093BC4, 0x22));
    PadStartCom();
    w_u32(0x80093B84, 0);
    w_u32(0x80093B88, 0);
    for (index = 0; index < 10; ++index) {
        w_u32(0x80093C04 + index * 4, 0);
        w_u32(0x80093C2C + index * 4, 0);
    }
}

void sub_80061590(void)
{
    FUNCTION_MARKER(0x80061590u, "LEVEL.BIN");
}

void sub_80061568(void)
{
    FUNCTION_MARKER(0x80061568, "LEVEL.BIN");
    ResetGraph(3);
    SetGraphDebug(0);
}

void level_initialize_files(void)
{
    FUNCTION_MARKER(0x80049410, "LEVEL.BIN");
    libds_initialize_native();
    file_set_read_callback(FILE_MODULE_LEVEL, level_continue_stream);
}

void level_initialize_audio(void)
{
    uint32 index;
    FUNCTION_MARKER(0x80041260u, "LEVEL.BIN");
    native_sound_init();
    sub_80015B68(0x3FFFu, 0x3FFFu);
    sub_8001586C(1u);
    sub_80015BE8(0x7FFFu, 0x7FFFu);
    level_reset_bank_slots();
    for (index = 0u; index < 8u; ++index) {
        level_audio.banks[7 - index].loaded = 0;
    }
    level_audio.next_spu_address = 0x1010u;
    level_audio.pending_keys = 0u;
    level_reserve_music_blocks();
}

void sub_8005F260(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8005F260u, "LEVEL.BIN");
    for (index = 0u; index < 50u; ++index) w_u32(0x8009A56Cu - index * 32u, 0u);
    w_u32(0x80099ED0u, 0u);
}

void level_sub_8008EDDC(uint32 index)
{
    uint32 offset = index * 0x2814;
    FUNCTION_MARKER(0x8008EDDC, "LEVEL.BIN");
    w_u32(0x800BA314 + offset, 0);
    w_u32(0x800BA318 + offset, 1);
}

void sub_8008EC14(uint32 index)
{
    uint32 offset = index * 0x1308u;
    FUNCTION_MARKER(0x8008EC14u, "LEVEL.BIN");
    w_u32(0x800C5678u + offset, 0u);
    w_u32(0x800C567Cu + offset, 1u);
}

void level_reset_bank_slots(void)
{
    FUNCTION_MARKER(0x80042790u, "LEVEL.BIN");
    for (uint32 index = 1; index < 8; ++index) {
        level_audio.banks[index].loaded = 0;
        level_audio.banks[index].result = -1;
    }
}

void level_reserve_music_blocks(void)
{
    uint32 allocation;
    FUNCTION_MARKER(0x8008A6A8, "LEVEL.BIN");
    allocation = level_audio.next_spu_address;
    level_audio.cursor = 0;
    level_audio.blocks[0] = allocation;
    level_audio.blocks[1] = allocation + 0x5000;
    level_audio.next_spu_address = allocation + 0xA000;
}


void sub_800501B8(uint32 display)
{
    FUNCTION_MARKER(0x800501B8, "LEVEL.BIN");
    w_u32(display + 0x2208, 540);
    w_u32(display + 0x220C, 240);
}

void sub_800501CC(uint32 display, uint32 x, uint32 y)
{
    sint32 width, height;
    uint8 enabled;
    DRAWENV *draw;
    DISPENV *disp;
    FUNCTION_MARKER(0x800501CC, "LEVEL.BIN");
    height = r_s32(display + 4); width = r_s32(display);
    draw = psx_addr(display + 0x10, sizeof(*draw));
    SetDefDrawEnv(draw, 0, 0, width, height);
    height = r_s32(display + 4); width = r_s32(display);
    draw = psx_addr(display + 0xC8, sizeof(*draw));
    SetDefDrawEnv(draw, (sint32)x, (sint32)y, width, height);
    w_u8(display + 0x26, 0);
    w_u8(display + 0xDE, 0);
    enabled = r_u32(0x80097FD4) == 0;
    w_u8(display + 0x27, enabled);
    w_u8(display + 0xDF, enabled);
    height = r_s32(display + 4); width = r_s32(display);
    disp = psx_addr(display + 0x180, sizeof(*disp));
    SetDefDispEnv(disp, (sint32)x, (sint32)y, width, height);
    height = r_s32(display + 4); width = r_s32(display);
    disp = psx_addr(display + 0x194, sizeof(*disp));
    SetDefDispEnv(disp, 0, 0, width, height);
    DrawSync(0);
    SetDispMask(1);
}


void sub_8006240C(void)
{
    uint32 mission, level, value;
    FUNCTION_MARKER(0x8006240C, "LEVEL.BIN");
    printf("InitLevel()...\n");
    mission = r_u32(0x800939F4);
    level = r_u32(0x800939F8);
    w_u32(0x8009A5D8, 0);
    w_u32(0x8009A5DC, 0);
    level_sub_80087308(mission, level);
    w_u8(0x8009A648, 1);
    w_u8(0x8009A700, 1);
    w_u8(0x8009A646, 1);
    w_u8(0x8009A6FE, 1);
    w_u8(0x8009A6A4, 1);
    w_u8(0x8009A75C, 1);
    w_u8(0x8009A6A2, 1);
    w_u8(0x8009A75A, 1);
    value = r_u32(0x8009C840);
    w_u32(0x8009C840, value & 0xFFFFFFFB);
    sub_80062358();
    value = r_u32(0x8009C840);
    w_u32(0x8009C840, value & 0xFFFFFEFF);
}

void level_sub_80061E14(void)
{
    uint32 channel, node, next, type, active;
    FUNCTION_MARKER(0x80061E14, "LEVEL.BIN");
    draft_missing_call(0x80015B28, 0x8003C3D8);
    draft_missing_call(0x80015B28, 0x8003C3EC);
    for (channel = 1; channel < 24; ++channel)
        level_stop_voice(channel);
    level_audio.pending_keys = 0;
    w_u32(0x800AA168, 250);
    w_u32(0x8009CC6C, 0);
    w_u32(0x8009CC68, 0);
    w_u32(0x8009CC70, 0);
    w_u32(0x8009A60C, 1);
    w_u32(0x8009A608, 0);
    w_u32(0x8009CC74, 0);
    w_u32(0x80098620, 0);
    DrawSync(0);
    for (node = r_u32(0x8009D64C); node; node = next) {
        type = r_u32(node + 8);
        next = r_u32(node + 4);
        if (!type || (type >= 4 && type != 8))
            level_sub_8006B8F0(node);
    }
    level_stop_music();
    file_set_read_callback(FILE_MODULE_LEVEL, level_continue_stream);
    sub_80066290();
    level_sub_8008A634();
    level_sub_8008EA70();
    sub_80061D08(r_u32(0x8009D654), 0);
    level_sub_8004770C(r_u32(0x8009D638));
    level_sub_80074EA8();
    level_reset_compartment_request();
    sub_80066108();
    level_reset_face_animations();
    sub_800665BC(r_u32(0x8009D654), 0);
    level_sub_80075684();
    level_sub_80075208();
    w_u32(0x8009C840, r_u32(0x8009C840) & 0xFFFFFFFD);
    sub_80061158();
    if (r_u32(0x800939F4) == 9 && r_u32(0x800939F8) == 4)
        level_play_voice_zero(0, 81, r_u32(0x8009D654),
            0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
    sub_80052C18();
    level_sub_800888C4();
    level_sub_80088980();
    sub_80061DE0();
    level_load_initial_compartments();
    if (r_u32(0x8009A608)) {
        active = r_u32(0x8009CC74);
        w_u32(0x8009CC70, 1);
        if (!active) {
            w_u32(0x8009CC74, 1);
            sound_set_irq_callback(spu_level_irq_callback_native);
            music_start_current_path_native();
        } else draft_missing_call(0x80015B28, 0x8003C45C);
    }
    w_u32(0x8009A60C, 0);
    sub_8004F748(1, 0, 15, 0, 255, 255, 255, 0, 0, 0, 0);
}

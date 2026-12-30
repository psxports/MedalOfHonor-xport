#include "diagnostics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"
#include "xport_trace.h"

#include "callbacks.h"
#include "game_main.h"

static const uint8 character_flags[256] = {
    0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x08, 0x08, 0x08, 0x08, 0x08, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x18, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x42, 0x42, 0x42, 0x42, 0x42, 0x42, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x10, 0x10, 0x10, 0x10, 0x20,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x80, 0x1F, 0x01, 0x18, 0x80, 0x1F, 0x02, 0x18, 0x80, 0x1F, 0x03, 0x18, 0x80, 0x1F, 0x18, 0x10, 0x80, 0x1F, 0x20, 0x10, 0x80, 0x1F, 0xF0, 0x10, 0x80, 0x1F, 0xF4, 0x10, 0x80, 0x1F, 0x98, 0x10, 0x80, 0x1F, 0x90, 0x10, 0x80, 0x1F, 0xA8, 0x10, 0x80, 0x1F, 0xA0, 0x10, 0x80, 0x1F, 0xB8, 0x10, 0x80, 0x1F, 0xB0, 0x10, 0x80, 0x1F, 0xD8, 0x10, 0x80, 0x1F, 0xD0, 0x10, 0x80, 0x1F, 0x70, 0x10, 0x80, 0x1F, 0x74, 0x10, 0x80, 0x1F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x80, 0x1F, 0x01, 0x18, 0x80, 0x1F, 0x02, 0x18, 0x80, 0x1F, 0x03, 0x18, 0x80, 0x1F, 0x00, 0x18, 0x80, 0x1F, 0x01, 0x18, 0x80, 0x1F, 0x02, 0x18, 0x80, 0x1F, 0x03, 0x18, 0x80, 0x1F, 0x00,
};

__declspec(noreturn) void runtime_error(const char *operation, uint32 address)
{
    char message[256];
    snprintf(message, sizeof(message), "%s at 0x%08X", operation, address);
    fprintf(stderr, "%s\n", message);
    xport_message_error("Medal Of Honor: incomplete native runtime", message);
    abort();
}

void log_message(const char *text)
{
#ifdef _DEBUG
    fputs(text, stdout);
    fflush(stdout);
#endif
}

static void log_number(const char *format, uint32 value)
{
    char output[80];
    uint32 defaults[3] = {0};
    FORMAT_ARGUMENTS arguments = {0};
    arguments.count = 1;
    arguments.kinds[0] = PSX_FORMAT_SIGNED_WORD;
    arguments.values[0].value = value;
    psx_format_arguments_bounded(xport_host_ref(output), sizeof(output), xport_host_ref((void *)format), xport_host_ref(defaults), format_read_argument, &arguments);
    log_message(output);
}

void log_pad_mode(uint32 success, uint32 pad_idx)
{
    log_number(success ? "Issued Analog Switch successfully on controller %d\n" : "Failed Issuing Analog Switch on controller %d\n", pad_idx);
}

void log_parameters(void)
{
    log_message("\nPARAMETER DATA READ\n-------------------\n");
    log_number("MODE:   %d\n", level_parameters.mode);
    log_number("MISSION:%d\n", level_parameters.mission);
    log_number("LEVEL:  %d\n", level_parameters.stage);
    log_number("MUSIC:  %d\n", level_parameters.music_volume);
    log_number("SOUND:  %d\n", level_parameters.effects_volume);
    log_number("STEREO: %d\n", level_parameters.stereo);
    log_number("DIFF:   %d\n", level_parameters.difficulty);
    log_number("LIFE:   %d\n", level_parameters.lives);
    log_number("GAME:   %d\n", level_parameters.game);
    log_number("PERFECT: %d\n", level_parameters.perfect);
}

void fatal_gradient_scr(uint32 category, uint32 code)
{
    DRAWENV first_draw, second_draw;
    DISPENV disp0, disp1;

    struct
    {
        uint32 ordering;
        POLY_G4 prim;
    } packets;

    POLY_G4 *prim = &packets.prim;
    SetGraphDebug(0);
    DrawSyncCallback(NULL);
    /* legacy repair: define the private command tails copied into the SDK cache */
    memset(&first_draw.dr_env, 0, sizeof(first_draw.dr_env));
    memset(&second_draw.dr_env, 0, sizeof(second_draw.dr_env));
    SetDefDrawEnv(&first_draw, 0, 0, 320, 240);
    SetDefDrawEnv(&second_draw, 0, 240, 320, 240);
    SetDefDispEnv(&disp0, 0, 240, 320, 240);
    SetDefDispEnv(&disp1, 0, 0, 320, 240);
    first_draw.r0 = 128;
    first_draw.g0 = 128;
    first_draw.b0 = 128;
    second_draw.r0 = 128;
    second_draw.g0 = 128;
    second_draw.b0 = 128;
    /* legacy repair: define tag and unused vertex color high bytes before SDK reads */
    prim->tag = 0;
    prim->p[1].rgbc.code = 0;
    prim->p[2].rgbc.code = 0;
    prim->p[3].rgbc.code = 0;
    setlen(prim, 8);
    second_draw.isbg = 0;
    first_draw.isbg = 0;
    prim->p[0].rgbc.code = 0x38;
    SetSemiTrans(prim, 0);
    prim->p[2].rgbc.b = (uint8)(0 - (code >> 5 & 1));
    prim->p[1].rgbc.r = (uint8)(0 - (code >> 6 & 1));
    prim->p[1].rgbc.g = (uint8)(0 - (code >> 7 & 1));
    prim->p[1].rgbc.b = (uint8)(0 - (code >> 8 & 1));
    prim->p[0].rgbc.r = (uint8)(0 - (category & 1));
    prim->p[0].rgbc.g = (uint8)(0 - (category >> 1 & 1));
    prim->p[0].rgbc.b = (uint8)(0 - (category >> 2 & 1));
    prim->p[3].rgbc.r = (uint8)(0 - (code & 1));
    prim->p[3].rgbc.g = (uint8)(0 - (code >> 1 & 1));
    prim->p[3].rgbc.b = (uint8)(0 - (code >> 2 & 1));
    prim->p[2].rgbc.r = (uint8)(0 - (code >> 3 & 1));
    prim->p[2].rgbc.g = (uint8)(0 - (code >> 4 & 1));
    prim->p[0].xy.x = 0;
    prim->p[0].xy.y = 0;
    prim->p[1].xy.x = 512;
    prim->p[1].xy.y = 0;
    prim->p[2].xy.x = 0;
    prim->p[2].xy.y = 240;
    prim->p[3].xy.x = 512;
    prim->p[3].xy.y = 240;
    if (!gpu_register_packet_range(&packets, sizeof(packets)))
        runtime_error("fatal screen native packet range", 0x80089B04);
    ClearOTagR(&packets.ordering, 1);
    AddPrim(&packets.ordering, prim);
    for (;;)
    {
        DrawSync(0);
        gpu_frame_begin();
        psx_native_poll_events();
        PutDispEnv(&disp0);
        PutDrawEnv(&first_draw);
        DrawOTag(&packets.ordering);
        present_game_frame();
        DrawSync(0);
        gpu_frame_begin();
        psx_native_poll_events();
        PutDispEnv(&disp1);
        PutDrawEnv(&second_draw);
        DrawOTag(&packets.ordering);
        present_game_frame();
    }
}

sint8 game_lowercase(uint32 character)
{
    uint8 code = (uint8)character;
    FUNCTION_MARKER(0x8001E2AC, "SLUS_009.74");
    if (character_flags[code] & 1)
        code += 32;
    return (sint8)code;
}

sint32 format_read_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    FORMAT_ARGUMENTS *arguments = context;
    if (arguments->next >= arguments->count || arguments->kinds[arguments->next] != kind)
        return 0;
    *argument = arguments->values[arguments->next++];
    return 1;
}

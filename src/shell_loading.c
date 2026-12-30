#include "shell_loading.h"

#include <string.h>

#include "callbacks.h"
#include "hd.h"
#include "psx_gpu.h"
#include "maps.h"
#include "shell_archive.h"
#include "shell_session.h"

static void shell_loading_link_tex(POLY_FT4 *packets)
{
    hd_style(&packets[shell_disp.page], HD_FILTER);
    AddPrim(&shell_disp.current->primary_ot[3], &packets[shell_disp.page]);
}

static void shell_draw_loading(uint64 *cursor)
{
    SHELL_FRAME *frame;
    uint32 *head;
    FUNCTION_MARKER(0x800619C0, "SHELL.BIN");
    shell_disp.page = (uint8)!shell_disp.page;
    shell_disp.current = &shell_disp.frames[shell_disp.page];
    frame = shell_disp.current;
    ClearOTagR(frame->primary_ot, 0x600);
    if (shell_disp.secondary_enabled)
    {
        frame = shell_disp.current;
        head = frame->secondary_ot;
        if (head)
            ClearOTagR(head, 0x600);
    }
    if (shell_session.first_entry || !shell_res.loading.initial || shell_res.loading.use_mgs)
    {
        shell_loading_link_tex(shell_disp.packets.images[0]);
        shell_loading_link_tex(shell_disp.packets.images[1]);
    }
    SHELL_FADE_PACKETS *packets = &shell_disp.packets.loading[shell_disp.page];
    setDrawMode1(&packets->mode, frame->draw.dfe, frame->draw.dtd, shell_res.loading.page);
    AddPrim(&frame->primary_ot[1], &packets->mode);
    POLY_F4 *poly = &packets->shade;
    uint8 brightness = shell_res.loading.brightness;
    setPolyF4(poly);
    setSemiTrans(poly, 1);
    setRGB0(poly, brightness, brightness, brightness);
    setXY4(poly, 0, 0, 512, 0, 0, 240, 512, 240);
    AddPrim(frame->primary_ot, poly);
    shell_disp.draw_sync = DrawSync(0);
    shell_flush_uploads();
    for (;;)
    {
        gpu_frame_begin();
        psx_native_poll_events();
        uint64 now = xport_frame();
        if (now < *cursor || now - *cursor > 8)
            *cursor = now;
        if (now > *cursor)
        {
            ++*cursor;
            break;
        }
        gpu_frame_end();
    }
    hd_select();
    PutDispEnv(&shell_disp.frames[!shell_disp.page].disp);
    PutDrawEnv(&frame->draw);
    hd_ordering_table(&frame->primary_ot[1535], &frame->draw, 0);
    present_game_frame();
}

static void shell_loading_images(const char *res_name, const char *left_name, const char *right_name)
{
    const SHELL_DIRECTORY *directory = shell_open_archive(res_name, 1);
    const SHELL_ARCHIVE_ENTRY *left = shell_res_find(directory, left_name);
    uint32 bytes = left ? left->size : 0;
    shell_res.loading.images[0] = shell_load_textures(left ? left->data : NULL, bytes, 8);
    const SHELL_ARCHIVE_ENTRY *right = shell_res_find(directory, right_name);
    bytes = right ? right->size : 0;
    shell_res.loading.images[1] = shell_load_textures(right ? right->data : NULL, bytes, 8);
}

void shell_update_loading(uint32 mode)
{
    uint32 idx, *secondary_ot, page, flag;
    const uint8 *color;
    sint32 brightness;
    uint8 r, g, b;
    PSX_RECT rect;
    FUNCTION_MARKER(0x8006118C, "SHELL.BIN");
    if (!shell_res.loading.initialized)
    {
        flag = shell_session.first_entry;
        shell_res.loading.initial = 1;
        if (!flag)
            shell_res.loading.progress = 30;
        memset(shell_disp.packets.images, 0, sizeof(shell_disp.packets.images));
        memset(shell_disp.packets.loading, 0, sizeof(shell_disp.packets.loading));
        for (idx = 0; idx < 2; ++idx)
        {
            uint16 left = idx ? 256 : 0, right = idx ? 511 : 256;
            for (uint32 buffer = 0; buffer < 2; ++buffer)
            {
                POLY_FT4 *poly = &shell_disp.packets.images[idx][buffer];
                setPolyFT4(poly);
                setUV4(poly, 0, 0, 255, 0, 0, 239, 255, 239);
                setRGB0(poly, 128, 128, 128);
                setXY4(poly, left, 0, right, 0, left, 239, right, 239);
            }
        }
        shell_res.loading.initialized = 1;
    }
    shell_res.loading.mode = mode;
    uint64 cursor = xport_frame();
    switch (mode)
    {
        case 0:
            shell_disp.page = (uint8)!shell_disp.page;
            shell_disp.current = &shell_disp.frames[shell_disp.page];
            ClearOTagR(shell_disp.current->primary_ot, 0x600);
            if (shell_disp.secondary_enabled)
            {
                secondary_ot = shell_disp.current->secondary_ot;
                if (secondary_ot)
                    ClearOTagR(secondary_ot, 0x600);
            }
            if (shell_session.first_entry)
                shell_loading_images("data\\scr1\\mstill\\mlegal.rsc", "mstill\\mlegal\\legal_l.tim", "mstill\\mlegal\\legal_r.tim");
            else if (!shell_res.loading.initial)
            {
                if (!level_selection.level || level_selection.mission == 11)
                    shell_loading_images("data\\scr1\\mstill\\msg.rsc", "mstill\\msg\\newml.tim", "mstill\\msg\\newmr.tim");
                else
                    shell_loading_images("data\\scr1\\mstill\\msg2.rsc", "mstill\\msg2\\nextml.tim", "mstill\\msg2\\nextmr.tim");
            }
            else if (shell_res.loading.use_mgs)
                shell_loading_images("data\\scr1\\mstill\\mgs.rsc", "mstill\\mgs\\bloadl.tim", "mstill\\mgs\\bloadr.tim");
            for (idx = 0; idx < 2; ++idx)
            {
                const SHELL_TEXTURE_LIST *textures = shell_res.loading.images[idx];
                if (!textures)
                    continue;
                const SHELL_TEXTURE *tex = textures->first;
                for (uint32 buffer = 0; buffer < 2; ++buffer)
                {
                    POLY_FT4 *poly = &shell_disp.packets.images[idx][buffer];
                    poly->p[1].attr = tex->page;
                    poly->p[0].attr = tex->clut;
                }
            }
            shell_res.loading.page = GetTPage(0, 2, 0, 0);
            for (brightness = 128; brightness >= -16; brightness -= 21)
            {
                shell_res.loading.brightness = (uint8)brightness;
                if (brightness <= 0)
                {
                    shell_res.loading.brightness = (uint8)0;
                }
                shell_draw_loading(&cursor);
            }
            shell_draw_loading(&cursor);
            shell_res.loading.mode = 1;
            break;
        case 1:
            page = GetTPage(0, 2, 0, 0);
            flag = shell_session.first_entry;
            shell_res.loading.page = page;
            if (!flag)
            {
                rect.x = 654;
                rect.y = 207;
                if ((sint32)shell_res.loading.progress >= 242)
                    shell_res.loading.progress = 241;
                rect.h = 6;
                r = shell_res.loading.entry_color[0];
                g = shell_res.loading.entry_color[1];
                b = shell_res.loading.entry_color[2];
                rect.w = (uint16)shell_res.loading.progress;
                ClearImage(&rect, r, g, b);
                DrawSync(0);
            }
            for (brightness = 0; brightness < 129; brightness += 21)
            {
                shell_res.loading.brightness = (uint8)brightness;
                if (brightness >= 128)
                {
                    shell_res.loading.brightness = (uint8)128;
                }
                shell_draw_loading(&cursor);
            }
            shell_res.loading.mode = 2;
            hd_leave_scene();
            shell_release_textures(shell_res.loading.images[0]);
            shell_release_textures(shell_res.loading.images[1]);
            shell_res.loading.images[1] = 0;
            shell_res.loading.images[0] = 0;
            rect.w = 512;
            rect.h = 512;
            rect.x = 0;
            rect.y = 0;
            ClearImage(&rect, 0, 0, 0);
            DrawSync(0);
            shell_res.loading.mode = 2;
            shell_disp.frames[0].draw.isbg = 1;
            shell_disp.frames[1].draw.isbg = 1;
            break;
        case 3:
        case 4:
            if (shell_session.first_entry)
                break;
            rect.x = 142;
            rect.y = 207;
            if ((sint32)shell_res.loading.progress >= 242)
                shell_res.loading.progress = 241;
            rect.h = 6;
            color = mode == 3 ? shell_res.loading.exit_color : shell_res.loading.entry_color;
            r = color[0];
            g = color[1];
            b = color[2];
            rect.w = (uint16)shell_res.loading.progress;
            ClearImage(&rect, r, g, b);
            r = color[0];
            g = color[1];
            b = color[2];
            rect.y = 447;
            ClearImage(&rect, r, g, b);
            shell_res.loading.progress = shell_res.loading.progress + (mode == 3 ? 24 : 30);
            DrawSync(0);
            break;
    }
    DrawSync(0);
}

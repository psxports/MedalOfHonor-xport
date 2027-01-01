#include "online.h"
#if USE_NET
    #include "game_main.h"
    #include "controls.h"
    #include "shell_archive.h"
    #include "psx_gpu.h"
    #include "shell_audio.h"
    #include "shell_session.h"
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdarg.h>

    #if defined(AP_WIN)
        #define WIN32_LEAN_AND_MEAN
        #include <windows.h>
    #else
        #include <emscripten.h>
    #endif

enum
{
    WIDTH = 640,
    HEIGHT = 480,
    PAPER = 0xFFE8B9,
    GOLD = 0xFFE098,
    GREEN = 0xE2D8B5,
    CELL = 44,
    GLYPHS = 96
};

static uint32 screen[HEIGHT][WIDTH], board[HEIGHT][WIDTH], office[HEIGHT][WIDTH];
static uint32 band[32][WIDTH];
static uint8 ink[2][GLYPHS][CELL][CELL], advance[2][GLYPHS];
static sint32 text_offset[2];
static SHELL_DIRECTORY options;
static GpuTimImage cards[12];

    #if defined(AP_WEB)
EM_JS(void, web_letters, (uint8 * pixels, uint8 *widths, int size), {
    const canvas = new OffscreenCanvas(44, 44);
    const ctx = canvas.getContext("2d", {willReadFrequently : true});
    ctx.font = "bold " + size + "px Georgia, serif";
    ctx.textBaseline = "top";
    for (let i = 0; i < 96; i++)
    {
        const letter = String.fromCharCode(i + 32);
        ctx.clearRect(0, 0, 44, 44);
        ctx.fillText(letter, 0, 0);
        HEAPU8[widths + i] = Math.ceil(ctx.measureText(letter).width);
        const data = ctx.getImageData(0, 0, 44, 44).data;
        for (let j = 0; j < 1936; j++)
        {
            HEAPU8[pixels + i * 1936 + j] = data[j * 4 + 3];
        }
    }
});
    #endif

static void load_letters(uint32 font, sint32 height)
{
    #if defined(AP_WIN)
    HDC dc = CreateCompatibleDC(NULL);
    BITMAPINFO info = {0};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = CELL;
    info.bmiHeader.biHeight = -CELL;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HBITMAP tile = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, NULL, 0);
    HFONT face = CreateFontA(-height, 0, 0, 0, FW_BOLD, 0, 0, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, FF_ROMAN, "Georgia");
    if (dc && tile && face)
    {
        HGDIOBJ old_tile = SelectObject(dc, tile);
        HGDIOBJ old_face = SelectObject(dc, face);
        SetTextColor(dc, RGB(255, 255, 255));
        SetBkColor(dc, 0);
        for (uint32 i = 0; i < GLYPHS; i++)
        {
            char c = (char)(32 + i);
            SIZE size = {0};
            GetTextExtentPoint32A(dc, &c, 1, &size);
            advance[font][i] = (uint8)size.cx;
            PatBlt(dc, 0, 0, CELL, CELL, BLACKNESS);
            TextOutA(dc, 0, 0, &c, 1);
            GdiFlush();
            for (uint32 j = 0; j < CELL * CELL; j++)
            {
                ink[font][i][j / CELL][j % CELL] = ((uint8 *)bits)[j * 4];
            }
        }
        SelectObject(dc, old_face);
        SelectObject(dc, old_tile);
    }
    DeleteObject(face);
    DeleteObject(tile);
    DeleteDC(dc);
    #else
    web_letters(&ink[font][0][0][0], advance[font], height);
    #endif
    // center the visible capitals independently of platform font padding
    sint32 top = CELL, bottom = 0;
    for (sint32 y = 0; y < CELL; ++y)
    {
        for (sint32 x = 0; x < CELL; ++x)
        {
            if (ink[font]['H' - 32][y][x] < 128)
                continue;
            if (top > y)
                top = y;
            bottom = y + 1;
            break;
        }
    }
    text_offset[font] = (font ? 11 : 7) - (top + bottom) / 2;
}

static uint32 texel(const GpuTimImage *image, uint32 x, uint32 y)
{
    uint16 c;
    uint32 index = image->pixel_data[y * image->pixels.w * 2 + x];
    memcpy(&c, image->clut_data + index * 2, 2);
    return ((c & 31) << 19) | ((c & 992) << 6) | ((c & 31744) >> 7);
}

static uint32 blend(uint32 a, uint32 b, uint32 weight)
{
    uint32 inv = 256 - weight;
    return ((((a & 0xFF00FF) * inv + (b & 0xFF00FF) * weight) >> 8) & 0xFF00FF) | ((((a & 0xFF00) * inv + (b & 0xFF00) * weight) >> 8) & 0xFF00);
}

static void load_panel(void)
{
    static uint32 loaded;
    if (loaded)
        return;
    loaded = 1;
    load_letters(0, 19);
    load_letters(1, 30);
    SHELL_DIRECTORY room = {0};
    static const char *names[] = {"follow.tim", "short.tim", "tail.tim", "trouble.tim", "castle.tim", "game.tim", "site.tim", "weap01.tim", "weap09.tim", "weap12.tim", "weap15.tim", "weap17.tim"};
    for (uint32 set = 0; set < 2; set++)
    {
        SHELL_DIRECTORY *dir = set ? &options : &room;
        if (!shell_load_res_directory(set ? "data\\scr2\\mmultopt.rsc" : "data\\scr1\\mplay.rsc", dir))
            continue;
        for (uint32 i = 0; i < dir->count; i++)
        {
            const SHELL_ARCHIVE_ENTRY *entry = dir->entries + i;
            const char *base = strrchr(entry->name, '\\');
            GpuTimImage image;
            if (!base || entry->size < 20 || !gpu_read_tim_body(entry->data + 4, entry->size - 4, &image) || image.mode != 9 || !image.clut_data || image.clut.w * image.clut.h < 256)
                continue;
            base++;
            if (set)
            {
                for (uint32 k = 0; k < 12; k++)
                {
                    if (!strcmp(base, names[k]))
                        cards[k] = image;
                }
            }
            if (image.pixels.w != 128 || image.pixels.h != 240)
                continue;
            uint32 left = !strcmp(base, "right.tim") ? WIDTH / 2 : 0;
            for (uint32 x = 0; x < WIDTH / 2; x++)
            {
                uint32 u = x * 512 / WIDTH;
                for (uint32 y = 0; y < HEIGHT; y++)
                {
                    if (!set)
                    {
                        // fill the baked legend with adjacent floor from the same texture
                        uint32 v = y / 2;
                        uint32 color = texel(&image, u, v);
                        if (v >= 202 && v < 219 && left + x >= 68 && left + x < 572)
                        {
                            uint32 floor = blend(texel(&image, u, 403 - v), texel(&image, u, 437 - v), (v - 202) * 16);
                            uint32 edge = left + x < WIDTH / 2 ? left + x - 68 : 571 - left - x;
                            color = edge < 4 ? blend(color, floor, edge * 64) : floor;
                        }
                        office[y][left + x] = color;
                    }
                    else
                    {
                        uint32 color = texel(&image, u, y / 2);
                        if (y >= 44 && y < 460 && left + x >= 18 && left + x < WIDTH - 18)
                        {
                            // vary grain and stain across five planks inside the original frame
                            static const uint32 edges[] = {44, 120, 209, 307, 385, 460};
                            uint32 plank = 0;
                            while (y >= edges[plank + 1])
                            {
                                plank++;
                            }
                            uint32 row = y - edges[plank], height = edges[plank + 1] - edges[plank];
                            uint32 seed = (y / 2 * 2654435761u) ^ (plank * 19217u);
                            uint32 grain = texel(&image, 16 + (u + 53 * plank + (seed >> 28)) % 224, 7 + seed % 14);
                            uint32 base = texel(&image, 16 + (u + 31 * plank) % 224, 7 + 14 * row / height);
                            color = blend(base, grain, 96);
                            color = blend(color, 0x170E08, row < 2 ? 136 : 14 * (plank % 3));
                        }
                        board[y][left + x] = color;
                    }
                }
                if (set && left)
                {
                    for (uint32 y = 0; y < 32; y++)
                    {
                        band[y][x] = band[y][x + WIDTH / 2] = texel(&image, u % 220, 24 + y * 20 / 32);
                    }
                }
            }
        }
    }
    free(room.file);

    // cache the small opaque sign before tinting the full-size panels
    memcpy(screen, office, sizeof(screen));
    for (uint32 y = 98; y < 368; y++)
    {
        for (uint32 x = 120; x < 520; x++)
        {
            screen[y][x] = board[(y - 98) * 480 / 270][(x - 120) * 640 / 400];
        }
    }
    for (uint32 y = 20; y < HEIGHT - 20; ++y)
    {
        for (uint32 x = 18; x < WIDTH - 18; ++x)
        {
            uint32 room_color = blend(office[y][x], 0x100C08, 52);
            board[y][x] = blend(board[y][x], room_color, 138);
        }
    }
    memcpy(office, screen, sizeof(office));
}

static void strip(sint32 x, sint32 y, sint32 width, sint32 height)
{
    for (sint32 j = 0; j < height; j++)
    {
        for (sint32 i = 0; i < width; i++)
        {
            screen[y + j][x + i] = band[j * 32 / height][x + i];
        }
    }
}

static void draw_line(sint32 x, sint32 y, uint32 size, uint32 color, sint32 available, const char *line_text)
{
    char line[160];
    snprintf(line, sizeof(line), "%s", line_text);
    uint32 font = size == 3;
    sint32 length = 0;
    for (uint32 i = 0; line[i]; i++)
    {
        if ((uint8)line[i] < 32 || (uint8)line[i] > 126)
            line[i] = '?';
        length += advance[font][line[i] - 32];
    }
    if (!length || available <= 0)
        return;
    sint32 width = length > available ? available : length;
    if (x < 0)
        x = (WIDTH - width) / 2;
    y += text_offset[font];
    for (uint32 pass = 0; pass < 2; pass++)
    {
        sint32 pen = 0;
        for (uint32 i = 0; line[i]; i++)
        {
            uint32 g = line[i] - 32;
            sint32 start = pen * width / length;
            pen += advance[font][g];
            sint32 stop = pen * width / length;
            for (sint32 a = start; a < stop; a++)
            {
                sint32 u = (a - start) * advance[font][g] / (stop - start);
                for (sint32 b = 0; b < (font ? 38 : 25); b++)
                {
                    uint32 alpha = ink[font][g][b][u];
                    uint32 dx = x + a + 1 - pass, dy = y + b + 2 * (1 - pass);
                    if (alpha && dx < WIDTH && dy < HEIGHT)
                        screen[dy][dx] = blend(screen[dy][dx], pass ? color : 0x100805, alpha);
                }
            }
        }
    }
}

static void label(sint32 x, sint32 y, uint32 size, uint32 color, const char *format, ...)
{
    char line[160];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    draw_line(x, y, size, color, x < 0 ? -x : WIDTH - 29 - x, line);
}

static void panel(const char *title)
{
    memcpy(screen, board, sizeof(screen));
    strip(18, 34, 604, 46);
    label(-560, 46, 3, PAPER, "%s", title);
}

static void route(uint32 choice)
{
    memcpy(screen, office, sizeof(screen));
    label(-350, 137, 3, GOLD, "Multiplayer");
    strip(132, 193 + choice * 53, 376, 42);
    label(-350, 207, 2, choice ? PAPER : 0xFFFFFF, "Online");
    label(-350, 260, 2, choice ? 0xFFFFFF : PAPER, "Split Screen");
    label(-350, 316, 2, GREEN, choice ? "Two players on one console" : "Deathmatch  /  Co-op Campaign");
}

static void card(uint32 index)
{
    const GpuTimImage *image = cards + index;
    if (!image->pixel_data)
        return;
    uint32 w = image->pixels.w * 2, h = image->pixels.h;
    for (uint32 y = 0; y < 164; y++)
    {
        for (uint32 x = 0; x < 250; x++)
        {
            screen[175 + y][347 + x] = w > h ? texel(image, x * w / 250, y * h / 164) : texel(image, y * w / 164, h - 1 - x * h / 250);
        }
    }
}

static void present(void)
{
    xport_present(&screen[0][0], WIDTH, HEIGHT, 0, 0, WIDTH, HEIGHT, "Medal of Honor - Multiplayer");
    xport_present_complete();
}

static void row(uint32 y, sint32 selected, const char *format, ...)
{
    char line[128];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    if (selected)
        strip(18, y - 6, 604, 26);
    label(44, y, 2, selected ? 0xFFFFFF : PAPER, "%.55s", line);
}

void online_loading(const char *text)
{
    panel("Deployment");
    label(40, 207, 2, GOLD, "%s", text);
    present();
}

uint32 online_pause_choice(void);

void online_pause_draw(void)
{
    panel("Field Menu");
    label(42, 138, 2, GREEN, "The match is still in progress");
    row(213, !online_pause_choice(), "Continue");
    row(251, online_pause_choice(), "Leave Match");
    present();
}

enum
{
    ROUTE,
    ROOMS,
    CREATE,
    LOBBY,
    PASSWORD
};

static struct
{
    NET_SESSION_SETTINGS settings;
    uint32 page, cursor, character, ready, owner, admitted, editing, key, action, returned, pending, creating, joining, previous;
    uint64 request_start;
    char selected[37];
    char name[17], room[33], password[33], chat[33], id[37], draft[33], *field;
    uint32 limit, password_changed, visible_count;
    uint64 opened;
} ui;

static struct
{
    char room[37];
    uint32 token, character;
} last_room;

static uint32 resume_token(const char *id)
{
    return !strcmp(id, last_room.room) ? last_room.token : 0;
}

static const char *rules[] = {"2 Minute Match", "5 Minute Match", "10 Minute Match", "21 Minute Match", "No Limit", "3 Kills", "10 Kills", "21 Kills"};
static const char keyboard[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .-!?";

static const char *mode(uint32 stage)
{
    return stage < 7 ? "DEATHMATCH" : "CO-OP";
}

static void error(const char *s)
{
    snprintf(online_status, sizeof(online_status), "%s", s);
}

static void select_player(uint32 choice, uint32 ready)
{
    if (net_session_select(online, choice, ui.name, ready) != NET_OK)
    {
        error("Check soldier and callsign");
        return;
    }
    last_room.character = ui.character = choice;
    ui.ready = ready;
}

static void page(uint32 p)
{
    ui.selected[0] = 0;
    ui.page = p;
    ui.cursor = 0;
    online_status[0] = 0;
}

static void receive_text(const XPORT_TEXT_FRAME *frame);

static void edit(char *field, uint32 limit)
{
    ui.editing = 1;
    ui.field = field;
    ui.limit = limit;
    ui.key = 0;
    snprintf(ui.draft, sizeof(ui.draft), "%s", field);
    ui.action = 0;
    ui.opened = xport_frame();
    xport_text_receiver(receive_text);
    xport_text_capture(1);
}

static void character(char c)
{
    size_t n = strlen(ui.draft);
    if (c == '\b' && n)
        ui.draft[n - 1] = 0;
    if (c >= 32 && c < 127 && n < ui.limit)
    {
        ui.draft[n] = c;
        ui.draft[n + 1] = 0;
    }
}

static void receive_text(const XPORT_TEXT_FRAME *frame)
{
    if (!ui.editing || ui.action)
        return;
    for (uint32 i = 0; i <= XPORT_TEXT_LIMIT; i++)
    {
        for (uint32 j = 0; j < frame->erase[i]; j++)
        {
            character('\b');
        }
        if (!frame->text[i])
            break;
        character(frame->text[i]);
    }
    if (xport_frame() > ui.opened + 2)
        ui.action = frame->action;
}

static void editor(uint32 edge)
{
    uint32 action = ui.action;
    ui.action = 0;
    uint32 n = sizeof(keyboard);
    if (edge & PADLleft)
        ui.key = (ui.key + n - 1) % n;
    if (edge & PADLright)
        ui.key = (ui.key + 1) % n;
    if (edge & PADLup)
        ui.key = (ui.key + n - 9) % n;
    if (edge & PADLdown)
        ui.key = (ui.key + 9) % n;
    if (edge & PADRdown)
    {
        if (ui.key == n - 1)
            action = XPORT_TEXT_ACCEPT;
        else
            character(keyboard[ui.key]);
    }
    if (edge & PADRleft)
        character('\b');
    if (edge & PADstart)
        action = XPORT_TEXT_ACCEPT;
    if (edge & PADRup)
        action = XPORT_TEXT_CANCEL;
    panel(ui.field == ui.chat ? "Radio Message" : ui.field == ui.password ? "Password" : "Enter Name");
    label(45, 124, 2, GOLD, "%s_", ui.field == ui.password ? "" : ui.draft);
    if (ui.field == ui.password)
    {
        for (uint32 i = 0; i < strlen(ui.draft); i++)
        {
            label(45 + i * 12, 124, 2, GOLD, "*");
        }
    }
    for (uint32 i = 0; i + 1 < n; i++)
    {
        sint32 x = 92 + (i % 9) * 53, y = 185 + (i / 9) * 39;
        if (ui.key == i)
            strip(x - 9, y - 7, 42, 37);
        label(x, y, 3, ui.key == i ? 0xFFFFFF : PAPER, "%c", keyboard[i] == ' ' ? '_' : keyboard[i]);
    }
    uint32 confirm = ui.key == n - 1;
    if (confirm)
        strip(349, 336, 201, 37);
    label(370, 348, 2, confirm ? 0xFFFFFF : GOLD, ui.field == ui.chat ? "Send" : "OK");
    if (action)
    {
        if (action == XPORT_TEXT_ACCEPT)
        {
            if (!ui.draft[0] && (ui.field == ui.name || ui.field == ui.room))
                return;
            memcpy(ui.field, ui.draft, strlen(ui.draft) + 1);
            if (ui.field == ui.password)
                ui.password_changed = 1;
            if (ui.field == ui.chat && ui.chat[0])
            {
                if (net_session_chat(online, ui.chat) == NET_OK)
                    ui.chat[0] = 0;
                else
                    error("MESSAGE NOT SENT - TRY AGAIN");
            }
            if (ui.field == ui.name && ui.admitted)
                select_player(ui.character, ui.ready);
        }
        xport_text_receiver(NULL);
        xport_text_capture(0);
        ui.editing = 0;
    }
}

static uint32 move(uint32 edge, uint32 count)
{
    if (ui.page == ROOMS || (ui.page == LOBBY && ui.cursor != 1 && ui.cursor != 2))
    {
        if (edge & PADLleft)
            edge |= PADLup;
        if (edge & PADLright)
            edge |= PADLdown;
    }
    if (edge & PADLdown)
        ui.cursor = (ui.cursor + 1) % count;
    if (edge & PADLup)
        ui.cursor = (ui.cursor + count - 1) % count;
    if (ui.cursor >= count)
        ui.cursor = count - 1;
    return ui.cursor;
}

static uint32 cycle(uint32 value, uint32 edge, uint32 count)
{
    if (edge & PADLleft)
        return (value + count - 1) % count;
    if (edge & (PADLright | PADRdown | PADstart))
        return (value + 1) % count;
    return value;
}

static void stage_text(uint32 stage, char *line, size_t size)
{
    if (stage < 7)
    {
        static const char *names[] = {"Follow Your Nose", "The Short Line", "Tail of 2 Cities", "Trouble Shooting", "Castle Von Trapped", "Game Werks", "Site Seeing"};
        snprintf(line, size, "%s", names[stage]);
        return;
    }
    static const uint32 lengths[] = {3, 4, 4, 3, 4, 3, 3};
    stage -= 7;
    for (uint32 i = 0; i < 7; i++)
    {
        if (stage < lengths[i])
        {
            snprintf(line, size, "Mission %u - %u", i + 1, stage + 1);
            return;
        }
        stage -= lengths[i];
    }
    snprintf(line, size, "UNKNOWN");
}

static uint32 pointer_input(void)
{
    static sint32 last_x = -1, last_y = -1;
    static uint32 down;
    XportDesktopInput input;
    sint32 x, y;
    if (!xport_desktop_input(&input))
        return 0;
    uint32 buttons = (input.keys[1] ? PADRdown : 0) | (input.keys[2] ? PADRup : 0);
    uint32 click = buttons & ~down;
    down = buttons;
    if (click & PADRup)
        return PADRup;
    if (!modern_pointer(&input, &x, &y) || (x == last_x && y == last_y && !click))
        return 0;
    last_x = x;
    last_y = y;
    x = x * WIDTH / 512;
    y = y * HEIGHT / 240;
    if (ui.editing)
    {
        if (y >= 336 && y < 373 && x >= 349 && x < 550)
        {
            ui.key = sizeof(keyboard) - 1;
            return click;
        }
        if (x < 76 || x >= 553 || y < 175 || y >= 370)
            return 0;
        uint32 key = (y - 175) / 39 * 9 + (x - 76) / 53;
        if (key >= sizeof(keyboard) - 1)
            return 0;
        ui.key = key;
        return click;
    }
    if (x < 18 || x >= 622)
        return 0;
    if (ui.page == ROUTE && x >= 132 && x < 508 && y >= 193 && y < 288)
        ui.cursor = y >= 240;
    else if (ui.page == CREATE)
    {
        uint32 coop = ui.settings.stage >= 7;
        if (y >= 101 && y < (coop ? 245 : 317))
            ui.cursor = (y - 101) / 36;
        else if (y >= 317 && y < 419)
            ui.cursor = (coop ? 4 : 6) + (y >= 351) + (y >= 385);
        else
            return 0;
        if (click && ui.cursor >= 2 && ui.cursor < (coop ? 6u : 8u) && x < 170)
            return PADLleft;
    }
    else if (ui.page == LOBBY && y >= 268 && y < 398)
    {
        uint32 item = (y - 268) / 26;
        const NET_SESSION_VIEW *v = net_session_view(online);
        if (item >= 4 && v->token != v->room.directory.host)
            return 0;
        ui.cursor = item;
    }
    else if (ui.page == ROOMS && y >= 114 && y < 204)
    {
        ui.selected[0] = 0;
        ui.cursor = (y - 114) / 30;
    }
    else if (ui.page == ROOMS && y >= 242 && y < 392)
    {
        uint32 item = (ui.cursor > 7 ? ui.cursor - 7 : 0) + (y - 242) / 30;
        if (item >= ui.visible_count)
            return 0;
        ui.selected[0] = 0;
        ui.cursor = 3 + item;
    }
    else
        return 0;
    return click;
}

static void refresh_rooms(void)
{
    if (directory_session)
        net_session_refresh(directory_session);
    if (nearby_session)
        net_session_refresh(nearby_session);
}

static sint32 create_room(NET_SESSION *session)
{
    if (!session || net_session_create(session, ui.room, ui.password, &ui.settings) != NET_OK)
        return 0;
    online = session;
    ui.creating = 1;
    ui.request_start = xport_frame();
    return 1;
}

static void join_room(void)
{
    if (net_session_join(online, ui.id, ui.password, resume_token(ui.id)) != NET_OK)
        error("Unable to join. Refresh the list.");
    else
    {
        ui.joining = 1;
        ui.request_start = xport_frame();
    }
}

static void poll_browser(void)
{
    if (!online || net_session_view(online)->admitted)
        return;
    if (!ui.creating && !ui.joining)
    {
        NET_SESSION *other = online == directory_session ? nearby_session : directory_session;
        if (other)
            net_session_poll(other);
        return;
    }
    const NET_SESSION_VIEW *v = net_session_view(online);
    if (v->busy && xport_frame() - ui.request_start < 10 * FIELD_RATE)
        return;
    const char *reason = v->error;
    if (ui.creating && online == directory_session && nearby_session)
    {
        NET_SESSION *stalled = v->busy ? directory_session : NULL;
        if (create_room(nearby_session))
        {
            if (stalled)
            {
                directory_session = NULL;
                net_session_close(stalled);
            }
            return;
        }
    }
    if (v->busy)
        net_session_leave(online);
    if (ui.creating)
        error("Server unavailable. Settings kept. Try again.");
    else if (!strcmp(reason, "wrong_password"))
        error("Incorrect password");
    else if (!strcmp(reason, "room_full"))
        error("Server full");
    else if (!strcmp(reason, "match_in_progress"))
        error("Match in progress");
    else
        error("Unable to join. Refresh the list.");
    ui.creating = ui.joining = 0;
}

static void browser(uint32 edge)
{
    const NET_SESSION_ROOM *rooms[NET_SESSION_ROOMS * 2];
    NET_SESSION *sources[NET_SESSION_ROOMS * 2];
    NET_SESSION *sessions[] = {directory_session, nearby_session};
    uint32 count = 0;
    for (uint32 j = 0; j < 2; j++)
    {
        if (!sessions[j])
            continue;
        const NET_SESSION_VIEW *view = net_session_view(sessions[j]);
        for (uint32 i = 0; i < view->room_count; i++)
        {
            const NET_SESSION_ROOM *room = view->rooms + i;
            uint32 k = 0;
            while (k < count && strcmp(rooms[k]->directory.id, room->directory.id))
            {
                k++;
            }
            if (k < count)
                continue;
            if (ui.selected[0] && !strcmp(ui.selected, room->directory.id))
                ui.cursor = 3 + count;
            rooms[count] = room;
            sources[count++] = sessions[j];
        }
    }
    ui.visible_count = count;
    if (ui.selected[0] && (ui.cursor < 3 || ui.cursor - 3 >= count || strcmp(ui.selected, rooms[ui.cursor - 3]->directory.id)))
        ui.cursor = 1;
    uint32 c = move(edge, 3 + count);
    snprintf(ui.selected, sizeof(ui.selected), "%s", c >= 3 ? rooms[c - 3]->directory.id : "");
    panel("Online");
    row(120, c == 0, "Create Server");
    row(150, c == 1, "Refresh");
    row(180, c == 2, "Callsign       %s", ui.name);
    label(44, 217, 2, GOLD, "Server");
    label(249, 217, 2, GOLD, "Mode");
    label(394, 217, 2, GOLD, "Players");
    label(493, 217, 2, GOLD, "Access");
    uint32 first = c > 7 ? c - 7 : 0;
    for (uint32 i = first; i < count && i < first + 5; i++)
    {
        const NET_ROOM_INFO *r = &rooms[i]->directory;
        uint32 y = 248 + 30 * (i - first);
        uint32 color = i + 3 == c ? 0xFFFFFF : PAPER;
        if (i + 3 == c)
            strip(18, y - 6, 604, 26);
        draw_line(44, y, 2, color, 193, r->name);
        label(249, y, 2, color, "%s", rooms[i]->settings.stage < 7 ? "Deathmatch" : "Co-op");
        label(407, y, 2, color, "%u/%u", r->players, r->maximum);
        label(493, y, 2, color, "%s", !rooms[i]->compatible ? "Version" : r->playing ? "Playing" : r->protected_room ? "Locked" : "Open");
    }
    if (c >= 3 && c - 3 < count)
    {
        const NET_SESSION_ROOM *room = rooms[c - 3];
        char stage[40];
        stage_text(room->settings.stage, stage, sizeof(stage));
        label(44, 398, 2, GOLD, "%s  /  %s", stage, room->directory.playing ? room->settings.join_in_progress ? "JOIN IN PROGRESS" : "IN PROGRESS" : "LOBBY");
    }
    if (!count)
        label(-540, 259, 2, PAPER, !nearby_session && directory_session && net_session_view(directory_session)->error[0] ? "Server list unavailable. Try Refresh." : "No servers found");

    if (edge & PADRup)
    {
        online_close();
        page(ROUTE);
        return;
    }
    if (!(edge & (PADRdown | PADstart)))
        return;
    if (c == 2)
        edit(ui.name, 16);
    else if (c == 1)
        refresh_rooms();
    else if (!c)
    {
        ui.settings = (NET_SESSION_SETTINGS){0, 4, 0, 0, 0, 1};
        ui.password[0] = 0;
        page(CREATE);
    }
    else
    {
        const NET_SESSION_ROOM *r = rooms[c - 3];
        if (!r->compatible)
            error("INCOMPATIBLE GAME VERSION");
        else if (r->directory.playing && !r->settings.join_in_progress && !resume_token(r->directory.id))
            error("MATCH IN PROGRESS - JOIN CLOSED");
        else if (r->directory.players >= r->directory.maximum)
            error("SERVER FULL");
        else
        {
            online = sources[c - 3];
            snprintf(ui.id, sizeof(ui.id), "%s", r->directory.id);
            ui.password[0] = 0;
            if (r->directory.protected_room)
            {
                page(PASSWORD);
                edit(ui.password, 32);
            }
            else
                join_room();
        }
    }
}

static void option(uint32 y, sint32 selected, const char *name, const char *value)
{
    uint32 color = selected ? 0xFFFFFF : PAPER;
    if (selected)
        strip(18, y - 6, 604, 26);
    draw_line(39, y, 2, color, 106, name);
    label(151, y, 2, color, "<");
    draw_line(173, y, 2, color, 145, value);
    label(322, y, 2, color, ">");
}

static void setup(uint32 edge)
{
    NET_SESSION_SETTINGS *r = &ui.settings;
    uint32 coop = r->stage >= 7, c = move(edge, coop ? 7 : 9);
    char stage[40];
    stage_text(r->stage, stage, sizeof(stage));
    panel(ui.admitted ? "Server Settings" : "Create Server");
    row(109, c == 0, "Server       %.32s", ui.room);
    row(145, c == 1, "Password   %s", ui.password[0] ? "Locked" : "Open");
    option(181, c == 2, "Mode", coop ? "Co-op Campaign" : "Deathmatch");
    option(217, c == 3, coop ? "Campaign" : "Theater", stage);
    if (!coop)
    {
        option(253, c == 4, "Game Type", rules[r->score_limit % 8]);
        char weapons[12];
        snprintf(weapons, sizeof(weapons), "Set %u", r->minutes % 5 + 1);
        option(289, c == 5, "Weapons", weapons);
        card(c == 5 ? 7 + r->minutes % 5 : r->stage);
    }
    else
        label(-530, 273, 2, GREEN, "Shared mission objectives");
    row(325, c == (coop ? 4u : 6u), "Players     < %u >", r->maximum);
    row(359, c == (coop ? 5u : 7u), "Join in progress     < %s >", r->join_in_progress ? "Open" : "Closed");
    row(393, c == (coop ? 6u : 8u), ui.admitted ? "Apply Changes" : "Create Host");
    uint32 accept = edge & (PADRdown | PADstart);
    if (edge & PADRup)
        page(ui.admitted ? LOBBY : ROOMS);
    else if (!c && accept)
        edit(ui.room, 32);
    else if (c == 1 && accept)
        edit(ui.password, 32);
    else if (c == 2 && (edge & (PADLleft | PADLright | PADRdown | PADstart)))
        r->stage = coop ? 0 : 7;
    else if (c == 3)
        r->stage = coop ? 7 + cycle(r->stage - 7, edge, 24) : cycle(r->stage, edge, 7);
    else if (!coop && c == 4)
        r->score_limit = cycle(r->score_limit, edge, 8);
    else if (!coop && c == 5)
        r->minutes = cycle(r->minutes, edge, 5);
    else if (c == (coop ? 4u : 6u))
        r->maximum = 2 + cycle(r->maximum - 2, edge, 3);
    else if (c == (coop ? 5u : 7u))
        r->join_in_progress = cycle(r->join_in_progress, edge, 2);
    else if (accept)
    {
        if (!ui.admitted)
        {
            if (!create_room(directory_session) && !create_room(nearby_session))
                error("Could not open server. Check settings.");
        }
        else if (net_session_configure(online, ui.room, ui.password_changed ? ui.password : NULL, r) == NET_OK)
            page(LOBBY);
        else
            error("SERVER BUSY - CHECK SETTINGS");
    }
}

static const char *connection_stage(NET_SESSION_PROGRESS link, uint32 offerer)
{
    if (link.connected)
        return "Receiving host data...";
    if (link.relay_only)
        return "Trying relay...";
    if (link.attempt > 1)
        return "Retrying connection...";
    if (!link.local_description && !link.remote_description)
        return offerer ? "Preparing connection..." : "Waiting for host offer...";
    if (!link.local_description)
        return "Preparing reply...";
    if (!link.remote_description)
        return "Waiting for reply...";
    return "Opening game channel...";
}

static void lobby(const NET_SESSION_VIEW *v, uint32 edge)
{
    uint32 owner = v->token == v->room.directory.host;
    uint32 c = move(edge, owner ? 5 : 4);
    char stage[40];
    stage_text(v->room.settings.stage, stage, sizeof(stage));
    uint32 linking = 0, confirming = 0;
    panel(v->finished ? "After Action" : "Assembly Room");
    label(41, 101, 2, GOLD, "%.19s / %s / %s", v->room.directory.name, mode(v->room.settings.stage), stage);
    for (uint32 i = 0; i < v->player_count && i < 4; i++)
    {
        const NET_SESSION_PLAYER *p = v->players + i;
        uint32 y = 125 + 20 * i;
        label(41, y, 2, GOLD, "%s", p->token == v->room.directory.host ? "Host" : "Guest");
        if (owner && p->token != v->token && !net_session_peer_progress(online, p->token).connected)
        {
            label(119, y, 2, PAPER, "Connecting...");
            linking = 1;
            continue;
        }
        if (p->token == v->token && !owner)
            confirming = ui.ready != (uint32)p->ready;
        draw_line(119, y, 2, PAPER, 180, p->name);
        draw_line(318, y, 2, PAPER, 148, v->room.settings.stage < 7 ? online_character(p->choice) : online_character(p->slot < 4 ? (p->slot ^ 1) : 0));
        label(489, y, 2, p->ready ? 0xC4F1BB : PAPER, "%s", v->room.directory.playing && !v->finished ? "Loading" : p->ready ? "Ready" : "Waiting");
    }
    if (v->player_count < 2 && !v->finished)
        label(40, 151, 2, GREEN, v->room.settings.join_in_progress ? "Players may join during the game" : "Waiting for second player");
    if (v->finished)
    {
        if (v->room.settings.stage < 7)
            label(41, 206, 2, GOLD, "FINAL SCORE    %d / %d / %d / %d", v->standings.scores[0], v->standings.scores[1], v->standings.scores[2], v->standings.scores[3]);
        else
            label(41, 206, 2, GOLD, v->standings.scores[0] ? "MISSION COMPLETE" : "MISSION FAILED");
    }
    uint32 lines = v->finished ? 2 : 3;
    uint32 first = v->chat_count > lines ? v->chat_count - lines : 0;
    for (uint32 i = first; i < v->chat_count; i++)
    {
        const NET_SESSION_CHAT *msg = v->chat + i;
        label(41, (v->finished ? 227 : 207) + 18 * (i - first), 2, GREEN, "%.12s: %.32s", msg->name, msg->text);
    }
    row(274, c == 0, owner ? "Start Game" : confirming ? "Sending..." : ui.ready ? "Cancel Ready" : "Ready");
    row(300, c == 1, v->room.settings.stage < 7 ? "Soldier     < %s >" : "Callsign    %s", v->room.settings.stage < 7 ? online_character(ui.character) : ui.name);
    row(326, c == 2, "Field Radio");
    row(352, c == 3, "Leave Room");
    uint32 can_start = owner && (v->player_count >= 2 || v->room.settings.join_in_progress) && net_session_can_start(online);
    if (owner)
    {
        row(378, c == 4, "Server Settings");
        if (!can_start && v->player_count >= 2)
            label(-540, 399, 2, GREEN, v->starting ? "Starting game..." : linking ? "Connecting to guest..." : "Waiting for guest to be ready");
    }
    uint32 accept = edge & (PADRdown | PADstart);
    if ((edge & PADRup) || (c == 3 && accept))
    {
        net_session_leave(online);
        ui.pending = 1;
        return;
    }
    if (ui.pending)
        return;
    if (!c && accept && !confirming)
    {
        if (!owner)
            select_player(ui.character, !ui.ready);
        else if (can_start && net_session_start(online) != NET_OK)
            error("Unable to start game");
    }
    if (c == 1 && v->room.settings.stage < 7)
    {
        uint32 choice = cycle(ui.character, edge, 29);
        if (choice != ui.character)
            select_player(choice, owner);
    }
    else if (c == 1 && accept)
        edit(ui.name, 16);
    if (c == 2 && (accept || (edge & PADRleft)))
        edit(ui.chat, 32);
    if (c == 4 && accept)
    {
        ui.settings = v->room.settings;
        ui.password_changed = 0;
        snprintf(ui.room, sizeof(ui.room), "%.32s", v->room.directory.name);
        page(CREATE);
    }
}

sint32 online_menu(void)
{
    static const NET_SESSION_CONFIG config = {"moh", "MHRM", "MHPK", "MHLN", 7, 31, 29, 0x4D4F4832, 37875, xport_frame, 0, 1, NET_SESSION_SPARSE};
    uint32 returning = online != NULL, sound = !returning, advance = returning;
    char failure[sizeof(online_status)] = {0};
    if (returning)
        snprintf(failure, sizeof(failure), "%s", online_status);
    if (!returning)
    {
        load_panel();
        memset(&ui, 0, sizeof(ui));
        snprintf(ui.name, sizeof(ui.name), "PLAYER");
        snprintf(ui.room, sizeof(ui.room), "ALLIED HQ");
        page(ROUTE);
    }
    else
    {
        page(LOBBY);
        ui.ready = 0;
    }
    ui.previous = xport_input_read(0);
    uint64 start = xport_frame();
    xport_pointer_mode(0);
    while (!xport_isquit())
    {
        psx_native_poll_events();
        online_poll();
        poll_browser();
        const NET_SESSION_VIEW *v = online ? net_session_view(online) : NULL;
        uint32 input = xport_input_read(0), edge = input & ~ui.previous;
        ui.previous = input;
        if (!ui.creating && !ui.joining && !ui.pending)
            edge |= pointer_input();
        if (edge)
            failure[0] = online_status[0] = 0;
        if (edge && sound && !ui.editing)
            shell_play_sample((edge & PADRup) ? 7 : (edge & (PADRdown | PADstart)) ? 6 : 5);
        uint32 admitted = v && v->admitted && !ui.admitted;
        if (admitted)
        {
            ui.creating = ui.joining = 0;
            ui.admitted = 1;
            ui.request_start = xport_frame();
            ui.returned = 0;
            if (!strcmp(ui.name, "PLAYER"))
            {
                for (uint32 number = 1; number <= 4; ++number)
                {
                    snprintf(ui.name, sizeof(ui.name), "PLAYER %u", number);
                    uint32 taken = 0;
                    for (uint32 i = 0; i < v->player_count; ++i)
                    {
                        if (v->players[i].token != v->token && !strcmp(v->players[i].name, ui.name))
                            taken = 1;
                    }
                    if (!taken)
                        break;
                }
            }
            ui.character = v->token == v->room.directory.host ? 1 : 0;
            if (resume_token(v->room.directory.id) == v->token)
                ui.character = last_room.character;
            snprintf(last_room.room, sizeof(last_room.room), "%s", v->room.directory.id);
            last_room.token = v->token;
            ui.owner = v->token == v->room.directory.host;
            ui.ready = 0;
            page(LOBBY);
            select_player(ui.character, ui.owner || (v->room.directory.playing && !v->finished));
        }
        if (v && !v->admitted && ui.admitted)
        {
            if (!ui.pending && v->error[0])
                snprintf(failure, sizeof(failure), "%s", v->error);
            ui.pending = ui.admitted = 0;
            ui.editing = 0;
            xport_text_receiver(NULL);
            xport_text_capture(0);
            page(ROOMS);
            refresh_rooms();
        }
        if (v && v->admitted && v->finished && ui.returned != v->match)
        {
            net_session_return(online, v->match, v->finished);
            ui.returned = v->match;
            ui.ready = 0;
        }
        uint32 deploying = v && v->admitted && v->room.directory.playing && !v->finished && !returning && (!v->match || ui.returned != v->match);
        // directory membership precedes the game channel and the first authoritative roster
        uint32 connecting = v && v->admitted && v->token != v->room.directory.host && !v->player_count && !returning;
        if ((connecting || deploying) && !ui.pending)
        {
            if (ui.editing)
            {
                xport_text_receiver(NULL);
                xport_text_capture(0);
                ui.editing = 0;
            }
            uint32 timeout = connecting && xport_frame() - ui.request_start >= FIELD_RATE * 45;
            if ((edge & PADRup) || timeout)
            {
                if (timeout)
                {
                    NET_SESSION_PROGRESS link = net_session_peer_progress(online, v->room.directory.host);
                    const char *reason = link.connected ? "No lobby data from host" : !link.remote_description ? "No connection reply from host" : "Could not open game channel";
                    snprintf(failure, sizeof(failure), "%s", reason);
                }
                net_session_leave(online);
                ui.pending = 1;
            }
            else if (deploying)
            {
                // the directory can announce play before the first host snapshot
                if (!ui.ready)
                    select_player(ui.character, 1);
                if (v->match && online_begin())
                    return ONLINE_START;
            }
        }
        if (returning && (!v || !v->admitted || v->finished || !v->room.directory.playing))
        {
            returning = 0;
            if (v && v->admitted)
            {
                ui.owner = v->token == v->room.directory.host;
                select_player(ui.character, ui.owner);
            }
        }
        if (v && v->admitted && !ui.pending && !v->room.directory.playing)
        {
            uint32 owner = v->token == v->room.directory.host;
            if (owner != ui.owner)
            {
                ui.owner = owner;
                if (ui.page == CREATE)
                {
                    ui.editing = 0;
                    xport_text_receiver(NULL);
                    xport_text_capture(0);
                    page(LOBBY);
                }
                ui.cursor = 0;
                edge = 0;
                select_player(ui.character, owner);
            }
            else if (owner && !ui.ready && !ui.editing)
                select_player(ui.character, 1);
        }
        if (advance && v && v->admitted && v->finished && !v->room.directory.playing && !v->busy)
        {
            advance = 0;
            NET_SESSION_SETTINGS next = v->room.settings;
            if (v->token == v->room.directory.host && next.stage >= 7 && next.stage < 30 && v->standings.scores[0])
            {
                ++next.stage;
                if (net_session_configure(online, v->room.directory.name, NULL, &next) != NET_OK)
                    error("SELECT NEXT MISSION IN SETTINGS");
            }
        }
        if (deploying || connecting)
        {
            NET_SESSION_PROGRESS link = net_session_peer_progress(online, v->room.directory.host);
            panel(deploying ? "Deployment" : "Assembly Room");
            label(-550, 210, 2, GOLD, ui.pending ? "Leaving server..." : connecting ? connection_stage(link, v->token < v->room.directory.host) : "Waiting for deployment...");
            if (!ui.pending)
                label(-550, 270, 2, PAPER, "Go back to cancel");
        }
        else if (ui.editing)
            editor(edge);
        else if (ui.page == ROUTE)
        {
            uint32 c = move(edge, 2);
            if (edge & (PADLleft | PADLright))
            {
                ui.cursor ^= 1;
                c = ui.cursor;
            }
            route(c);
            if (edge & PADRup)
                return ONLINE_BACK;
            if (edge & (PADRdown | PADstart))
            {
                if (c)
                    return ONLINE_LOCAL;
                const char *endpoint = getenv("MOH_DIRECTORY");
                directory_session = net_session_open(&config, endpoint && *endpoint ? endpoint : "https://xport-net.xproger.workers.dev");
    #if defined(AP_WIN)
                nearby_session = net_session_open(&config, "lan");
    #endif
                online = directory_session ? directory_session : nearby_session;
                if (online)
                {
                    online_watch_quit();
                    page(ROOMS);
                }
                else
                    error("NETWORK UNAVAILABLE");
            }
        }
        else if (ui.page == ROOMS)
            browser(ui.joining ? 0 : edge);
        else if (ui.page == CREATE)
            setup(ui.creating ? 0 : edge);
        else if (ui.page == PASSWORD)
        {
            page(ROOMS);
            if (ui.password[0])
                join_room();
        }
        else
            lobby(v, edge);
        if (!ui.editing)
        {
            const char *hint = ui.creating ? "Opening server..." : ui.joining ? "Joining server..." : failure[0] ? failure : online_status[0] ? online_status : ui.admitted && v && v->error[0] ? v->error : NULL;
            if (hint)
                label(-554, 435, 2, GREEN, "%.52s", hint);
        }
        present();
        if (getenv("MOH_LAN_TRACE") && (admitted || edge || xport_frame() - start >= 120))
        {
            printf("MENU %u item %u edge %x rooms %u players %u ready %u match %u chat %u edit %u %s\n", ui.page, ui.cursor, edge, ui.page == ROOMS ? ui.visible_count : 0, online ? v ? v->player_count : 0 : 0, ui.ready, online ? v ? v->match : 0 : 0, online && v ? v->chat_count : 0, ui.editing, online_status);
            if (v && v->admitted)
            {
                for (uint32 i = 0; i < v->room.directory.member_count; ++i)
                {
                    uint32 token = v->room.directory.members[i];
                    if (token == v->token || !v->room.directory.online[i])
                        continue;
                    NET_SESSION_PROGRESS link = net_session_peer_progress(online, token);
                    NET_STATS stats;
                    sint32 connected = net_session_peer_stats(online, token, &stats) == NET_OK;
                    printf("LINK %u attempt %u turn %d relayOnly %d local %d remote %d connected %d relay %d %.63s\n", i, link.attempt, link.turn_available, link.relay_only, link.local_description, link.remote_description, connected, stats.relay, v->error);
                }
            }
            fflush(stdout);
            start = xport_frame();
        }
        xport_timer_wait_frame(xport_frame() + 1);
    }
    online_close();
    return ONLINE_BACK;
}
#endif

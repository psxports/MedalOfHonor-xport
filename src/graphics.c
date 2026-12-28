#include "graphics.h"

#include "psx_gpu.h"

#include "diagnostics.h"
#include "level2p_display.h"
#include "render.h"

static uint32 merge_model_packets(uint32 *ordering_tag, uint32 *last, uint32 *end);

uint16 tex_clut_id(sint32 x, sint32 y)
{
    FUNCTION_MARKER(0x8001BA18, "SLUS_009.74");
    return GetClut(x, y);
}

void game_init_line(LINE_F2 *packet)
{
    FUNCTION_MARKER(0x8001DB40, "SLUS_009.74");
    setLineF2(packet);
}

uint16 upload_pal_256(const uint8 *pal, sint32 x, sint32 y)
{
    PSX_RECT rect = {(sint16)x, (sint16)y, 256, 1};
    FUNCTION_MARKER(0x8001E1CC, "SLUS_009.74");
    if (gpu_load_image_span(&rect, pal, 512) < 0)
        XPORT_TODO;
    return GetClut(x, y);
}

uint16 upload_pal_16(const uint8 *pal, sint32 x, sint32 y)
{
    PSX_RECT rect = {(sint16)x, (sint16)y, 16, 1};
    FUNCTION_MARKER(0x8001E23C, "SLUS_009.74");
    if (gpu_load_image_span(&rect, pal, 32) < 0)
        XPORT_TODO;
    return GetClut(x, y);
}

void level_set_fog_near(sint32 distance, sint32 proj)
{
    FUNCTION_MARKER(0x8001C6D8, "SLUS_009.74");
    SetFogNear(distance, proj);
}

DISPENV *game_put_disp_env(DISPENV *environment)
{
    FUNCTION_MARKER(0x80017408, "SLUS_009.74");
    PutDispEnv(environment);
    return environment;
}

DRAWENV *game_put_draw_env(DRAWENV *environment)
{
    FUNCTION_MARKER(0x80017348, "SLUS_009.74");
    PutDrawEnv(environment);
    return environment;
}

uint32 reset_graphics(uint32 mode)
{
    FUNCTION_MARKER(0x80016B60, "SLUS_009.74");
    return ResetGraph((sint32)mode);
}

void clear_draw_callback(void)
{
    FUNCTION_MARKER(0x80016D40, "SLUS_009.74");
    PsxInterruptCallback prev = DrawSyncCallback(NULL);
    if (prev && prev != multiplayer_submit_view1)
        runtime_error("Unexpected draw completion callback", 0x80016D40);
}

uint32 multiplayer_merge_primitives(uint32 *ordering_tag, uint32 *last, uint32 *end)
{
    FUNCTION_MARKER(0x800145DC, "SLUS_009.74");
    return merge_model_packets(ordering_tag, last, end);
}

uint32 level_merge_primitives(uint32 *ordering_tag, uint32 *last, uint32 *end)
{
    FUNCTION_MARKER(0x80013F98, "SLUS_009.74");
    return merge_model_packets(ordering_tag, last, end);
}

static uint32 merge_model_packets(uint32 *ordering_tag, uint32 *last, uint32 *end)
{
    uint32 stop = gpu_packet_link((uintptr)end);
    uint32 high = gpu_packet_link((uintptr)last);
    uint32 packet_base = gpu_packet_link((uintptr)level_packets.data);
    uint32 *node = last;
    uint32 *tail = NULL;
    uint32 prev = *ordering_tag;
    uint32 link = high, result;

    for (;;)
    {
        uint32 header = *node;
        uint32 next = header & 0xFFFFFF;
        result = header >> 24;
        if (result >= 2)
        {
            if (tail)
            {
                *tail = *tail & 0xFF000000 | link;
                result = link;
            }
            else
                *ordering_tag = link;
            tail = node;
        }
        if (next == stop)
            break;
        if (next > stop && next <= high && !(next - stop & 3))
            node = end + (next - stop) / 4;
        else
            node = packet_span(next - packet_base, sizeof(uint32));
        link = next;
    }
    if (tail)
        *tail = *tail & 0xFF000000 | prev & 0xFFFFFF;
    return result;
}

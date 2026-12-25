#include "batch.h"
#include "xport_trace.h"
#include <string.h>

/* the original body contains only jr ra and nop */
void shell_draw_normals_noop(void)
{
    FUNCTION_MARKER(0x80055A00u, "SHELL.BIN");
}

void shell_draw_bounds(SHELL_MODEL *model, uint32 *ordering)
{
    uint32 buffer = shell_display.page;
    static const uint8 endpoints[24] = {0, 1, 1, 2, 2, 3, 3, 0, 4, 5, 5, 6, 6, 7, 7, 4, 0, 4, 1, 5, 2, 6, 3, 7};
    uint32 i;
    FUNCTION_MARKER(0x80055A08u, "SHELL.BIN");
    if (!model || !ordering) return;
    for (i = 0u; i < 12u; ++i) {
        LINE_F2 *line = &model->packets->bounds[buffer][i];
        sint32 xy1, xy2;
        SVECTOR *first = &model->bounds[endpoints[i * 2 + 0]];
        SVECTOR *second = &model->bounds[endpoints[i * 2 + 1]];
        sint32 projection1, projection2, flags1, flags2;
        uint32 depth1 = RotTransPers(first,
            &xy1, &projection1, &flags1);
        uint32 depth2 = RotTransPers(second,
            &xy2, &projection2, &flags2);
        line->p[0].xy = (uint32)xy1;
        line->p[1].xy = (uint32)xy2;
        if (depth1 < 1249u && flags1 >= 0 && depth2 < 1249u && flags2 >= 0) {
            setLineF2(line);
            setRGB0(line, shell_renderer.bounds_color[0], shell_renderer.bounds_color[1], shell_renderer.bounds_color[2]);
            AddPrim(&ordering[((depth1 + depth2) >> 1) + 256], line);
        }
    }
    {
        uint32 red = shell_renderer.bounds_color[0];
        uint32 green, blue;
        shell_renderer.bounds_color[0] = red + 1u;
        green = shell_renderer.bounds_color[1];
        blue = shell_renderer.bounds_color[2];
        shell_renderer.bounds_color[1] = green + 2u;
        shell_renderer.bounds_color[2] = blue + 3u;
    }
}

uint32 shell_prepare_blended_faces(SHELL_MODEL *model, const SHELL_TEXTURE_LIST *list)
{
    const SHELL_TEXTURE *texture;
    uint32 face, buffer;
    sint32 depth;
    sint16 x, y;
    uint16 clut, page;
    FUNCTION_MARKER(0x80055BFCu, "SHELL.BIN");
    if (!model) return 0xFFFFFFFEu;
    if ((model->type & 0x3Fu) != 6u) return 0xFFFFFFFEu;
    texture = list->first;
    depth = (sint32)texture->mode;
    x = texture->x;
    y = texture->y;
    clut = texture->clut;
    page = GetTPage(depth, 1, x, y);
    for (face = 0; face < model->face_count; ++face) {
        SHELL_FACE_PACKETS *packets = &model->packets->faces[face];
        for (buffer = 0; buffer < 2; ++buffer) {
            POLY_FT3 *poly = &packets->textured.blend[buffer];
            *poly = packets->textured.base[buffer];
            poly->p[0].attr = clut;
            poly->p[1].attr = page;
            setSemiTrans(poly, 1);
        }
    }
    return 0u;
}

static uint32 model_normal_uv(uint32 aligned, uint32 shift, uint32 mask)
{
    uint32 biased = aligned + 0x1000u;
    return ((biased << shift) & (mask - (biased << 4)) & mask) >> 17;
}

sint32 shell_update_normal_uv(SHELL_MODEL *model, const SHELL_TEXTURE_LIST *list)
{
    MATRIX matrix;
    const SHELL_TEXTURE *texture;
    uint32 width, shift, mask, i;
    FUNCTION_MARKER(0x80055CF8u, "SHELL.BIN");
    /* only native matrix padding is cleared; control4 consumes its low half */
    memset(&matrix, 0, sizeof(matrix));
    RotMatrix(&model->transform.angles, &matrix);
    SetRotMatrix(&matrix);
    if (!list) return -9;
    texture = list->first;
    width = texture->width;
    if (width == 32u) { shift = 9u; mask = 0xFFFFFFF0u; }
    else if (width == 64u) { shift = 10u; mask = 0xFFFFFFF0u; }
    else if (width == 128u) { shift = 11u; mask = 0xFFFFFF00u; }
    else { shift = 12u; mask = 0xFFFFFFF0u; }
    for (i = 0u; (sint32)i < model->vertex_count; ++i) {
        uint16 components[3];
        uint32 axis, mac_x, mac_y, mac_z, u;
        memcpy(components, &model->vertex_normals[i], sizeof(components));
        for (axis = 0; axis < 3; ++axis) {
            components[axis] = (uint16)(components[axis] << 2);
        }
        xport_gte_write_data(0u, components[0] | ((uint32)components[1] << 16));
        xport_gte_write_data(1u, components[2]);
        xport_gte_execute(0x480012u);
        mac_x = xport_gte_read_data(25u);
        mac_y = xport_gte_read_data(26u);
        mac_z = xport_gte_read_data(27u);
        mac_x = (uint32)((sint32)mac_x >> 2) & 0xFFFFFFF0u;
        mac_y = (uint32)((sint32)mac_y >> 2) & 0xFFFFFFF0u;
        mac_z = (uint32)((sint32)mac_z >> 2) & 0xFFFFFFF0u;
        u = model_normal_uv(mac_x, shift, mask);
        model->normal_uv[i][0] = (uint8)u;
        model->normal_uv[i][1] = (uint8)model_normal_uv(mac_y, shift, mask);
    }
    return 0;
}

#include "regions.h"

#include "actors.h"
#include "diagnostics.h"
#include "render.h"
#include "terrain.h"
#include "triangles.h"

typedef struct VISIBILITY_CONTEXT
{
    uint32 n[6][3];
    uint32 width, height, depth, count, output_remaining;
} VISIBILITY_CONTEXT;

static uint32 visibility_signed_arithmetic(uint32 left, uint32 right, uint32 subtract)
{
    sint64 sum = (sint64)(sint32)left;
    sum += subtract ? -(sint64)(sint32)right : (sint64)(sint32)right;
    if (sum < -2147483647 - 1 || sum > 2147483647)
        runtime_error("Unsupported original signed arithmetic overflow exception", 0x80013698);
    return (uint32)sum;
}

static void visibility_vertex(const sint32 bounds[6], const uint32 n[3])
{
    uint32 x, y;
    y = bounds[(sint32)n[1] < 0 ? 1 : 4];
    x = bounds[(sint32)n[0] < 0 ? 0 : 3];
    xport_gte_write_data(1, bounds[(sint32)n[2] < 0 ? 2 : 5]);
    xport_gte_write_data(0, visibility_signed_arithmetic(y << 16, x, 0));
}

static uint32 visibility_node_visible(const TSP_NODE *node, const VISIBILITY_CONTEXT *context)
{
    sint32 bounds[6];
    uint32 axis, scr, flags, depth;
    for (axis = 0; axis < 6; ++axis)
    {
        bounds[axis] = node->bounds[axis];
    }
    visibility_vertex(bounds, context->n[0]);
    xport_gte_execute(0x180001);
    visibility_vertex(bounds, context->n[1]);
    scr = xport_gte_read_data(14);
    xport_gte_execute(0x180001);
    if ((sint32)scr >> 16 < 0)
        return 0;
    visibility_vertex(bounds, context->n[2]);
    scr = xport_gte_read_data(14);
    xport_gte_execute(0x180001);
    if ((sint32)visibility_signed_arithmetic((uint32)(sint32)(sint16)scr, context->width, 1) > 0)
        return 0;
    visibility_vertex(bounds, context->n[3]);
    scr = xport_gte_read_data(14);
    xport_gte_execute(0x180001);
    if ((sint16)scr < 0)
        return 0;
    visibility_vertex(bounds, context->n[4]);
    flags = xport_gte_read_control(31);
    depth = xport_gte_read_data(27);
    xport_gte_execute(0x180001);
    if (flags & 0x400000)
        return 0;
    depth = (sint32)(depth << 16) >> 2;
    if ((sint32)visibility_signed_arithmetic(depth, context->depth, 1) > 0)
        return 0;
    visibility_vertex(bounds, context->n[5]);
    scr = xport_gte_read_data(14);
    xport_gte_execute(0x180001);
    if ((sint32)visibility_signed_arithmetic((uint32)((sint32)scr >> 16), context->height, 1) > 0)
        return 0;
    return !(xport_gte_read_control(31) & 0x40000);
}

static void visibility_walk(const TSP_NODE *root, VISIBILITY_CONTEXT *context)
{
    const TSP_NODE *pending[49], *node, *child;
    uint32 count = 1;
    /* resource admission keeps this bounded graph stable through the walk */
    pending[0] = root;
    while (count)
    {
        node = pending[--count];
        if (!visibility_node_visible(node, context))
            continue;
        if (node->face_count)
        {
            if (!context->output_remaining)
                XPORT_TODO;
            terrain.leaves[context->count++] = node;
            --context->output_remaining;
            continue;
        }
        child = node->children[0];
        if (child)
        {
            if (count == 49)
                XPORT_TODO;
            pending[count++] = child;
        }
        child = node->children[2];
        if (child)
        {
            if (count == 49)
                XPORT_TODO;
            pending[count++] = child;
        }
        child = node->children[1];
        if (child)
        {
            if (count == 49)
                XPORT_TODO;
            pending[count++] = child;
        }
    }
}

void multiplayer_walk_visible_tree(const TSP_REGION *region)
{
    static const uint32 order[6] = {3, 2, 1, 5, 4, 0};
    VISIBILITY_CONTEXT context;
    const VIEW_FRUSTUM *view;
    uint32 plane, axis;
    FUNCTION_MARKER(0x80013698, "SLUS_009.74");
    context.output_remaining = bsp_require_live_res(region, 49);
    view = registered_actor_slot(actors.active_camera)->frustum;
    for (plane = 0; plane < 6; ++plane)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            context.n[plane][axis] = view->planes[order[plane]].n.axis[axis];
        }
    }
    context.depth = view->far_depth;
    context.height = level_disp.clip_height;
    context.width = level_disp.clip_width;
    context.depth = (sint32)context.depth >> 2;
    xport_gte_write_control(26, 400);
    context.count = 0;
    visibility_walk(region->root, &context);
    xport_gte_write_control(26, level_disp.proj);
    terrain.count = context.count;
}

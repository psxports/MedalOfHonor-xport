#include "batch.h"

static uint32 movie_route_matches(uint32 name, uint32 literal)
{
    uint32 index = 0u, left, right;
    sint32 comparison = 0;
    if (!name) return 0u;
    while (r_u8(name + index)) {
        left = draft_missing_call(0x8001E2ACu, (uint32)r_u8(name + index)) & 255u;
        right = draft_missing_call(0x8001E2ACu, (uint32)r_u8(literal + index)) & 255u;
        if (right < left) { comparison = 1; break; }
        if (left < right) { comparison = -1; break; }
        ++index;
    }
    if (r_u8(literal + index)) comparison = -1;
    return comparison == 0;
}

static uint32 movie_route_find(uint32 literal)
{
    uint32 node = r_u32(0x8007BA6Cu);
    while (node) {
        if (movie_route_matches(node, literal)) return node;
        node = r_u32(node + 0x80u);
    }
    return 0u;
}

void sub_80041E68(uint32 screen)
{
    uint32 state, target, selected;
    sint16 left, right;
    FUNCTION_MARKER(0x80041E68u, "SHELL.BIN");

    w_u8(screen + 0x75u, 1u);
    w_u8(screen + 0x79u, 0u);
    w_u8(screen + 0x78u, 0u);
    left = r_s16(0x8007BB88u);
    right = r_s16(0x8007BB8Au);
    SsSetSerialVol(0, left, right);
    if (r_u8(0x8007A274u) &&
        (movie_route_matches(screen, 0x8003A134u) ||
         movie_route_matches(screen, 0x8003A140u) ||
         movie_route_matches(screen, 0x8003A14Cu))) {
        target = movie_route_find(0x8003A158u);
        w_u32(0x8007BA68u, target);
        return;
    }
    if (sub_80042710(screen) & 255u) {
        if (r_u8(0x8007BFD0u)) {
            target = movie_route_find(0x8003A158u);
            w_u32(0x8007BA68u, target);
            w_u8(0x8007BFD0u, 0u);
            return;
        }
    } else if (sub_80042858(screen) & 255u) {
        if (r_u8(0x8007BFD1u)) {
            target = movie_route_find(0x8003A160u);
            w_u32(0x8007BA68u, target);
            w_u8(0x8007BFD1u, 0u);
            return;
        }
    } else {
        state = r_u8(0x8007C007u);
        if (state == 2u || state == 1u) {
            if (!r_u8(0x8007C006u)) {
                target = movie_route_find(0x8003A16Cu);
                w_u32(0x8007BA68u, target);
                return;
            }
        } else if (state == 3u) {
            target = movie_route_find(0x80039FFCu);
            w_u32(0x8007BA68u, target);
            w_u8(0x8007C007u, 2u);
            return;
        }
    }
    selected = r_u32(screen + 0x1Cu);
    target = r_u32(selected + 0x3Cu);
    w_u32(0x8007BA68u, target);
}


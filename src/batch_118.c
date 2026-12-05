#include "batch.h"

void sub_8003DFBC(uint32 screen, uint32 event)
{
    uint32 selected, selection_id, candidate, owner, output, next, state;
    uint32 forward, audio_change, refresh_candidate, head_offset, next_offset;
    sint32 count, attempt;
    FUNCTION_MARKER(0x8003DFBCu, "SHELL.BIN");

    if (!r_u8(0x8007BB10u)) return;
    if (r_u32(0x8007BB14u) == 2u) {
        selected = r_u32(screen + 0x1Cu);
        w_u8(screen + 0x75u, 1u);
        next = r_u32(selected + 0x3Cu);
        w_u32(0x8007BA68u, next);
        return;
    }
    if (event == 2u) {
        shell_sub_8004DE14();
        return;
    }
    if (event == 3u || event == 4u) {
        if (!screen) return;
        head_offset = event == 3u ? 0x24u : 0x20u;
        next_offset = event == 3u ? 0xB0u : 0xB4u;
        if (!r_u32(screen + head_offset)) return;
        count = r_s32(screen + 0x28u);
        candidate = r_u32(screen + 0x1Cu);
        attempt = 0;
        while (attempt < count) {
            candidate = r_u32(candidate + next_offset);
            if (!candidate) candidate = r_u32(screen + head_offset);
            next = r_u8(candidate + 0x51u);
            ++attempt;
            if (!next) {
                output = r_u32(screen + 0x2Cu);
                w_u32(screen + 0x1Cu, candidate);
                if (output) w_u32(output, r_u32(candidate + 0x38u));
                return;
            }
            count = r_s32(screen + 0x28u);
        }
        return;
    }
    if (event != 5u) return;

    selected = r_u32(screen + 0x1Cu);
    selection_id = r_u32(selected + 0x38u);
    owner = selected;
    audio_change = selection_id == 0u || selection_id == 1u;
    forward = 1u;
    refresh_candidate = 1u;
    if (audio_change) {
        state = r_u32(selection_id == 0u ? 0x8007A248u : 0x8007A24Cu);
        forward = state == 1u;
        candidate = r_u32(selected + 0x74u);
        next = r_u32(candidate + (forward ? 0xD0u : 0xCCu));
        refresh_candidate = 0u;
        if (!next) {
            if (selection_id == 1u || state != 1u)
                owner = r_u32(screen + 0x1Cu);
            w_u32(selection_id == 0u ? 0x8007A248u : 0x8007A24Cu,
                state == 1u ? 0u : 1u);
            forward = !forward;
            refresh_candidate = 1u;
        }
    }
    if (!owner) {
        if (audio_change) goto apply_audio;
        return;
    }

    head_offset = forward ? 0x78u : 0x7Cu;
    next_offset = forward ? 0xD0u : 0xCCu;
    if (r_u32(owner + head_offset)) {
        count = r_s32(owner + 0x80u);
        if (refresh_candidate) candidate = r_u32(owner + 0x74u);
        attempt = 0;
        while (attempt < count) {
            candidate = r_u32(candidate + next_offset);
            if (!candidate) candidate = r_u32(owner + head_offset);
            next = r_u8(candidate + 0x3Au);
            ++attempt;
            if (!next) {
                output = r_u32(owner + 0x84u);
                w_u32(owner + 0x74u, candidate);
                if (output) w_u32(output, r_u32(candidate + 0xD8u));
                if (audio_change) goto apply_audio;
                return;
            }
            count = r_s32(owner + 0x80u);
        }
    }

    if (forward) {
        output = r_u32(owner + 0x84u);
        if (output) {
            candidate = r_u32(owner + 0x74u);
            w_u32(output, r_u32(candidate + 0xD8u));
        }
    }
    candidate = r_u32(owner + 0x8Cu);
    if (candidate) {
        next = r_u32(candidate + (forward ? 0x138u : 0x134u));
        w_u32(owner + 0x8Cu, next);
        if (!next)
            w_u32(owner + 0x8Cu, r_u32(owner + (forward ? 0x90u : 0x94u)));
    }
    output = r_u32(owner + 0x9Cu);
    if (output) {
        candidate = r_u32(owner + 0x8Cu);
        w_u32(output, r_u32(candidate + 0x130u));
    }
    candidate = r_u32(owner + 0x60u);
    if (candidate) {
        next = r_u32(candidate + (forward ? 0x80u : 0x7Cu));
        w_u32(owner + 0x60u, next);
        if (!next)
            w_u32(owner + 0x60u, r_u32(owner + (forward ? 0x64u : 0x68u)));
    }
    if (!audio_change) return;

apply_audio:
    shell_sub_8004DC40();
}


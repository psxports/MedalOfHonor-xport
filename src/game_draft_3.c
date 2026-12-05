#include "psx_spu.h"
#include <string.h>
#include "game_draft_signatures.h"
#include "xport_trace.h"
#include "psx.h"
#include "batch.h"
#include "psx_gpu.h"

/* Unverified C draft; integration is deferred */

void sub_800191F8(uint32 destination, uint32 value, uint32 bytes)
{
    void *mapped;
    FUNCTION_MARKER(0x800191F8, "SLUS_009.74");
    if (!bytes) return;
    mapped = psx_addr(destination, bytes);
    if (!mapped) draft_fail_fast("Invalid fill span", destination);
    memset(mapped, (uint8)value, bytes);
}
void sub_80018738(uint32 command)
{
    FUNCTION_MARKER(0x80018738, "SLUS_009.74");
    if (!gpu_port_write(4, command))
        draft_fail_fast("Unsupported GPU control command", command);
}
uint32 sub_800187DC(uint32 selector)
{
    uint32 value;
    FUNCTION_MARKER(0x800187DC, "SLUS_009.74");
    if (!gpu_port_write(4, selector | 0x10000000))
        draft_fail_fast("Unsupported GPU info selector", selector);
    if (!gpu_port_read(0, &value))
        draft_fail_fast("Unsupported GPU info read", selector);
    return value & 0xFFFFFF;
}
sint32 sub_8001CB9C(void)
{
    FUNCTION_MARKER(0x8001CB9C, "SLUS_009.74");
    return CheckCallback();
}
sint32 sub_80022560(void)
{
    FUNCTION_MARKER(0x80022560, "SLUS_009.74");
    return GetVideoMode();
}
void sub_80022E14(uint32 a1)
{
    FUNCTION_MARKER(0x80022E14u, "SLUS_009.74");
    w_u32(0x800D0A7Cu, a1);
}
uint32 sub_80026AB8(uint32 value)
{
    FUNCTION_MARKER(0x80026AB8, "SLUS_009.74");
    return value ? value ^ 0x80000000u : 0u;
}
uint32 sub_80017EB8(uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80017EB8, "SLUS_009.74");
    return SYS_OBJ_185CPSX(x, y);
}
void sub_800201F8(void)
{
    FUNCTION_MARKER(0x800201F8, "SLUS_009.74");
    SpuSetReverb(0);
}
sint32 sub_8001F6EC(uint32 volume)
{
    CdlATV *native_volume;
    FUNCTION_MARKER(0x8001F6EC, "SLUS_009.74");
    native_volume = psx_addr(volume, 4);
    if (!native_volume)
        xport_unimplemented_failfast();
    CdMix(native_volume);
    return 1;
}
uint32 sub_80022B9C(uint32 destination, uint32 words)
{
    FUNCTION_MARKER(0x80022B9C, "SLUS_009.74");
    return CD_getsector(destination, words);
}
uint32 sub_800251D8(uint32 a1)
{
    uint32 value;
    FUNCTION_MARKER(0x800251D8u, "SLUS_009.74");
    value = r_u16(0x1F801120u);
    w_u32(0x800D0A94u, a1); w_u32(0x800D0A90u, value);
    return value;
}
uint32 sub_80036BF0(uint32 size)
{
    FUNCTION_MARKER(0x80036BF0, "SLUS_009.74");
    return sub_80036C14(size, 0, 0);
}
uint32 sub_8001D1B0(uint32 a1)
{
    uint32 old;
    FUNCTION_MARKER(0x8001D1B0u, "SLUS_009.74");
    old = r_u32(0x800D0A84u);
    w_u32(0x800D0A84u, a1);
    return old;
}
void sub_80019740(uint32 queue)
{
    uint32 offset;
    FUNCTION_MARKER(0x80019740, "SLUS_009.74");
    w_u32(queue, 0);
    w_u8(queue + 4, 0);
    for (offset = 8; offset >= 5; --offset)
        w_u8(queue + offset, 0);
    w_u32(queue + 12, 0);
    w_u32(queue + 16, 0);
    w_u32(queue + 20, 0);
}
void sub_8001CA78(void)
{
    FUNCTION_MARKER(0x8001CA78, "SLUS_009.74");
    ResetCallback();
}
uint32 native_sound_init(void)
{
    sub_8001582C();
    sequence_bind_native();
    return 0;
}

void sub_8001582C(void)
{
    FUNCTION_MARKER(0x8001582C, "SLUS_009.74");
    SsInit();
}
void sub_8002ADFC(void)
{
    sint32 count;
    FUNCTION_MARKER(0x8002ADFC, "SLUS_009.74");
    count = r_s32(0x800358F0);
    if (count > 0) {
        (void)bios_write_guest_native(1, 0x800D1798, count);
        w_u32(0x800358F0, 0);
    }
}
uint32 sub_80021748(uint32 a1, uint32 a2, uint32 a3)
{
    uint32 p;
    FUNCTION_MARKER(0x80021748u, "SLUS_009.74");
    p = 2u * a1 + r_u32(0x800302BCu);
    w_u16(p, a3 ? a2 >> (r_u32(0x800302E4u) & 31u) : a2); return p;
}
void sub_80023C18(uint32 a1, uint32 a2)
{
    uint32 i;
    if (a1) { if (a2) for (i = 0u; i < 4u; ++i) w_u8(a1 + i, r_u8(a2 + i)); else w_u8(a1, 0u); }
}
uint32 sub_80025298(uint32 a1)
{
    uint32 result, buffer;
    FUNCTION_MARKER(0x80025298u, "SLUS_009.74");
    result = draft_indirect_call(r_u32(0x8003474Cu), a1);
    buffer = r_u32(a1 + 60u);
    w_u32(0x800347B4u, result);
    w_u8(buffer, 0u);
    return sub_80024328(a1, 0xFFFFFFFEu);
}
uint32 sub_8001575C(uint32 source, uint32 bytes)
{
    const void *mapped;
    FUNCTION_MARKER(0x8001575C, "SLUS_009.74");
    if (bytes > 0x7EFF0) bytes = 0x7EFF0;
    mapped = psx_addr(source, bytes ? bytes : 1);
    if (!mapped) draft_fail_fast("Invalid SPU write source", source);
    SpuWrite(mapped, bytes);
    if (spu_transfer_failed()) draft_fail_fast("Unsupported SPU write binding", 0x8001575C);
    if (bytes && spu_native_transfer_state->normalized_mode == 0)
        spu_sequence_vm_dma();
    return bytes;
}
uint32 sub_8001F67C(uint32 a1, uint32 a2, uint32 a3)
{
    uint32 handle = draft_missing_call(0x8001A070u, a1 & 255u, a2, 0u, 0u), result;
    if (!handle) return 0u;
    do { result = draft_missing_call(0x8001A658u, handle, a3) & 255u; } while (!result);
    return result == 2u;
}
uint32 sub_80016E38(uint32 mode)
{
    if (r_u8(0x8002DF1Au) >= 2u)
        draft_indirect_call(r_u32(0x8002DF14u), 0x80014858u, mode);
    return draft_indirect_call(r_u32(r_u32(0x8002DF10u) + 60u), mode);
}
/* original SLUS_009.74:80022D74 sha256 e42a08eebce8dd8a56d1d87b06d0ef2012a51510ade6842e3eab262a13566c52 */
uint32 sub_80022D74(uint32 command, uint32 parameters)
{
    FUNCTION_MARKER(0x80022D74, "SLUS_009.74");
    if (r_s32(0x80034618) <= 0 && r_u32(0x800345D4) && r_u32(0x800345F4) == 1)
    {
        w_u32(0x800345F0, 31);
        w_u32(0x800345F4, 2);
        w_u32(0x800345F8, 11);
        /* sdk boundary: TODO bind DS_cw without duplicating its driver */
        return sdk_ds_command_write_native(command & 255, parameters);
    }
    return 0;
}
uint32 sub_80017ED4(uint32 a1)
{
    if (!a1) return 0u;
    return ((r_u8(a1 + 2u) >> 3) << 15) | ((r_u8(a1) >> 3) << 10) | 0xE2000000u
        | ((((0u - (uint32)(sint32)(short)r_u16(a1 + 6u)) & 255u) >> 3) << 5)
        | (((0u - (uint32)(sint32)(short)r_u16(a1 + 4u)) & 255u) >> 3);
}
uint32 sub_80027990(uint32 a1)
{
    w_u8(r_u32(0x80035308u), 2u); w_u8(r_u32(0x80035318u), r_u8(a1));
    w_u8(r_u32(0x8003530Cu), r_u8(a1 + 1u)); w_u8(r_u32(0x80035308u), 3u);
    w_u8(r_u32(0x80035314u), r_u8(a1 + 2u)); w_u8(r_u32(0x80035318u), r_u8(a1 + 3u));
    w_u8(r_u32(0x8003530Cu), 32u); return 0u;
}
uint32 sub_8002A8F0(uint32 a1)
{
    uint32 value = a1 << (r_u32(0x800302E4u) & 31u), p = r_u32(0x800358E4u);
    if (!p) return 0u;
    for (;; p += 8u)
    {
        uint32 flags = r_u32(p), start;
        if (flags & 0x80000000u) continue;
        start = flags & 0xFFFFFFFu;
        if (flags & 0x40000000u) return 0u;
        if (start >= value || value < start + r_u32(p + 4u)) return 1u;
    }
}
uint32 sub_800247C8(void)
{
    uint32 p = r_u32(0x800347ACu);
    w_u32(r_u32(0x800347A8u), 0xFFFFFF7Fu);
    if (r_u16(p + 4u) & 0x80u)
        for (;;) { if (sub_800251F8()) return 0u; if (!(r_u16(r_u32(0x800347ACu) + 4u) & 0x80u)) break; }
    p = r_u32(0x800347ACu); w_u16(p + 10u, r_u16(p + 10u) | 0x10u); return 1u;
}
uint32 sub_800251F8(void)
{
    uint32 value, base, mode, limit;
    FUNCTION_MARKER(0x800251F8u, "SLUS_009.74");
    value = r_u16(0x1F801120u);
    base = r_u32(0x800D0A90u);
    if ((sint32)value < (sint32)base)
    {
        uint32 span = r_u16(0x1F801128u);
        value += span ? r_u16(0x1F801128u) : 0x10000u;
    }
    mode = r_u16(0x1F801124u);
    base = r_u32(0x800D0A90u);
    limit = r_u32(0x800D0A94u);
    value -= base;
    if (!(mode & 0x200u)) value = (uint32)((sint32)value >> 3);
    return (sint32)value >= (sint32)limit;
}
uint32 sub_80017E20(uint32 a1, uint32 a2)
{
    sint32 x = (short)a1, y = (short)a2, width = (short)r_u16(0x8002DF1Cu), height = (short)r_u16(0x8002DF1Eu);
    if (x < 0) x = 0; else if (x > width - 1) x = (short)(width - 1);
    if (y < 0) y = 0; else if (y > height - 1) y = (short)(height - 1);
    return (((uint32)y & 0x3FFu) << 10) | ((uint32)x & 0x3FFu) | 0xE4000000u;
}
uint32 sub_80017234(uint32 ot, uint32 count, uint32 diagnostic_level)
{
    /* TODO Recover the diagnostic level at original callers */
    if (diagnostic_level >= 2u)
        draft_indirect_call(r_u32(0x8002DF14u), 0x800148E4u, ot, count);
    draft_indirect_call(r_u32(r_u32(0x8002DF10u) + 44u), ot, count);
    w_u32(0x8002DFD8u, (0x8002DFC4u & 0xFFFFFFu) | 0x4000000u);
    w_u32(ot, 0x8002DFD8u & 0xFFFFFFu);
    return ot;
}
uint32 sub_8001B3E0(uint32 port, uint32 entry_callback)
{
    uint32 p, code;
    FUNCTION_MARKER(0x8001B3E0, "SLUS_009.74");
    p = draft_indirect_call(entry_callback, port);
    if (r_u8(p + 55u) || r_u8(p + 56u) || (p != r_u32(p + 16u) && r_u8(p + 57u)) || r_u8(r_u32(p + 48u)))
    { code = r_u8(p + 73u); if (code == 2u || code == 3u) return 1u; if (code == 6u) return 4u; }
    return r_u8(p + 73u);
}

/* Prior GPU translation with guest register scaffolding removed */
/* original sha256: 6a418d70667b7ce1584b9d77ca717ccca2506555399ce5c2a6edec8886697e37 */
uint32 sub_80018D40(uint32 mode)
{
    uint32 subtype = mode & 7;
    sint32 reset_mode = 1;
    FUNCTION_MARKER(0x80018D40, "SLUS_009.74");
    gpu_require_native_reset_profile();
    if (subtype == 0)
        reset_mode = 0;
    else if (subtype == 5)
        reset_mode = 5;
    else if (subtype != 1 && subtype != 3) {
        /* native packet submissions have already completed in this profile */
        return 0;
    }
    if (ResetGraph(reset_mode) < 0)
        draft_fail_fast("Native GPU reset failed", mode);
    return subtype == 0 ? gpu_graph_control.type : 0;
}
/* Prior callback translation with guest register scaffolding removed */
uint32 sub_8001CE6C(uint32 a1, uint32 a2)
{
    uint32 slot = 0x8002E1D4u + (a1 << 2), old = r_u32(slot), pointer, active, bit;
    if (a2 != old && r_u16(0x8002E1D0u))
    {
        pointer = r_u32(0x8002F260u); active = r_u16(pointer); w_u16(pointer, 0u);
        bit = 1u << (a1 & 31u); w_u32(slot, a2);
        if (a2) { active |= bit; w_u16(0x8002E200u, r_u16(0x8002E200u) | bit); }
        else { active &= ~bit; w_u16(0x8002E200u, r_u16(0x8002E200u) & ~bit); }
        if (a1 == 0u) { draft_missing_call(0x80022510u, a2 == 0u); draft_missing_call(0x80022520u, 3u, a2 == 0u); }
        if (a1 == 4u) draft_missing_call(0x80022520u, 0u, a2 == 0u);
        if (a1 == 5u) draft_missing_call(0x80022520u, 1u, a2 == 0u);
        if (a1 == 6u) draft_missing_call(0x80022520u, 2u, a2 == 0u);
        w_u16(r_u32(0x8002F260u), active);
    }
    return old;
}
/* initialize the provided native callback driver */
PsxCallbackDriver *sub_8001CBC4(void)
{
    FUNCTION_MARKER(0x8001CBC4, "SLUS_009.74");
    return psx_callback_reset_driver();
}
/* original sha256: 67f23417a0674890e712e22261d3ff39791d6dbcabb9a829eec86402e3ef2279 */
/* shared continuation at 0x800370B8 with semantic incoming values */
void main_loop_native(uint32 module, uint32 state_base, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format)
{
    uint32 record, i, state, heap_base, heap_size, entry;
    for (;;)
    {
        heap_base = r_u32(0x8002F27C);
        heap_size = r_u32(0x8002F280);
        sub_80036B20(heap_base, heap_size);
        if (!PadInitDirectPSX(pad_buffers, pad_buffers + 0x24))
            draft_fail_fast("Main PAD initialization failed", 0x80037060);
        PadStartCom();
        for (i = 0; i < 5; ++i)
            VSync(0);
        libds_initialize_native();
        sub_8001E0EC(1);
        VSync(0);
        record = module_records + 12 * module;
        sub_80037318(r_u32(record + 4), 0x80039D90);
        sub_8001AD98();
        libds_reset_native();
        sub_8001D180();
        VSync(0);
        sub_80036AF8();
        PadStopCom();
        for (i = 0; i < 4; ++i)
            VSync(0);
        entry = r_u32(record + 8);
        main_overlay_entry_native(module, entry);
        sub_80016B60(3);
        DrawSync(0);
        for (i = 0; i < 4; ++i)
            VSync(0);
        sub_8001AF88();
        for (i = 0; i < 4; ++i)
            sub_8001AB5C(0xF2000000 | i);
        sub_80016B60(1);
        sub_8001D0F0(0);
        sub_80019640(0);
        sub_8001D1B0(0);
        sub_8001D140(0);
        sub_80016D40(0);
        sub_8001CB08(0);
        for (i = 0; i < 10; ++i) {
            sub_8001CAA8(i, 0);
            sub_80015B28(diagnostic_format, (sint32)i);
        }
        sub_8001CB6C();
        sub_8001AD38();
        sub_80016B60(3);
        if (module) {
            module = 0;
            continue;
        }
        module = 1;
        if (r_s32(state_base + 0x94) < 11)
            continue;
        module = 2;
        state = r_u32(0x80039C74);
        w_u32(state_base + 0x98, state);
        switch (state)
        {
        case 0: w_u32(state_base + 0x98, 3); break;
        case 1: w_u32(state_base + 0x98, 1); break;
        case 2: w_u32(state_base + 0x98, 2); break;
        case 3: w_u32(state_base + 0x98, 5); break;
        case 4: w_u32(state_base + 0x98, 4); break;
        case 5: w_u32(state_base + 0x98, 0); break;
        case 6: w_u32(state_base + 0x98, 6); break;
        default: break;
        }
    }
}

void sub_80037060(void)
{
    FUNCTION_MARKER(0x80037060, "SLUS_009.74");
    sub_8001E07C();
    sub_8001CA78();
    sub_80016B60(0);
    sub_80016CD4(0);
    main_loop_native(0, 0x800385CC, 0x80038DF0, 0x800385A8, 0x80039D14);
}

void sub_80036E44(uint32 allocation)
{
    uint32 block, size, owner, flags, stored_checksum, checksum, end, next, previous;
    uint32 diagnostic, free_units, used, next_size, next_link, next_flags, next_checksum, previous_size;
    sint32 interrupts_enabled;
    FUNCTION_MARKER(0x80036E44, "SLUS_009.74");
    interrupts_enabled = xport_bios_enter_critical();
    block = allocation - 16;
    size = r_u32(block); owner = r_u32(block + 4); flags = r_u32(block + 8);
    stored_checksum = r_u32(block + 12);
    checksum = size + owner + flags + stored_checksum;
    if (checksum != 0xB562439F) { diagnostic = 0x80036100; goto error; }
    end = block + (size << 4);
    next_size = r_u32(end); next_link = r_u32(end + 4);
    next_flags = r_u32(end + 8); next_checksum = r_u32(end + 12);
    if (next_size + next_link + next_flags + next_checksum != checksum) {
        diagnostic = 0x80036140;
        goto error;
    }
    if ((sint32)flags >= 0) { diagnostic = 0x80036174; goto error; }
    tsp_resource_forget_native(allocation);
    previous = r_u32(0x80039C40);
    free_units = r_u32(0x80039D88);
    w_u32(block + 8, 0);
    size = r_u32(block);
    used = r_u32(0x80039D78);
    next = r_u32(previous + 4);
    w_u32(0x80039D88, free_units + size);
    w_u32(0x80039D78, used - size);
    if (previous != next) {
        for (;;) {
            if ((previous < block && block < next) ||
                (previous >= next && (previous < block || block < next))) break;
            previous = next;
            next = r_u32(previous + 4);
        }
    }
    size = r_u32(block);
    if (block + (size << 4) == next) {
        next_size = r_u32(next);
        w_u32(block, size + next_size);
        next_link = r_u32(next + 4);
        w_u32(block + 4, next_link);
        if (previous == next) previous = block;
    } else {
        w_u32(block + 4, next);
    }
    previous_size = r_u32(previous);
    if (previous + (previous_size << 4) == block) {
        size = r_u32(block);
        w_u32(previous, previous_size + size);
        next_link = r_u32(block + 4);
        block = previous;
        w_u32(previous + 4, next_link);
    } else {
        flags = r_u32(previous + 8);
        w_u32(previous + 4, block);
        w_u32(previous + 12, 0xB562439F - (previous_size + block + flags));
    }
    size = r_u32(block); next = r_u32(block + 4); flags = r_u32(block + 8);
    w_u32(0x80039C40, previous);
    w_u32(block + 12, 0xB562439F - (size + next + flags));
    if (interrupts_enabled) xport_bios_exit_critical();
    return;
error:
    if (interrupts_enabled) xport_bios_exit_critical();
    /* TODO missing SDK printf adapter for the guest string argument */
    draft_missing_call(0x80015B28, 0x80039C50, diagnostic);
}

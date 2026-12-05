#include "psx.h"
#include "psx_spu.h"
#include "psx_stream.h"
#include "batch.h"
/* Unverified draft C; integration is deferred */
#include "game_draft_signatures.h"
#include "xport_trace.h"

sint32 xport_bios_enter_critical(void);
void xport_bios_exit_critical(void);

uint32 sub_8001BE24(uint32 output, uint32 format, uint32 arguments)
{
    FUNCTION_MARKER(0x8001BE24, "SLUS_009.74");
    sprintf_require_native_guest_profile(output, format, arguments);
    return psx_format_arguments(xport_guest_ref(output), xport_guest_ref(format),
        xport_guest_ref(0x8002E168), sprintf_guest_argument_native, &arguments);
}

uint32 sub_80017408(uint32 environment)
{
    DISPENV *native;
    FUNCTION_MARKER(0x80017408, "SLUS_009.74");
    native = psx_addr(environment, sizeof(DISPENV));
    if (!native || (environment & 3))
        draft_fail_fast("Invalid display environment", environment);
    PutDispEnv(native);
    return environment;
}

uint32 sub_80023F04(uint32 a1)
{
    FUNCTION_MARKER(0x80023F04u, "SLUS_009.74");
    uint32 hardware = r_u32(0x800347ACu), channel, counter, count, i, callback;
    w_u16(hardware + 10u, 64u); w_u16(hardware + 10u, 0u); w_u16(hardware + 8u, 13u); w_u16(hardware + 14u, 136u);
    sub_800251D8(r_u8(a1 + 232u) == 8u ? 80u : 145u);
    channel = r_u32(0x80034774u); hardware = r_u32(0x800347ACu);
    w_u16(hardware + 10u, channel ? 0x3003u : 0x1003u);
    counter = 0x8003478Cu + 4u * channel;
    if ((sint32)r_u32(counter) >= 0) {
     while ((sint32)r_u32(0x8003478Cu + 4u * r_u32(0x80034774u)) > 0) {
      counter = 0x8003478Cu + 4u * r_u32(0x80034774u);
      count = r_u32(counter) - 1u; w_u32(counter, count);
      /* TODO Resolve refill callback */
      draft_indirect_call(r_u32(0x80034754u), r_u32(a1 + 12u) + 240u * count);
     }
     counter = 0x8003478Cu + 4u * r_u32(0x80034774u);
     if (!r_u32(counter)) {
      callback = r_u32(0x80034754u);
      w_u32(counter, 0xFFFFFFFFu);
      draft_indirect_call(callback, a1);
      draft_indirect_call(r_u32(0x80034758u), a1);
     }
    }
    hardware = r_u32(0x800347ACu);
    if (!(r_u16(hardware + 4u) & 512u)) goto command_done;
    w_u16(hardware + 10u, r_u16(hardware + 10u) | 16u);
    if (!(r_u16(hardware + 4u) & 512u)) {
     w_u32(r_u32(0x800347A8u), 0xFFFFFF7Fu); goto command_done;
    }
    while (!sub_800251F8()) {}
    w_u8(r_u32(0x800347ACu), 1u); sub_800251D8(2000u);
    if (!sub_800247C8()) return 0u;
    /* TODO Callee outside selected set */
    draft_missing_call(0x80024858u);
    r_u8(r_u32(0x800347ACu)); sub_800251D8(430u);
    for (i = 0u; i < 2u; ++i) {
     while (!(r_u32(r_u32(0x800347A8u)) & 128u)) if (sub_800251F8()) return 0u;
     w_u8(r_u32(0x800347ACu), i ? 1u : 66u); sub_800251D8(60u);
     if (!sub_800247C8()) return 0u;
     draft_missing_call(0x80024858u);
     r_u8(r_u32(0x800347ACu));
     if (!i) sub_800251D8(430u);
    }
    return 0u;
    command_done:
    return r_u8(a1 + 80u) ? r_u8(a1 + 55u) == 0u : 1u;
}

sint32 sub_80018830(uint32 callback, uint32 data, sint32 copy_bytes, uint32 argument)
{
    const GpuPsyqSubmit *profile;
    GpuPsyqCommand command;
    FUNCTION_MARKER(0x80018830, "SLUS_009.74");
    if (copy_bytes < 0 || copy_bytes > 84)
        draft_fail_fast("Unsupported GPU queue copy size", 0x80018830);
    profile = gpu_queue_profile_native();
    if (!profile || !profile->driver)
        draft_fail_fast("Unbound GPU queue profile", 0x80018830);
    command.function = callback;
    command.argument = data;
    command.extra = argument;
    return gpu_psyq_queue_submit(profile, &command, copy_bytes);
}

uint32 sub_80020F48(uint32 a1)
{
    FUNCTION_MARKER(0x80020F48u, "SLUS_009.74");
    return _spu_init(a1);
}

uint32 sub_80017AF8(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80017AF8u, "SLUS_009.74");
    uint32 words = 7u, xy, extent, color;
    sint32 width, height, max_width, max_height;
    w_u32(a1 + 4u, sub_80017D88((uint32)(sint16)r_u16(a2), (uint32)(sint16)r_u16(a2 + 2u)));
    w_u32(a1 + 8u, sub_80017E20((uint32)(sint16)(r_u16(a2 + 4u) + r_u16(a2) - 1u),
     (uint32)(sint16)(r_u16(a2 + 2u) + r_u16(a2 + 6u) - 1u)));
    w_u32(a1 + 12u, sub_80017EB8((uint32)(sint16)r_u16(a2 + 8u), (uint32)(sint16)r_u16(a2 + 10u)));
    w_u32(a1 + 16u, sub_80017D68(r_u8(a2 + 23u), r_u8(a2 + 22u), r_u16(a2 + 20u)));
    w_u32(a1 + 20u, sub_80017ED4(a2 + 12u)); w_u32(a1 + 24u, 0xE6000000u);
    if (r_u8(a2 + 24u)) {
     xy = r_u32(a2); width = (sint16)r_u16(a2 + 4u); height = (sint16)r_u16(a2 + 6u);
     max_width = (sint16)r_u16(0x8002DF1Cu) - 1; max_height = (sint16)r_u16(0x8002DF1Eu) - 1;
     if (width < 0) width = 0; else if (width > max_width) width = max_width;
     if (height < 0) height = 0; else if (height > max_height) height = max_height;
     extent = ((uint32)width & 65535u) | ((uint32)height << 16);
     color = ((uint32)r_u8(a2 + 27u) << 16) | ((uint32)r_u8(a2 + 26u) << 8) | r_u8(a2 + 25u);
     if ((xy & 63u) || (extent & 63u)) {
      xy = (((xy & 65535u) - (uint32)r_u16(a2 + 8u)) & 65535u)
         | (((xy >> 16) - (uint32)r_u16(a2 + 10u)) << 16);
      color |= 0x60000000u;
     } else color |= 0x02000000u;
     words = 10u;
     w_u32(a1 + 28u, color); w_u32(a1 + 32u, xy); w_u32(a1 + 36u, extent);
    }
    w_u8(a1 + 3u, words - 1u);
    return words - 1u;
}

uint32 sub_8001827C(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8001827Cu, "SLUS_009.74");
    sint32 width, height, product, words;
    uint32 blocks, remainder;
    sub_80018FB8();
    width = (sint16)r_u16(a1 + 4u);
    if (width < 0) width = 0; else if (width > (sint16)r_u16(0x8002DF1Cu)) width = (sint16)r_u16(0x8002DF1Cu);
    height = (sint16)r_u16(a1 + 6u);
    w_u16(a1 + 4u, (uint32)width);
    if (height < 0) height = 0; else if (height > (sint16)r_u16(0x8002DF1Eu)) height = (sint16)r_u16(0x8002DF1Eu);
    product = width * height; w_u16(a1 + 6u, (uint32)height);
    words = (product + 1) / 2;
    if (words <= 0) return 0xFFFFFFFFu;
    blocks = (uint32)((product + 1 + ((uint32)(product + 1) >> 31)) >> 5);
    remainder = (uint32)words - 16u * blocks;
    while (!(r_u32(r_u32(0x8002E020u)) & 0x04000000u)) if (sub_80018FEC()) return 0xFFFFFFFFu;
    w_u32(r_u32(0x8002E020u), 0x04000000u); w_u32(r_u32(0x8002E01Cu), 0x01000000u);
    w_u32(r_u32(0x8002E01Cu), 0xA0000000u); w_u32(r_u32(0x8002E01Cu), r_u32(a1));
    w_u32(r_u32(0x8002E01Cu), r_u32(a1 + 4u));
    while (remainder--) { w_u32(r_u32(0x8002E01Cu), r_u32(a2)); a2 += 4u; }
    if (blocks) {
     w_u32(r_u32(0x8002E020u), 0x04000002u); w_u32(r_u32(0x8002E024u), a2);
     w_u32(r_u32(0x8002E028u), (blocks << 16) | 16u); w_u32(r_u32(0x8002E02Cu), 0x01000201u);
    }
    return 0u;
}

uint32 sub_80024328(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80024328u, "SLUS_009.74");
    uint32 io, prior, threshold, buffer, output, timer, mode, serial_status, irq, index, count;
    if ((sint32)a2 < 0) {
     io = r_u32(0x800347ACu); output = r_u32(a1 + 64u); prior = r_u8(io);
     w_u8(a1 + 68u, 255u); w_u8(a1 + 69u, 1u); w_u8(output, ~a2);
     io = r_u32(0x800347ACu);
     while (!(r_u16(io + 4u) & 1u)) {}
     while (!sub_800251F8()) {}
     w_u8(r_u32(0x800347ACu), ~a2); return prior;
    }
    threshold = 136u;
    if ((r_u8(r_u32(a1 + 60u)) >> 4) == 8u && r_u8(a1 + 68u) >= 9u) threshold = 34u;
    timer = r_u16(0x1F801120u);
    io = r_u32(0x800347ACu);
    mode = r_u16(0x1F801124u);
    serial_status = r_u16(io + 4u);
    w_u32(0x800D0A94u, 430u); w_u32(0x800D0A90u, timer); w_u32(0x800D0A98u, mode);
    while (!(serial_status & 2u)) serial_status = r_u16(io + 4u);
    io = r_u32(0x800347ACu); irq = r_u32(0x800347A8u);
    prior = r_u8(io); w_u16(io + 14u, threshold);
    serial_status = r_u32(irq);
    while (!(serial_status & 128u)) {
     if (sub_800251F8()) return 0xFFFFFFECu;
     serial_status = r_u32(r_u32(0x800347A8u));
    }
    w_u8(r_u32(0x800347ACu), a2);
    if (threshold == 34u) {
     irq = r_u32(0x800347A8u); io = r_u32(0x800347ACu);
     w_u32(irq, 0xFFFFFF7Fu);
     w_u16(io + 10u, r_u16(io + 10u) | 16u);
    }
    count = r_u8(a1 + 69u); index = r_u8(a1 + 68u); buffer = r_u32(a1 + 60u) + index;
    w_u8(a1 + 69u, count + 1u); w_u8(buffer, prior); w_u8(a1 + 68u, r_u8(a1 + 68u) + 1u);
    return prior;
}

/* original sha256: adee3d7db3fb4fe4210f3339cc2a9fc790def6a13c081588b8915ed8f45888de */
sint32 sub_80027BDC(void)
{
    uint8 mode = 0, status;
    FUNCTION_MARKER(0x80027BDCu, "SLUS_009.74");
    CdReadyCallback(NULL);
    CdSyncCallback(NULL);
    if (CD_cw(CdlSetmode, &mode, NULL, 0) != 0)
        return -1;
    sub_8001CA78();
    CD_cw(1, NULL, &status, 0);
    if (status & 0x10)
        CD_cw(1, NULL, NULL, 0);
    if (!CdInit())
        return -1;
    if (CD_cw(CdlDemute, NULL, NULL, 0) != 0)
        return -1;
    return CdSync(0, NULL) == CdlComplete ? 0 : -1;
}

uint32 sub_800211C8(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x800211C8u, "SLUS_009.74");
    return sdk_spu_write_by_io_guest_native(a1, a2);
}

uint32 sub_80036C14(uint32 size, uint32 owner, uint32 flags)
{
    uint32 units, first, previous, node, count, next, previous_units, previous_flags;
    uint32 remaining, serial, free_units, used, tag, checksum, high_water, minimum_free;
    sint32 interrupts_enabled;
    FUNCTION_MARKER(0x80036C14, "SLUS_009.74");
    if (!size) return 0;
    interrupts_enabled = xport_bios_enter_critical();
    units = ((size + 15) >> 4) + 1;
    first = r_u32(0x80039C40);
    previous = first;
    node = r_u32(previous + 4);
    for (;;) {
        count = r_u32(node);
        if (count >= units) break;
        previous = node;
        if (node == first) goto allocation_failed;
        node = r_u32(node + 4);
    }
    if (count == units) {
        if (node == previous) goto allocation_failed;
        next = r_u32(node + 4);
        previous_units = r_u32(previous);
        previous_flags = r_u32(previous + 8);
        checksum = 0xB562439F - (previous_units + next + previous_flags);
        w_u32(previous + 4, next);
        w_u32(previous + 12, checksum);
    } else {
        next = r_u32(node + 4);
        previous_flags = r_u32(node + 8);
        remaining = count - units;
        w_u32(node, remaining);
        checksum = 0xB562439F - (remaining + next + previous_flags);
        w_u32(node + 12, checksum);
        node += remaining << 4;
    }
    w_u32(0x80039C40, previous);
    serial = r_u32(0x80039D70);
    free_units = r_u32(0x80039D88);
    tag = flags | 0x80000000 | serial;
    checksum = 0xB562439F - (units + owner + tag);
    free_units -= units;
    used = r_u32(0x80039D78);
    w_u32(node + 12, checksum);
    high_water = r_u32(0x80039D58);
    w_u32(node, units); w_u32(node + 4, owner); w_u32(node + 8, tag);
    w_u32(0x80039D88, free_units);
    used += units;
    w_u32(0x80039D78, used);
    if ((sint32)high_water < (sint32)used) w_u32(0x80039D58, used);
    minimum_free = r_u32(0x80039D80);
    if ((sint32)free_units < (sint32)minimum_free) w_u32(0x80039D80, free_units);
    w_u32(0x80039D70, serial + 0x10000);
    if (interrupts_enabled) xport_bios_exit_critical();
    return node + 16;
allocation_failed:
    if (interrupts_enabled) xport_bios_exit_critical();
    return 0;
}

sint32 sub_80018FEC(void)
{
    const GpuPsyqTimeout *profile;
    sint32 alive;
    FUNCTION_MARKER(0x80018FEC, "SLUS_009.74");
    profile = gpu_timeout_profile_native();
    alive = gpu_psyq_timeout_check(profile);
    if (alive < 0)
        draft_fail_fast("Unbound GPU timeout profile", 0x80018FEC);
    if (alive) return 0;
    gpu_timeout_recover_native();
    return -1;
}

void sub_80037C70(uint32 name, uint32 source_pair, uint32 value)
{
    uint32 destination, length, word, pair, slot, next, limit;
    FUNCTION_MARKER(0x80037C70u, "SLUS_009.74");
    destination = r_u32(0x80039D34);
    length = sub_8001AC88(name);
    while (length >= 4) {
        word = r_u32(name);
        name += 4;
        length -= 4;
        w_u32(destination, word);
        destination += 4;
    }
    while (length) {
        word = r_u8(name);
        ++name;
        --length;
        w_u8(destination, word);
        ++destination;
    }
    w_u8(destination, 0);
    pair = r_u32(0x80039D3C);
    word = r_u32(source_pair);
    slot = r_u32(0x80039D40);
    w_u32(pair, word);
    word = r_u32(source_pair + 4);
    w_u32(pair + 4, word);
    w_u32(slot, value);
    next = r_u32(0x80039D34);
    pair = r_u32(0x80039D3C);
    limit = r_u32(0x80039D38);
    next += 16;
    pair += 8;
    w_u32(0x80039D3C, pair);
    slot = r_u32(0x80039D40);
    w_u32(0x80039D34, next);
    slot += 4;
    w_u32(0x80039D40, slot);
    if (limit < next) {
        w_u32(0x80039D34, 0x80038E38);
        w_u32(0x80039D3C, 0x80039638);
        w_u32(0x80039D40, 0x80039A38);
    }
}

uint32 sub_800233D4(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x800233D4u, "SLUS_009.74");
    uint32 mode = a1 & 255u;
    sub_80023AD0(mode, a2);
    w_u32(0x8003461Cu, 0u); w_u32(0x80034618u, 0u);
    if (mode == 2u && r_u8(0x800345D8u) != 1u &&
     (r_u8(0x800345D8u) != 9u || !(r_u32(0x80034608u) & 0xFF00FFu)))
     w_u8(0x80034624u, 1u);
    if (r_u8(0x800345ECu) & 16u) mode = 5u;
    if (r_u32(0x800345F0u) == 31u) sub_800234E4(mode, a2);
    else if (r_u32(0x800345F0u) == 32u) sub_800236C8(mode, a2);
    else {
     /* TODO Callee outside selected function set */
     draft_missing_call(0x80023950u, mode, a2);
    }
    if (!r_u32(0x80034618u)) w_u32(0x800345F0u, 33u);
    return 33u;
}

uint32 sub_80024238(uint32 a1)
{
    FUNCTION_MARKER(0x80024238u, "SLUS_009.74");
    uint32 index = r_u32(0x80034778u), callback = r_u32(0x800347BCu + index * 4u);
    sint32 value;
    w_u32(0x80034778u, index + 1u);
    /* TODO Resolve callback signatures and preserved incoming context */
    value = (sint32)draft_indirect_call(callback, a1);
    if (value < 0) return draft_indirect_call(r_u32(0x80034734u), (uint32)value);
    index = r_u32(0x80034778u);
    if (index) {
     if (index != 3u || r_u8(r_u32(a1 + 60u)) != 128u) {
      sub_800251D8(60u);
      if (!sub_800247C8()) draft_indirect_call(r_u32(0x80034734u), 0xFFFFFFFDu);
     }
     index = r_u32(0x80034778u);
    }
    if ((sint32)index >= 5) w_u32(0x80034778u, index - 1u);
    return index - 1u;
}



uint32 sub_800252E0(uint32 a1)
{
    FUNCTION_MARKER(0x800252E0u, "SLUS_009.74");
    uint32 mode;
    /* TODO Resolve stored callbacks */
    if (r_u32(0x80034774u) == r_u32(0x80034784u) && r_u32(0x80034770u)) {
     draft_indirect_call(r_u32(0x80034764u));
     draft_indirect_call(r_u32(0x80034760u));
    }
    if (r_u32(0x800347B4u)) {
     draft_indirect_call(r_u32(0x8003474Cu), r_u32(a1 + 12u));
     draft_indirect_call(r_u32(0x8003474Cu), r_u32(a1 + 12u) + 240u);
    }
    mode = r_u8(a1 + 55u);
    return sub_8002454C(a1, mode ? mode : 66u);
}

uint32 sub_80036B20(uint32 start, uint32 size)
{
    uint32 header, units, tail;
    FUNCTION_MARKER(0x80036B20, "SLUS_009.74");
    w_u32(0x80039D50, start); w_u32(0x80039D54, size);
    draft_missing_call(0x80015B28, 0x80036078, start, size);
    header = (start + 15) & ~15;
    units = (size >> 4) - 2; tail = header + (units << 4);
    w_u32(0x80039D88, units); w_u32(0x80039D80, units);
    w_u32(header, units); w_u32(header + 12, 0xB562439F - (units + header));
    w_u32(0x80039D68, start); w_u32(0x80039D60, size);
    w_u32(0x80039C40, header); w_u32(0x80039D58, 0); w_u32(0x80039D78, 0);
    w_u32(header + 4, header); w_u32(header + 8, 0); w_u32(0x80039C44, header);
    w_u32(tail, 0); w_u32(tail + 4, header); w_u32(tail + 8, 0);
    w_u32(tail + 12, 0xB562439F - header);
    w_u32(0x80039C48, tail); w_u32(0x80039D70, 0x10000);
    tsp_resource_forget_native(0);
    return draft_missing_call(0x80015B28, 0x800360E0);
}

uint32 sub_80017348(uint32 environment)
{
    DRAWENV *native;
    FUNCTION_MARKER(0x80017348, "SLUS_009.74");
    native = psx_addr(environment, sizeof(DRAWENV));
    if (!native || (environment & 3))
        draft_fail_fast("Invalid draw environment", environment);
    PutDrawEnv(native);
    return environment;
}

uint32 sub_800170AC(uint32 rectangle, uint32 x, uint32 y)
{
    PSX_RECT *area;
    FUNCTION_MARKER(0x800170AC, "SLUS_009.74");
    if (!r_u16(rectangle + 4)) return 0xFFFFFFFF;
    if (!r_u16(rectangle + 6)) return 0xFFFFFFFF;
    area = psx_addr(rectangle, 8);
    if (!area || (rectangle & 1))
        draft_fail_fast("Invalid image move rectangle", rectangle);
    return MoveImage(area, (uint16)x, (uint16)y);
}

uint32 sub_80019130(uint32 a1)
{
    FUNCTION_MARKER(0x80019130u, "SLUS_009.74");
    uint32 data = r_u32(0x8002E01Cu);
    w_u32(r_u32(0x8002E020u), 0x10000007u);
    if ((r_u32(data) & 0xFFFFFFu) == 2u) {
     if (!(a1 & 8u)) return 1u;
     w_u32(r_u32(0x8002E020u), 0x09000001u); return 2u;
    }
    w_u32(data, (r_u32(r_u32(0x8002E020u)) & 0x3FFFu) | 0xE1001000u);
    (void)r_u32(r_u32(0x8002E01Cu));
    return 0u;
}



uint32 sub_80017D88(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80017D88u, "SLUS_009.74");
    sint32 x = (sint16)a1, y = (sint16)a2;
    sint32 max_x = (sint16)r_u16(0x8002DF1Cu) - 1;
    sint32 max_y = (sint16)r_u16(0x8002DF1Eu) - 1;
    if (x < 0) x = 0; else if (x > max_x) x = max_x;
    if (y < 0) y = 0; else if (y > max_y) y = max_y;
    return (((uint32)y & 1023u) << 10) | ((uint32)x & 1023u) | 0xE3000000u;
}

uint32 sub_8001B730(uint32 context, uint32 value, uint32 mode, uint32 entry_callback)
{
    FUNCTION_MARKER(0x8001B730u, "SLUS_009.74");
    uint32 object, advertised;
    object = draft_indirect_call(entry_callback, context, value, mode);
    if (draft_indirect_call(r_u32(0x80034750u), object)) return 0u;
    w_u8(object + 70u, 1u);
    w_u32(object + 20u, 0x8001B7C4u);
    advertised = r_u8(object + 228u);
    w_u8(object + 81u, value);
    w_u8(object + 82u, mode);
    w_u32(object + 24u, 0x8001B81Cu);
    w_u8(object + 83u, value == advertised);
    return 1u;
}

uint32 sub_80028AD4(void)
{
    FUNCTION_MARKER(0x80028AD4u, "SLUS_009.74");
    uint32 node = r_u32(0x800CBCFCu) + 32u * r_u32(0x800CBD04u);
    uint32 result, callback, word, i;
    w_u16(node, 2u);
    /* Paired unaligned words are copied as guest bytes */
    word = 0u;
    for (i = 0u; i < 4u; ++i) word |= (uint32)r_u8(node + 28u + i) << (i * 8u);
    for (i = 0u; i < 4u; ++i) w_u8(0x800D1678u + i, word >> (i * 8u));
    result = r_u32(node + 8u);
    w_u32(0x800D167Cu, result);
    w_u32(0x800CBD04u, r_u32(0x800CBD00u));
    callback = r_u32(0x800CBCC4u);
    /* TODO Resolve completion callback */
    if (callback) result = draft_indirect_call(callback, callback);
    w_u32(0x800CBCF4u, 0u);
    return result;
}


uint32 sub_800216C4(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x800216C4u, "SLUS_009.74");
    if (r_u32(0x800302D8u)) sub_800211C8(a1, a2);
    else {
     uint32 units = r_u16(0x800302D4u);
     uint32 shift = r_u32(0x800302E4u);
     uint32 transfer = units << (shift & 31u);
     sub_80021444(2u, transfer, 0u);
     /* mode 1 ignores both remaining arguments */
     sub_80021444(1u, 0u, 0u);
     sub_80021444(3u, a1, a2);
    }
    return a2;
}

uint32 sub_80023B80(void)
{
    FUNCTION_MARKER(0x80023B80u, "SLUS_009.74");
    uint32 result, mode;
    w_u32(0x800345D4u, 0u);
    /* TODO Missing CD SDK adapter */
    draft_missing_call(0x80027A18u);
    result = 2u;
    w_u32(0x8003461Cu, 0u);
    w_u32(0x80034618u, 0u);
    if (r_u32(0x800345F4u) == 2u) {
     mode = r_u32(0x800345F8u);
     result = mode == 11u ? 17u : 16u;
     if (mode == 11u || mode == 17u || mode == 16u) {
      result = 0x800345F4u;
      w_u32(0x800345F4u, 1u); w_u32(0x800345F8u, 11u);
     }
    }
    return result;
}

uint32 sub_80023D0C(void)
{
    FUNCTION_MARKER(0x80023D0Cu, "SLUS_009.74");
    uint32 io = r_u32(0x800347A8u);
    uint32 callback;
    if (!(r_u32(io + 4u) & 1u) || !(r_u32(io) & 1u)) return 0u;
    callback = r_u32(0x8003475Cu);
    /* TODO Resolve optional callback */
    if (callback) draft_indirect_call(callback);
    return 1u;
}

uint32 sub_8001F55C(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x8001F55Cu, "SLUS_009.74");
    uint32 request, result;
    /* TODO Missing SDK request and completion adapters */
    request = draft_missing_call(0x8001A070u, a1 & 255u, a2, 0u, 0u);
    if (!request) return 0u;
    do { result = draft_missing_call(0x8001A658u, request, a3) & 255u; } while (!result);
    return result == 2u;
}

uint32 sub_800218D8(void)
{
    FUNCTION_MARKER(0x800218D8u, "SLUS_009.74");
    volatile uint32 accumulator = 13u;
    uint32 i;
    for (i = 0u; i < 60u; ++i) accumulator *= 13u;
    return 0u;
}

sint32 sub_80037318(uint32 filename, uint32 destination)
{
    uint32 size;
    sint32 result;
    FUNCTION_MARKER(0x80037318, "SLUS_009.74");
    result = sub_800363FC(filename, &size, destination) ? 0 : -1;
    xport_bios_enter_critical();
    FlushCache();
    xport_bios_exit_critical();
    return result;
}

void sub_80023C60(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80023C60u, "SLUS_009.74");
    uint32 i;
    if (!a1) return;
    if (!a2) { w_u8(a1, 0u); return; }
    for (i = 0u; i < 8u; ++i) w_u8(a1 + i, r_u8(a2 + i));
}

uint32 sub_80022E64(uint32 command, uint32 parameters)
{
    FUNCTION_MARKER(0x80022E64u, "SLUS_009.74");
    if ((sint32)r_u32(0x80034618u) > 0) return 0u;
    w_u32(0x800345F0u, 32u);
    return sub_80022EA4(command & 255u, parameters);
}

uint32 sub_800266BC(uint32 environment, uint32 (*continuation)(void))
{
    FUNCTION_MARKER(0x800266BCu, "SLUS_009.74");
    /* Reuse the audited native IRQ continuation instead of saving guest registers */
    native_irq_prepare(environment, continuation);
    return 0u;
}

void sub_80018FB8(void)
{
    const GpuPsyqTimeout *profile;
    FUNCTION_MARKER(0x80018FB8, "SLUS_009.74");
    profile = gpu_timeout_profile_native();
    if (gpu_psyq_timeout_begin(profile) != 1)
        draft_fail_fast("Unbound GPU timeout profile", 0x80018FB8);
}

uint32 sub_8001CAA8(uint32 index, uint32 callback)
{
    FUNCTION_MARKER(0x8001CAA8u, "SLUS_009.74");
    return irq_callback_image_guest(index, callback, NULL);
}

uint32 sub_8001CB3C(uint32 slot, uint32 callback)
{
    FUNCTION_MARKER(0x8001CB3Cu, "SLUS_009.74");
    return vsync_callback_image_guest(slot, callback, NULL);
}

uint32 sub_80036AF8(void)
{
    uint32 start, size;
    FUNCTION_MARKER(0x80036AF8u, "SLUS_009.74");
    start = r_u32(0x80039D50u);
    size = r_u32(0x80039D54u);
    return sub_80036B20(start, size);
}

uint32 sub_80029420(uint32 a1)
{
    FUNCTION_MARKER(0x80029420u, "SLUS_009.74");
    return spu_sequence_vm_transfer_mode(a1);
}

uint32 sub_8001D0F0(uint32 callback)
{
    FUNCTION_MARKER(0x8001D0F0u, "SLUS_009.74");
    return sub_8001CAD8(3u, callback);
}

uint32 sub_8002ACD0(uint32 callback)
{
    FUNCTION_MARKER(0x8002ACD0u, "SLUS_009.74");
    return sub_8001CAD8(4u, callback);
}

uint32 sub_8001D180(void)
{
    FUNCTION_MARKER(0x8001D180u, "SLUS_009.74");
    return sub_80022D34();
}

void sub_800203F8(void)
{
    FUNCTION_MARKER(0x800203F8u, "SLUS_009.74");
    sub_80021B80(0);
}

void sub_8001FC58(void)
{
    FUNCTION_MARKER(0x8001FC58u, "SLUS_009.74");
    if (SpuSetReverb(1) < 0)
        xport_unimplemented_failfast();
}

void sub_80028BB0(uint32 mask, uint32 start, uint32 end)
{
    FUNCTION_MARKER(0x80028BB0u, "SLUS_009.74");
    StSetMaskFieldsNative(mask, start, end);
}

uint16 sub_8001CBAC(uint16 mask)
{
    FUNCTION_MARKER(0x8001CBACu, "SLUS_009.74");
    return psx_irq_native_mask_exchange(mask);
}

uint32 sub_80029448(void)
{
    FUNCTION_MARKER(0x80029448u, "SLUS_009.74");
    return spu_native_transfer_state->completion != 1u;
}

uint32 sub_8001AD38(void)
{
    FUNCTION_MARKER(0x8001AD38u, "SLUS_009.74");
    xport_bios_exit_critical();
    return 0u;
}

uint32 sub_8001AF88(void)
{
    FUNCTION_MARKER(0x8001AF88u, "SLUS_009.74");
    return (uint32)xport_bios_enter_critical();
}

uint32 sub_80022E38(void)
{
    FUNCTION_MARKER(0x80022E38u, "SLUS_009.74");
    return r_u8(0x80034601u);
}

void sub_80022DFC(uint32 a1)
{
    FUNCTION_MARKER(0x80022DFCu, "SLUS_009.74");
    w_u32(0x800D0A74u, a1);
}

void sub_80022DF0(uint32 a1)
{
    FUNCTION_MARKER(0x80022DF0u, "SLUS_009.74");
    w_u32(0x800D0A70u, a1);
}


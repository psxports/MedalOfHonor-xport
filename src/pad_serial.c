#include "pad_serial.h"
#include "game_draft_signatures.h"
#include "psx.h"

#define PAD_SERIAL_BASE 0x1F801040u
#define PAD_IRQ_STATUS 0x1F801070u

typedef struct
{
    uint32 start;
    uint32 limit;
    uint32 mode;
    uint32 first_port_ticks;
    uint32 second_port_ticks;
    uint32 remaining;
    uint32 prepare_children;
    uint32 skip_prepare;
} PAD_TRANSFER;

static PAD_TRANSFER transfer;

void pad_serial_reset(void)
{
    transfer = (PAD_TRANSFER){0};
}

static uint32 pad_wait_ack(uint32 port)
{
    uint32 timer = r_u16(0x1F801120u);
    uint32 irq = PAD_IRQ_STATUS, status;
    if (!port)
        port = PAD_SERIAL_BASE;
    w_u32(irq, 0xFFFFFF7Fu);
    status = r_u16(port + 4u);
    transfer.limit = 60u;
    transfer.start = timer;
    while (status & 128u)
    {
        if (pad_timer_expired())
            return 0u;
        status = r_u16(PAD_SERIAL_BASE + 4u);
    }
    port = PAD_SERIAL_BASE;
    w_u16(port + 10u, r_u16(port + 10u) | 16u);
    return 1u;
}

uint32 pad_poll_vblank(void)
{
    FUNCTION_MARKER(0x80023D0Cu, "SLUS_009.74");
    uint32 io = PAD_IRQ_STATUS;
    uint32 callback;
    if (!(r_u32(io + 4u) & 1u) || !(r_u32(io) & 1u))
        return 0u;
    callback = r_u32(0x8003475Cu);
    /* TODO resolve optional callback */
    if (callback)
        draft_indirect_call(callback);
    return 1u;
}

uint32 pad_poll_ports(void)
{
    uint32 port = PAD_SERIAL_BASE, current;
    if (r_u16(port + 10u) & 2u)
    {
        w_u16(port + 10u, 0u);
        return 0u;
    }
    w_u32(0x800347A4u, 1u);
    if (r_u32(0x80034784u) && (sint32)transfer.first_port_ticks < 150)
        transfer.first_port_ticks = transfer.first_port_ticks + 1u;
    if (!r_u32(0x80034788u) && (sint32)transfer.second_port_ticks < 150)
        transfer.second_port_ticks = transfer.second_port_ticks + 1u;
    if (r_u32(0x8003476Cu) && (sint32)r_u32(0x80034788u) >= (sint32)r_u32(0x80034784u))
    {
        current = r_u32(0x80034784u);
        w_u32(0x80034778u, 0u);
        w_u32(0x80034774u, current);
        if (!pad_select_port(r_u32(0x80034768u) + 240u * current))
            draft_indirect_call(r_u32(0x80034734u), 0xFFFFu);
        w_u32(0x8003477Cu, 0u);
        while ((sint32)r_u32(0x80034788u) >= (sint32)r_u32(0x80034774u))
        {
            pad_run_step(r_u32(0x80034768u) + 240u * r_u32(0x80034774u));
        }
        w_u16(PAD_SERIAL_BASE + 14u, 136u);
    }
    return 0u;
}

uint32 pad_select_port(uint32 owner)
{
    FUNCTION_MARKER(0x80023F04u, "SLUS_009.74");
    uint32 hardware = PAD_SERIAL_BASE, channel, counter, count, i, callback;
    w_u16(hardware + 10u, 64u);
    w_u16(hardware + 10u, 0u);
    w_u16(hardware + 8u, 13u);
    w_u16(hardware + 14u, 136u);
    pad_timer_start(r_u8(owner + 232u) == 8u ? 80u : 145u);
    channel = r_u32(0x80034774u);
    hardware = PAD_SERIAL_BASE;
    w_u16(hardware + 10u, channel ? 0x3003u : 0x1003u);
    counter = 0x8003478Cu + 4u * channel;
    if ((sint32)r_u32(counter) >= 0)
    {
        while ((sint32)r_u32(0x8003478Cu + 4u * r_u32(0x80034774u)) > 0)
        {
            counter = 0x8003478Cu + 4u * r_u32(0x80034774u);
            count = r_u32(counter) - 1u;
            w_u32(counter, count);
            /* TODO resolve refill callback */
            draft_indirect_call(r_u32(0x80034754u), r_u32(owner + 12u) + 240u * count);
        }
        counter = 0x8003478Cu + 4u * r_u32(0x80034774u);
        if (!r_u32(counter))
        {
            callback = r_u32(0x80034754u);
            w_u32(counter, 0xFFFFFFFFu);
            draft_indirect_call(callback, owner);
            draft_indirect_call(r_u32(0x80034758u), owner);
        }
    }
    hardware = PAD_SERIAL_BASE;
    if (!(r_u16(hardware + 4u) & 512u))
        goto command_done;
    w_u16(hardware + 10u, r_u16(hardware + 10u) | 16u);
    if (!(r_u16(hardware + 4u) & 512u))
    {
        w_u32(PAD_IRQ_STATUS, 0xFFFFFF7Fu);
        goto command_done;
    }
    while (!pad_timer_expired())
    {
    }
    w_u8(PAD_SERIAL_BASE, 1u);
    pad_timer_start(2000u);
    if (!pad_acknowledge())
        return 0u;
    pad_wait_receive();
    r_u8(PAD_SERIAL_BASE);
    pad_timer_start(430u);
    for (i = 0u; i < 2u; ++i)
    {
        while (!(r_u32(PAD_IRQ_STATUS) & 128u))
        {
            if (pad_timer_expired())
                return 0u;
        }
        w_u8(PAD_SERIAL_BASE, i ? 1u : 66u);
        pad_timer_start(60u);
        if (!pad_acknowledge())
            return 0u;
        pad_wait_receive();
        r_u8(PAD_SERIAL_BASE);
        if (!i)
            pad_timer_start(430u);
    }
    return 0u;
command_done:
    return r_u8(owner + 80u) ? r_u8(owner + 55u) == 0u : 1u;
}

uint32 pad_run_step(uint32 owner)
{
    FUNCTION_MARKER(0x80024238u, "SLUS_009.74");
    uint32 index = r_u32(0x80034778u), callback = r_u32(0x800347BCu + index * 4u);
    sint32 value;
    w_u32(0x80034778u, index + 1u);
    /* TODO resolve callback signatures and preserved incoming context */
    value = (sint32)draft_indirect_call(callback, owner);
    if (value < 0)
        return draft_indirect_call(r_u32(0x80034734u), (uint32)value);
    index = r_u32(0x80034778u);
    if (index)
    {
        if (index != 3u || r_u8(r_u32(owner + 60u)) != 128u)
        {
            pad_timer_start(60u);
            if (!pad_acknowledge())
                draft_indirect_call(r_u32(0x80034734u), 0xFFFFFFFDu);
        }
        index = r_u32(0x80034778u);
    }
    if ((sint32)index >= 5)
        w_u32(0x80034778u, index - 1u);
    return index - 1u;
}

uint32 pad_exchange_byte(uint32 owner, uint32 command)
{
    FUNCTION_MARKER(0x80024328u, "SLUS_009.74");
    uint32 io, prior, threshold, buffer, output, timer, mode, serial_status, irq, index, count;
    if ((sint32)command < 0)
    {
        io = PAD_SERIAL_BASE;
        output = r_u32(owner + 64u);
        prior = r_u8(io);
        w_u8(owner + 68u, 255u);
        w_u8(owner + 69u, 1u);
        w_u8(output, ~command);
        io = PAD_SERIAL_BASE;
        while (!(r_u16(io + 4u) & 1u))
        {
        }
        while (!pad_timer_expired())
        {
        }
        w_u8(PAD_SERIAL_BASE, ~command);
        return prior;
    }
    threshold = 136u;
    if ((r_u8(r_u32(owner + 60u)) >> 4) == 8u && r_u8(owner + 68u) >= 9u)
        threshold = 34u;
    timer = r_u16(0x1F801120u);
    io = PAD_SERIAL_BASE;
    mode = r_u16(0x1F801124u);
    serial_status = r_u16(io + 4u);
    transfer.limit = 430u;
    transfer.start = timer;
    transfer.mode = mode;
    while (!(serial_status & 2u))
    {
        serial_status = r_u16(io + 4u);
    }
    io = PAD_SERIAL_BASE;
    irq = PAD_IRQ_STATUS;
    prior = r_u8(io);
    w_u16(io + 14u, threshold);
    serial_status = r_u32(irq);
    while (!(serial_status & 128u))
    {
        if (pad_timer_expired())
            return 0xFFFFFFECu;
        serial_status = r_u32(PAD_IRQ_STATUS);
    }
    w_u8(PAD_SERIAL_BASE, command);
    if (threshold == 34u)
    {
        irq = PAD_IRQ_STATUS;
        io = PAD_SERIAL_BASE;
        w_u32(irq, 0xFFFFFF7Fu);
        w_u16(io + 10u, r_u16(io + 10u) | 16u);
    }
    count = r_u8(owner + 69u);
    index = r_u8(owner + 68u);
    buffer = r_u32(owner + 60u) + index;
    w_u8(owner + 69u, count + 1u);
    w_u8(buffer, prior);
    w_u8(owner + 68u, r_u8(owner + 68u) + 1u);
    return prior;
}

uint32 pad_send_byte(uint32 owner, uint32 command)
{
    uint32 control = 136u, received, timer, elapsed, index, port;
    uint32 status_port, timer_base, timer_limit;
    if ((r_u8(r_u32(owner + 60u)) >> 4) == 8u && r_u8(owner + 68u) >= 9u)
        control = 34u;
    port = PAD_SERIAL_BASE;
    while (!(r_u16(port + 4u) & 2u))
    {
    }
    pad_timer_start(400u);
    port = PAD_SERIAL_BASE;
    received = r_u8(port);
    w_u16(port + 14u, (uint16)((!r_u8(owner + 68u) && (received >> 4) == 8u) ? 34u : control));
    status_port = PAD_IRQ_STATUS;
    if (!(r_u32(status_port) & 128u))
    {
        timer_base = transfer.start;
        timer_limit = transfer.limit;
        do
        {
            r_u16(0x1F801124u);
            timer = r_u16(0x1F801120u);
            if ((sint32)timer < (sint32)timer_base)
            {
                if (r_u16(0x1F801128u))
                    timer += r_u16(0x1F801128u);
                else
                    timer += 0x10000u;
            }
            index = r_u16(0x1F801124u);
            elapsed = timer - timer_base;
            if (!(index & 512u))
                elapsed = (uint32)((sint32)elapsed >> 3);
            if ((sint32)elapsed >= (sint32)timer_limit)
                return 0xFFFFFFFEu;
        } while (!(r_u32(status_port) & 128u));
    }
    if (r_u8(owner + 232u) != 8u && r_u32(0x80034778u) == 2u)
    {
        pad_timer_start(60u);
        while (!pad_timer_expired())
        {
        }
    }
    w_u8(PAD_SERIAL_BASE, (uint8)command);
    if (r_u32(0x80034778u) == 3u && received == 128u)
    {
        port = PAD_SERIAL_BASE;
        w_u32(PAD_IRQ_STATUS, 0xFFFFFF7Fu);
        w_u16(port + 10u, r_u16(port + 10u) | 16u);
    }
    timer = r_u8(owner + 69u);
    index = r_u8(owner + 68u);
    w_u8(owner + 69u, (uint8)(timer + 1u));
    if (index != 255u)
        w_u8(r_u32(owner + 60u) + r_u8(owner + 68u), (uint8)received);
    w_u8(owner + 68u, (uint8)(r_u8(owner + 68u) + 1u));
    return received;
}

uint32 pad_acknowledge(void)
{
    uint32 p = PAD_SERIAL_BASE;
    w_u32(PAD_IRQ_STATUS, 0xFFFFFF7Fu);
    if (r_u16(p + 4u) & 0x80u)
        for (;;)
        {
            if (pad_timer_expired())
                return 0u;
            if (!(r_u16(PAD_SERIAL_BASE + 4u) & 0x80u))
                break;
        }
    p = PAD_SERIAL_BASE;
    w_u16(p + 10u, r_u16(p + 10u) | 0x10u);
    return 1u;
}

uint32 pad_wait_receive(void)
{
    uint32 port, ready;
    FUNCTION_MARKER(0x80024858, "SLUS_009.74");
    port = PAD_SERIAL_BASE;
    do
    {
        ready = r_u16(port + 4) & 2;
    } while (!ready);
    return ready;
}

uint32 pad_timer_start(uint32 ticks)
{
    uint32 value;
    FUNCTION_MARKER(0x800251D8u, "SLUS_009.74");
    value = r_u16(0x1F801120u);
    transfer.limit = ticks;
    transfer.start = value;
    return value;
}

uint32 pad_timer_expired(void)
{
    uint32 value, base, mode, limit;
    FUNCTION_MARKER(0x800251F8u, "SLUS_009.74");
    value = r_u16(0x1F801120u);
    base = transfer.start;
    if ((sint32)value < (sint32)base)
    {
        uint32 span = r_u16(0x1F801128u);
        value += span ? r_u16(0x1F801128u) : 0x10000u;
    }
    mode = r_u16(0x1F801124u);
    base = transfer.start;
    limit = transfer.limit;
    value -= base;
    if (!(mode & 0x200u))
        value = (uint32)((sint32)value >> 3);
    return (sint32)value >= (sint32)limit;
}

uint32 pad_begin_response(uint32 owner)
{
    uint32 result, buffer;
    FUNCTION_MARKER(0x80025298u, "SLUS_009.74");
    result = draft_indirect_call(r_u32(0x8003474Cu), owner);
    buffer = r_u32(owner + 60u);
    transfer.prepare_children = result;
    w_u8(buffer, 0u);
    return pad_exchange_byte(owner, 0xFFFFFFFEu);
}

uint32 pad_send_command(uint32 owner)
{
    FUNCTION_MARKER(0x800252E0u, "SLUS_009.74");
    uint32 mode;
    /* TODO resolve stored callbacks */
    if (r_u32(0x80034774u) == r_u32(0x80034784u) && r_u32(0x80034770u))
    {
        draft_indirect_call(r_u32(0x80034764u));
        draft_indirect_call(r_u32(0x80034760u));
    }
    if (transfer.prepare_children)
    {
        draft_indirect_call(r_u32(0x8003474Cu), r_u32(owner + 12u));
        draft_indirect_call(r_u32(0x8003474Cu), r_u32(owner + 12u) + 240u);
    }
    mode = r_u8(owner + 55u);
    return pad_send_byte(owner, mode ? mode : 66u);
}

uint32 pad_read_length(uint32 object)
{
    uint32 callback, buffer, mode = 0u, result, units;
    FUNCTION_MARKER(0x800253B8u, "SLUS_009.74");
    if (transfer.prepare_children)
    {
        buffer = r_u32(object + 12u);
        callback = r_u32(0x8003474Cu);
        draft_indirect_call(callback, buffer + 480u);
        buffer = r_u32(object + 12u);
        callback = r_u32(0x8003474Cu);
        draft_indirect_call(callback, buffer + 720u);
    }
    if (!r_u8(object + 55u))
        mode = r_u32(0x80034780u);
    result = pad_send_byte(object, mode);
    if ((sint32)result < 0)
        return result;
    units = 2u * (result & 15u);
    transfer.remaining = units;
    if (!units)
        transfer.remaining = 32u;
    return 0u;
}

uint32 pad_check_response(uint32 owner)
{
    uint32 skip = 0u, output, callback_mode, callback;
    FUNCTION_MARKER(0x80025464u, "SLUS_009.74");
    if (r_u32(0x80034780u) && (r_u8(r_u32(owner + 60u)) >> 4) == 8u)
        skip = r_u8(owner + 55u) == 0u;
    transfer.skip_prepare = skip;
    if (!skip)
        draft_indirect_call(r_u32(0x80034740u), owner);
    callback_mode = transfer.skip_prepare;
    callback = r_u32(0x8003473Cu);
    output = draft_indirect_call(callback, owner, callback_mode);
    output = pad_send_byte(owner, output & 255u);
    if (output != 90u && output && (sint32)output >= 0)
        return 0xFFFFFFFCu;
    return output;
}

uint32 pad_read_payload(uint32 owner)
{
    uint32 mode, left, response, result, port, buffer, index;
    uint32 offset = 0xFFFFFF10u, peer, peer_offset, pending, count, record = 0u;
    sint32 child = -1;
    if (transfer.skip_prepare)
        draft_indirect_call(r_u32(0x80034740u), owner);
    mode = transfer.skip_prepare;
    if (mode)
    {
        for (;;)
        {
            left = transfer.remaining - 1u;
            transfer.remaining = left;
            if ((sint32)left <= 0)
                break;
            if (child >= 0)
            {
                buffer = r_u32(owner + 12u);
                draft_indirect_call(r_u32(0x80034740u), buffer + offset);
            }
            response = draft_indirect_call(r_u32(0x8003473Cu), owner, 1u) & 255u;
            result = pad_send_byte(owner, response);
            if ((sint32)result < 0)
                return result;
            if (!pad_wait_ack(0u))
                return 0xFFFFFFFDu;
            ++child;
            offset += 240u;
            if (child >= 4)
                break;
        }
    }
    peer = r_u32(0x80034774u) == 0u;
    left = transfer.remaining;
    if ((sint32)left >= 2)
    {
        pending = 0x8003478Cu + 4u * peer;
        peer_offset = 240u * peer;
        for (;;)
        {
            count = r_u32(pending);
            if ((sint32)count < 0)
                break;
            if ((sint32)count > 0)
            {
                buffer = r_u32(r_u32(0x80034768u) + peer_offset + 12u);
                record = buffer + 240u * count - 240u;
                draft_indirect_call(r_u32(0x80034754u), record);
            }
            count = r_u32(pending);
            if (count == 3u)
            {
                draft_indirect_call(r_u32(0x80034754u), record - 240u);
                w_u32(pending, 1u);
            }
            else if (count == 4u)
                w_u32(pending, 3u);
            else if ((sint32)count >= 0 && (sint32)count < 2)
            {
                record = r_u32(0x80034768u) + peer_offset;
                draft_indirect_call(r_u32(0x80034754u), record);
                draft_indirect_call(r_u32(0x80034758u), record);
                w_u32(pending, 0xFFFFFFFFu);
            }
            response = draft_indirect_call(r_u32(0x8003473Cu), owner, mode) & 255u;
            result = pad_exchange_byte(owner, response);
            if ((sint32)result < 0)
                return result;
            if (!pad_wait_ack(0u))
                return 0xFFFFFFFDu;
            left = transfer.remaining - 1u;
            transfer.remaining = left;
            if ((sint32)left < 2)
                break;
        }
    }
    left = transfer.remaining - 1u;
    transfer.remaining = left;
    while ((sint32)left > 0)
    {
        response = draft_indirect_call(r_u32(0x8003473Cu), owner, mode) & 255u;
        result = pad_exchange_byte(owner, response);
        if ((sint32)result < 0)
            return result;
        port = PAD_SERIAL_BASE;
        if (r_u16(port + 14u) != 34u && !pad_wait_ack(port))
            return 0xFFFFFFFDu;
        left = transfer.remaining - 1u;
        transfer.remaining = left;
    }
    port = PAD_SERIAL_BASE;
    while (!(r_u16(port + 4u) & 2u))
    {
    }
    index = r_u8(owner + 68u);
    w_u8(owner + 68u, index + 1u);
    port = PAD_SERIAL_BASE;
    buffer = r_u32(owner + 60u);
    response = r_u8(port);
    w_u8(buffer + index, response);
    draft_indirect_call(r_u32(0x80034734u), 0u);
    return 0u;
}

#include "lan.h"
#include "online.h"
#if USE_NET && defined(AP_WIN)
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
    #include "net.h"
    #include "actors.h"
    #include "game_main.h"
    #include "shell_session.h"
    #include "hud.h"
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>

enum
{
    LAN_PORT = 37874,
    LAN_TAG = 0x4D4F4801
};

static NET_PEER *peer;
static NET_LAN *bootstrap;
static XportQuitHandoff previous_quit;
static uint32 local_slot, sequence, cooperative;

uint32 lan_slot(void)
{
    return online_playing() ? online_slot() : local_slot;
}

sint32 lan_coop(void)
{
    return online_coop() || (peer && cooperative);
}

static XportDesktopInput inputs[4];
static uint8 payload[NET_LAN_MESSAGE_LIMIT];

sint32 lan_active(void)
{
    return online_playing() || peer != NULL;
}

void lan_close(void)
{
    xport_set_quit_handoff(previous_quit);
    if (bootstrap)
        net_lan_close(bootstrap);
    bootstrap = NULL;
    if (peer)
        net_destroy(peer);
    peer = NULL;
}

static void lan_quit(void)
{
    lan_close();
    if (previous_quit)
        previous_quit();
}

static void status_title(const char *title)
{
    static const uint32 background[4] = {0x162219, 0x162219, 0x162219, 0x162219};
    xport_present(background, 2, 2, 0, 0, 2, 2, title);
}

static sint32 connect_peer(NET_LAN *lan, uint32 address)
{
    uint32 link = 0;
    uint64 start = xport_frame(), query = start;
    if (!local_slot && net_lan_publish(lan, "MOH1", 4) != NET_OK)
        return 0;
    while (xport_frame() - start < 120 * FIELD_RATE && !xport_isquit())
    {
        psx_native_poll_events();
        if (local_slot && !link && xport_frame() >= query)
        {
            net_lan_query(lan, address);
            query = xport_frame() + FIELD_RATE;
        }
        NET_LAN_EVENT event;
        sint32 result = net_lan_poll(lan, &event, payload, sizeof(payload));
        if (result < 0)
            return 0;
        if (result == NET_OK)
        {
            if (event.kind == NET_LAN_ROOM && local_slot && !link && event.size == 4 && !memcmp(payload, "MOH1", 4) && (!address || address == event.address.ip))
            {
                result = net_lan_connect(lan, event.address);
                if (result > 0)
                    link = result;
            }
            else if (event.kind == NET_LAN_CONNECTED)
            {
                if (link && link != event.connection)
                    net_lan_disconnect(lan, event.connection);
                else
                {
                    link = event.connection;
                    if (!local_slot && net_connect(peer) != NET_OK)
                        return 0;
                }
            }
            else if (link && event.connection == link && event.kind == NET_LAN_MESSAGE)
            {
                if (net_signal(peer, local_slot ? NET_OFFER : NET_ANSWER, payload, event.size) != NET_OK)
                    return 0;
            }
        }
        NET_EVENT rtc;
        result = net_poll(peer, &rtc, payload, sizeof(payload));
        if (result < 0)
            return 0;
        if (result == NET_OK)
        {
            if (rtc.kind == NET_EVENT_STATE && rtc.state == NET_CONNECTED)
                return 1;
            if (rtc.kind == NET_EVENT_ERROR || (rtc.kind == NET_EVENT_STATE && rtc.state >= NET_DISCONNECTED))
                return 0;
            if (rtc.kind == NET_EVENT_SIGNAL && net_lan_send(lan, link, payload, rtc.size) != NET_OK)
                return 0;
        }
        xport_timer_wait_frame(xport_frame() + 1);
    }
    return 0;
}

static sint32 exchange(const void *out, void *in, uint32 size)
{
    uint64 start = xport_frame();
    if (net_send(peer, NET_RELIABLE, out, size) != NET_OK)
        return 0;
    while (!xport_isquit() && xport_frame() - start < (sequence <= 1 ? 60 : 8) * FIELD_RATE)
    {
        NET_EVENT event;
        sint32 result = net_poll(peer, &event, payload, sizeof(payload));
        if (result < 0)
            return 0;
        if (result == NET_OK)
        {
            if (event.kind == NET_EVENT_MESSAGE)
            {
                if (event.channel != NET_RELIABLE || event.size != size)
                    return 0;
                memcpy(in, payload, size);
                return 1;
            }
            if (event.kind == NET_EVENT_ERROR || (event.kind == NET_EVENT_STATE && event.state >= NET_DISCONNECTED))
                return 0;
        }
        psx_native_poll_events();
        Sleep(1);
    }
    return 0;
}

static uint32 option(const char *key, uint32 limit)
{
    const char *value = getenv(key);
    return value && value[0] >= '0' && (uint32)(value[0] - '0') < limit && !value[1] ? value[0] - '0' : 0;
}

sint32 lan_start(void)
{
    static sint32 attempted;
    const char *role = getenv("MOH_LAN");
    if (attempted || !role || !*role)
        return 0;
    attempted = 1;
    local_slot = strcmp(role, "host") != 0;
    uint32 address = 0;
    if (local_slot && strcmp(role, "join"))
    {
        unsigned a, b, c, d;
        char tail;
        if (sscanf(role, "%3u.%3u.%3u.%3u%c", &a, &b, &c, &d, &tail) != 4 || (a | b | c | d) > 255)
            return 0;
        address = a << 24 | b << 16 | c << 8 | d;
    }
    status_title(local_slot ? "Medal of Honor - Looking for LAN host" : "Medal of Honor - Waiting for LAN player");
    previous_quit = xport_set_quit_handoff(lan_quit);
    bootstrap = net_lan_open(LAN_TAG, LAN_PORT, !local_slot);
    peer = net_create(NULL);
    sint32 ok = bootstrap && peer && connect_peer(bootstrap, address);
    if (bootstrap)
        net_lan_close(bootstrap);
    bootstrap = NULL;
    uint32 hello[] = {LAN_TAG, local_slot, option("MOH_COOP", 2) ? 7 : option("MOH_MAP", 7), option("MOH_RULE", 8), (uint32)xport_timer_get()};
    uint32 remote[5];
    sequence = 0;
    if (!ok || !exchange(hello, remote, sizeof(hello)) || remote[0] != LAN_TAG || remote[1] != (local_slot ^ 1) || remote[2] > 7 || remote[3] >= 8)
    {
        lan_close();
        status_title("Medal of Honor - LAN connection failed");
        return 0;
    }
    uint32 *settings = local_slot ? remote : hello;
    cooperative = settings[2] == 7;
    multiplayer_settings.map = cooperative ? 0 : settings[2];
    multiplayer_settings.game_type = settings[3];
    random_seed(settings[4]);
    memset(inputs, 0, sizeof(inputs));
    for (uint32 i = 0; i < 2; ++i)
    {
        memset(inputs[i].axes, 128, sizeof(inputs[i].axes));
    }
    status_title(local_slot ? "Medal of Honor - LAN P2" : "Medal of Honor - LAN P1");
    return 1;
}

const XportDesktopInput *lan_input(uint32 slot)
{
    return &inputs[slot];
}

typedef struct
{
    uint32 tick, buttons, keys, state[2][5];
    sint32 dx, dy, wheel;
    uint8 axes[4];
} LAN_COMMAND;

sint32 lan_step(void)
{
    if (online_playing())
        return online_step(inputs);
    static const uint8 keys[] = {1, 2, 13, 32, 'Q', 'C', 'E', 'R', 'G', 'W', 'A', 'S', 'D', '0', '1', '2', '3', '4', '5', '6', '7', '8', '9'};
    XportDesktopInput *local = &inputs[local_slot], *remote = &inputs[local_slot ^ 1];
    if (!xport_desktop_input(local))
    {
        memset(local, 0, sizeof(*local));
        memset(local->axes, 128, sizeof(local->axes));
    }
    local->buttons[1] = xport_input_read(0) & 0xFFFF;
    LAN_COMMAND out = {0}, in;
    out.tick = ++sequence;
    out.buttons = (local->buttons[0] & 65535) | local->buttons[1] << 16;
    out.dx = local->dx;
    out.dy = local->dy;
    out.wheel = local->wheel;
    memcpy(out.axes, local->axes[0], 4);
    for (uint32 i = 0; i < sizeof(keys); ++i)
    {
        if (local->keys[keys[i]])
            out.keys |= 1u << i;
    }
    for (uint32 i = 0; i < 2; ++i)
    {
        const ACTOR_SLOT *actor = registered_actor_slot(actors.players[i]);
        for (uint32 j = 0; j < 3; ++j)
        {
            out.state[i][j] = actor->motion.pos.axis[j];
        }
        out.state[i][3] = actor->health;
        out.state[i][4] = actor->player.score;
    }
    if (!exchange(&out, &in, sizeof(out)))
    {
        printf("LAN disconnected at step %u\n", sequence);
        fflush(stdout);
        return 0;
    }
    if (in.tick != sequence || in.wheel < -32767 || in.wheel > 32767 || memcmp(out.state, in.state, sizeof(in.state)))
    {
        xport_set_exit_code(1);
        printf("LAN stopped at step %u\n", sequence);
        fflush(stdout);
        return 0;
    }
    if (sequence % 30 == 1 && getenv("MOH_LAN_TRACE"))
    {
        printf("LAN P%u tick %u pause %u inputs %x %x pos %x %x %x / %x %x %x\n", local_slot + 1, sequence, level_pause.active, out.buttons, in.buttons, out.state[0][0], out.state[0][1], out.state[0][2], out.state[1][0], out.state[1][1], out.state[1][2]);
        fflush(stdout);
    }
    remote->buttons[0] = in.buttons & 65535;
    remote->buttons[1] = in.buttons >> 16;
    remote->dx = in.dx;
    remote->dy = in.dy;
    remote->wheel = in.wheel;
    memcpy(remote->axes[0], in.axes, 4);
    for (uint32 i = 0; i < sizeof(keys); ++i)
    {
        remote->keys[keys[i]] = (in.keys >> i) & 1;
    }
    return 1;
}
#elif USE_NET
static XportDesktopInput inputs[4];

sint32 lan_active(void)
{
    return online_playing();
}

sint32 lan_coop(void)
{
    return online_coop();
}

uint32 lan_slot(void)
{
    return online_slot();
}

sint32 lan_start(void)
{
    return 0;
}

void lan_close(void)
{
    online_close();
}

const XportDesktopInput *lan_input(uint32 slot)
{
    return &inputs[slot];
}

sint32 lan_step(void)
{
    return online_step(inputs);
}
#endif

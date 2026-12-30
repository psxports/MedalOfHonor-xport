#include "controls.h"
#include "lan.h"
#include "actors.h"
#include "hud.h"
#include <string.h>
#include <math.h>

const uint8 level_axis_response[128] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 10, 10, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 52, 54, 56, 58, 60, 62, 64, 66, 68, 70, 72, 74, 76, 78, 80, 82, 84, 86, 88, 90, 94, 98, 102, 106, 110, 114, 118, 122, 126, 130, 134, 138, 142, 146, 150, 160, 170, 180, 190, 200, 210, 220, 230, 240, 250, 255, 255,
};
LEVEL_INPUT level_input;

void reset_pad_bindings(void)
{
    FUNCTION_MARKER(0x80025A6C, "SLUS_009.74");
    psx_pad_bind_owner_packets(0, 0, 0, 0, 0, 0);
    psx_pad_bind_main_mode_commands(0, 0);
    PadInitDirect(0, 0);
    PadSetAct(0, 0, 0);
    PadSetAct(0x10, 0, 0);
}

uint32 control_mag(uint32 value)
{
    FUNCTION_MARKER(0x8001573C, "SLUS_009.74");
    return (sint32)value < 0 ? 0 - value : value;
}

typedef struct
{
    uint32 held, edge, axis[4];
    uint32 grenade, previous, owner, aim, digits, requested;
    sint32 wheel;
    uint32 stick_look;
} MODERN_PAD;

static MODERN_PAD modern[4];
uint32 modern_active;
static uint32 classic;

#if defined(AP_WIN) || defined(AP_WEB)
static sint32 controls_key(uint32 key)
{
    if (key != 2 || lan_active())
        return 0;
    classic ^= 1;
    modern_reset();
    return 1;
}
#endif

uint32 classic_controls(void)
{
#if defined(AP_WIN) || defined(AP_WEB)
    return classic;
#else
    return 1;
#endif
}

void modern_capture(uint32 playing)
{
#if defined(AP_WIN) || defined(AP_WEB)
    xport_set_function_key_handler(controls_key);
    xport_pointer_mode(playing && !classic);
#endif
}

void modern_reset(void)
{
    modern_capture(0);
    memset(modern, 0, sizeof(modern));
    modern_active = 0;
}

#if defined(AP_WIN) || defined(AP_WEB)
static sint32 stick_axis(uint8 raw, sint32 limit)
{
    sint32 value = (sint32)raw - 128;
    if (value >= -24 && value <= 24)
        return 0;
    return (value + (value < 0 ? 24 : -24)) * (limit / 104);
}

static sint32 mouse_axis(sint32 delta)
{
    return (delta < -1024 ? -1024 : delta > 1024 ? 1024 : delta) * 65536;
}
#endif

uint32 modern_pause_move;

#if defined(AP_WIN) || defined(AP_WEB)
uint32 modern_pointer(const XportDesktopInput *input, sint32 *out_x, sint32 *out_y)
{
    sint32 w = input->width, h = input->height;
    if (3 * w > 4 * h)
        w = 4 * h / 3;
    else
        h = 3 * w / 4;
    sint32 x = input->x - (input->width - w) / 2, y = input->y - (input->height - h) / 2;
    if (!w || !h || x < 0 || y < 0 || x >= w || y >= h)
        return 0;
    x = x * 512 / w;
    y = y * 240 / h;
    *out_x = x;
    *out_y = y;
    return 1;
}

static void pause_pointer(const XportDesktopInput *input)
{
    static sint32 last_x = -1, last_y = -1;
    static uint32 down;
    sint32 x, y;
    uint32 buttons = input->keys[1] | (input->keys[2] << 1);
    uint32 click = buttons & ~down;
    down = buttons;
    uint32 confirm = level_pause.confirming;
    if (!input->width || !input->height || (confirm && !level_pause.confirmation_drawn))
        return;
    uint32 *selection = confirm ? &level_pause.cancel_sel : &level_pause.resume_sel;
    if (click & 2)
    {
        *selection = 1;
        level_pause.accept_pending = 1;
        return;
    }
    if (click)
        level_pause.accept_pending = 1;
    if (!modern_pointer(input, &x, &y) || (x == last_x && y == last_y && !click))
        return;
    last_x = x;
    last_y = y;
    sint32 row = confirm ? 136 : 208;
    if (y < row - 4 || y >= row + 12)
        return;
    uint32 left = confirm ? x >= 172 && x < 208 : x >= 94 && x < 202;
    uint32 right = confirm ? x >= 304 && x < 352 : x >= 382 && x < 442;
    if (!left && !right)
        return;
    if (click)
        *selection = left;
    else
        modern_pause_move = *selection != left;
}
#endif

void modern_sample(uint32 paused)
{
#if defined(AP_WIN) || defined(AP_WEB)
    XportDesktopInput input;
    uint32 available = lan_active() || xport_desktop_input(&input);
    modern_active = available && !classic && !paused;
    modern_pause_move = 0;
    if (available && paused && !lan_active())
        pause_pointer(&input);
    for (uint32 i = 0; i < online_capacity(); ++i)
    {
        MODERN_PAD *pad = &modern[i];
        if (!modern_active)
        {
            pad->held = pad->edge = pad->digits = pad->requested = 0;
            pad->wheel = 0;
            continue;
        }
    #if USE_NET
        if (lan_active())
            input = *lan_input(i);
    #endif
        uint32 device = lan_active() ? 0 : i;
        const uint8 *keys = input.keys;
        if (!device)
        {
            uint32 digits = 0;
            for (uint32 j = 0; j < 10; ++j)
            {
                uint32 bit = 1u << j;
                if (!keys['0' + (j + 1) % 10])
                    continue;
                digits |= bit;
                if (!(pad->digits & bit))
                    pad->requested = j + 1;
            }
            pad->digits = digits;
            pad->wheel += input.wheel;
        }
        const uint8 *axes = input.axes[device];
        uint32 buttons = input.buttons[device];
        uint32 mask[] = {PADR2, PADRdown, PADRup, PADRright, 0, PADL1, PADstart, 0, PADL2, PADRleft, PADR1};
        const uint8 keyboard[] = {1, 32, 'Q', 'C', 0, 'E', 13, 0, 2, 'R', 'G'};
        uint32 held = 0;
        for (uint32 j = 0; j < 11; ++j)
        {
            if ((buttons & mask[j]) || (!device && keys[keyboard[j]]))
                held |= 1u << j;
        }
        pad->edge = held & ~pad->held;
        pad->held = held;
        pad->axis[0] = stick_axis(axes[3], LEVEL_MOVEMENT_GAIN);
        pad->axis[1] = stick_axis(axes[2], LEVEL_MOVEMENT_GAIN);
        pad->axis[2] = stick_axis(axes[1], 0x600000);
        pad->axis[3] = stick_axis(axes[0], 0x480000);
        if (!device)
        {
            if (input.dx || input.dy || keys[2])
                pad->stick_look = 0;
            else if (pad->axis[2] || pad->axis[3])
                pad->stick_look = 1;
            if (keys['S'] || keys['W'])
                pad->axis[0] = (keys['S'] - keys['W']) * LEVEL_MOVEMENT_GAIN;
            if (keys['D'] || keys['A'])
                pad->axis[1] = (keys['D'] - keys['A']) * LEVEL_MOVEMENT_GAIN;
            pad->axis[2] += mouse_axis(input.dy) * 2;
            pad->axis[3] += mouse_axis(input.dx);
        }
    }
#endif
}

uint32 modern_axis(uint32 port, uint32 axis)
{
    sint32 value = (sint32)modern[port].axis[axis];
    if (axis < 2)
    {
        const LEVEL_DIGITAL_AXIS *binding = &level_input.ports[port].digital[axis];
        if (binding->base_gain)
            value = (sint32)((sint64)value * binding->gain / binding->base_gain);
    }
    if (modern_action(port, 8, 0))
        value /= 2;
    return (uint32)value;
}

uint32 modern_action(uint32 port, uint32 action, uint32 edge)
{
    if (action == 2 && modern[port].grenade)
        return 0;
    return ((edge ? modern[port].edge : modern[port].held) >> action) & 1;
}

static uint32 weapon_available(PLAYER_INVENTORY *inventory, uint32 slot)
{
    if (slot >= (uint32)level_loadout.count || slot >= sizeof(inventory->reserve) / sizeof(inventory->reserve[0]) || inventory->reserve[slot] == 0xffff)
        return 0;
    uint32 kind = equipped_weapon_kind(slot);
    return (kind != 3 && kind != 10) || inventory->reserve[slot] || *weapon_magazine(inventory, slot);
}

static uint32 weapon_request(MODERN_PAD *pad, PLAYER_INVENTORY *inventory, uint32 slot)
{
    uint32 count = level_loadout.count;
    uint32 requested = pad->requested;
    sint32 wheel = pad->wheel;
    pad->requested = 0;
    pad->wheel = 0;
    if (requested)
        return weapon_available(inventory, requested - 1) ? requested - 1 : slot;
    if (!wheel || count < 2 || count > sizeof(inventory->reserve) / sizeof(inventory->reserve[0]))
        return slot;
    uint32 available = 0;
    for (uint32 i = 0; i < count; ++i)
        available += weapon_available(inventory, i);
    if (!available)
        return slot;
    uint32 steps = (wheel < 0 ? 0u - (uint32)wheel : (uint32)wheel) % available;
    while (steps)
    {
        slot = (slot + (wheel < 0 ? 1 : count - 1)) % count;
        if (weapon_available(inventory, slot))
            --steps;
    }
    return slot;
}

void modern_weapon(uint32 port, uint32 owner, void (*equip)(uint32), uint32 (*reload)(uint32))
{
    if (!modern_active)
        return;
    MODERN_PAD *pad = &modern[port];
    ACTOR_SLOT *actor = registered_actor_slot(owner);
    PLAYER_INVENTORY *inventory = &actor->inventory;
    uint32 slot = inventory->selection.active.slot;
    if (pad->owner != owner)
    {
        pad->owner = owner;
        pad->aim = 0;
        pad->grenade = 0;
    }
    uint32 active = inventory->selection.active.kind;
    if (modern_action(port, 8, 0) && !actor->player.switching_weapon && !pad->grenade && active != 3 && active != 5 && active != 10)
    {
        if (pad->aim < 4)
            ++pad->aim;
    }
    else if (pad->aim)
        --pad->aim;
    if (pad->grenade == 1)
    {
        if (modern_action(port, 10, 0))
            pad->held |= 1;
        else
            pad->held &= ~1u;
        return;
    }
    if (actor->player.switching_weapon || actor->player.throw_ticks)
        return;
    if (pad->grenade == 2)
    {
        if (pad->previous != slot && pad->previous < level_loadout.count && inventory->reserve[pad->previous] != 0xffff)
        {
            inventory->selection.active.slot = (uint8)pad->previous;
            equip(owner);
        }
        pad->grenade = 0;
        return;
    }
    uint32 requested = weapon_request(pad, inventory, slot);
    if (requested != slot)
    {
        pad->aim = 0;
        inventory->selection.active.slot = (uint8)requested;
        equip(owner);
        return;
    }
    if (modern_action(port, 9, 1) && !(level_weapons[inventory->selection.active.kind].flags & 1))
        reload(owner);
    if (!modern_action(port, 10, 1) || pad->grenade)
        return;
    for (sint32 i = 0; i < (sint32)level_loadout.count; ++i)
    {
        uint32 kind = equipped_weapon_kind(i);
        if ((kind == 3 || kind == 10) && inventory->reserve[i] != 0xffff && (*weapon_magazine(inventory, i) || inventory->reserve[i]))
        {
            pad->previous = slot;
            pad->grenade = 1;
            pad->aim = 0;
            pad->held |= 1;
            actor->player.charge_ticks = 0;
            actor->player.trigger_held = 0;
            if (slot != (uint32)i)
            {
                inventory->selection.active.slot = (uint8)i;
                equip(owner);
            }
            if (!*weapon_magazine(inventory, i))
                reload(owner);
            break;
        }
    }
}

uint32 modern_throw(uint32 owner, uint32 trigger)
{
    MODERN_PAD *pad = &modern[registered_actor_slot(owner)->player.port];
    if (!modern_active || pad->owner != owner || pad->grenade != 1)
        return trigger;
    ACTOR_SLOT *actor = registered_actor_slot(owner);
    if (pad->held & (1u << 10))
        return 0;
    actor->player.trigger_held = 0;
    pad->grenade = 2;
    return 1;
}

uint32 modern_aim(uint32 owner)
{
    for (uint32 i = 0; i < online_capacity(); ++i)
    {
        if (modern[i].owner == owner)
            return modern[i].aim;
    }
    return 0;
}

void look_basis(float yaw, float pitch, MATRIXF *basis)
{
    float sy = sinf(yaw), cy = cosf(yaw), sp = sinf(pitch), cp = cosf(pitch);
    *basis = (MATRIXF){
        {{cy, 0, -sy}, {sp * sy, cp, sp * cy}, {cp * sy, -sp, cp * cy}}
    };
}

uint32 mounted_view(uint32 owner, MATRIXF *basis)
{
    if (!owner)
        return 0;
    const ACTOR_SLOT *player = registered_actor_slot(owner);
    if (player->kind != 1 || !(player->player.flags & 0x4000))
        return 0;
    uint32 mount = resolve_actor_handle(player->player.recovery_handle);
    if (!mount || registered_actor_slot(mount)->kind != 0x1772)
        return 0;
    const ACTOR_SLOT *gun = registered_actor_slot(mount);
    look_basis((gun->motion.rot.wrap.y & 0xFFFFFFF) * (RAD12 / 65536.0f), (sint32)gun->motion.rot.wrap.x * (RAD12 / 65536.0f), basis);
    /* keep the original eye spacing in the gun's frame */
    for (uint32 i = 0; i < 3; ++i)
        basis->t[i] = (sint32)gun->motion.pos.axis[i] / 65536.0f - MOUNT_EYE_BACK * basis->m[2][i] - MOUNT_EYE_HEIGHT * basis->m[1][i];
    return mount;
}

uint32 modern_look(uint32 owner, uint32 preview, MATRIXF *basis)
{
#if defined(AP_WIN) || defined(AP_WEB)
    if (!owner || (modern[0].owner != owner && modern[1].owner != owner && modern[2].owner != owner && modern[3].owner != owner) || (registered_actor_slot(owner)->player.flags & 0x4000))
        return 0;
    uint32 port = registered_actor_slot(owner)->player.port;
    if (preview && (port != lan_slot() || online_paused()))
        return 0;
    const PLAYER_SIGHT *sight = &registered_actor_slot(owner)->player.sight;
    sint32 dx = 0, dy = 0, aim = 0;
    if (preview && !level_pause.active)
        xport_mouse_pending(&dx, &dy, &aim);
    /* keep interpolation for stick turns until the mouse moves */
    if (preview && modern[port].stick_look && !dx && !dy && !aim)
        return 0;
    float gain = (aim || modern_action(port, 8, 0)) ? 0.5f : 1.0f;
    float yaw = ((float)(sight->yaw & 0xFFFFFFF) / 65536.0f + gain * mouse_axis(dx) / 65536.0f) * RAD12;
    float pitch = ((sint32)sight->pitch - gain * mouse_axis(dy)) / 65536.0f;
    pitch = fmaxf(-682.0f, fminf(682.0f, pitch)) * RAD12;
    look_basis(yaw, pitch, basis);
    return 1;
#else
    return 0;
#endif
}

void modern_camera(uint32 owner, MATRIX *matrix)
{
    MATRIXF basis;
    if (!mounted_view(owner, &basis) && !modern_look(owner, 0, &basis))
        return;
    /* retain the original camera units for collision and projected packets */
    for (uint32 i = 0; i < 3; ++i)
        for (uint32 j = 0; j < 3; ++j)
            matrix->m[i][j] = (sint16)roundf(basis.m[i][j] * (i == 1 ? 5120.0f : 8192.0f));
}

void modern_viewmodel(uint32 owner, MATRIX *matrix)
{
    sint32 aim = (sint32)modern_aim(owner);
    if (!modern_active && !aim && modern[0].owner != owner && modern[1].owner != owner && modern[2].owner != owner && modern[3].owner != owner)
        return;
    /* keep the animated hands in view space, independent of camera tracking lag */
    float angle = 0.0105f * aim;
    float c = cosf(angle), sn = sinf(angle);
    *matrix = (MATRIX){0};
    /* pivot the barrel about the front sight to line up the rear notch */
    float yaw = -0.00225f * aim, sy = sinf(yaw), cy = cosf(yaw);
    float roll = -0.010875f * aim, sr = sinf(roll), cr = cosf(roll);
    matrix->m[0][0] = (sint16)(24576 * cy * cr);
    matrix->m[0][1] = (sint16)(-24576 * cy * sr);
    matrix->m[0][2] = (sint16)(24576 * sy);
    matrix->m[1][0] = (sint16)(15360 * (c * sr + sn * sy * cr));
    matrix->m[1][1] = (sint16)(15360 * (c * cr - sn * sy * sr));
    matrix->m[1][2] = (sint16)(-15360 * sn * cy);
    matrix->m[2][0] = (sint16)(8192 * (sn * sr - c * sy * cr));
    matrix->m[2][1] = (sint16)(8192 * (sn * cr + c * sy * sr));
    matrix->m[2][2] = (sint16)(8192 * c * cy);
    matrix->t[0] = -aim * 120;
    matrix->t[1] = -aim * 53;
    matrix->t[2] = -aim * 16;
}

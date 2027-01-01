#include "online.h"
#if USE_NET
    #if defined(AP_WIN)
        #define WIN32_LEAN_AND_MEAN
        #include <windows.h>
    #else
        #include <emscripten.h>
    #endif
    #include "actors.h"
    #include "hud.h"
    #include "level_actors.h"
    #include "level2p_actors.h"
    #include "level_weapons.h"
    #include "level2p_weapons.h"
    #include "callbacks.h"
    #include "game_main.h"
    #include "level2p_match.h"
    #include "shell_session.h"
    #include "shell_progress.h"
    #include "render.h"
    #include <stddef.h>
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>

NET_SESSION *online, *directory_session, *nearby_session;
char online_status[96];

enum
{
    WINDOW = 64,
    CAMPAIGN = 7,
    NPC_BYTES = (sizeof(level_scene.descs) / sizeof(level_scene.descs[0]) + 7) / 8,
    NETWORK_STEPS = FIELD_RATE / FIELDS_PER_STEP / 10,
    VERIFY_TICKS = 10,
    PROTOCOL = 0x4D4F4807
};

typedef struct
{
    uint32 axes;
    uint16 buttons, raw;
} COMMAND;

typedef struct
{
    uint32 pos[3], velocity[3], rotation[3], health, score, pitch, yaw;
    PLAYER_INVENTORY inventory;
} PLAYER_CHECKPOINT;

typedef struct
{
    uint32 descriptor, identity, kind, pos[3], rot[3], velocity[3], health;
} NPC_POSE;

typedef struct
{
    uint32 protocol, tick, match, seed, clock, mask, full;
    uint32 ack[4], tokens[4];
    PLAYER_CHECKPOINT players[4];
    // the campaign admits five live NPCs and may retain dying actors
    NPC_POSE npcs[8];
    uint8 hits[4][4], killed[NPC_BYTES], lives[4];
} STEP;

typedef struct
{
    uint32 kind, identity, descriptor, pos[3], rot[3], vel[3], health, script_flags;
    uint8 variables[4];
} WORLD_ACTOR;

typedef struct
{
    STEP step;
    WORLD_ACTOR objects[256];
    uint32 objectives[10], complete[10], text_id[10], count, primary;
    uint32 descriptors;
    uint8 removed[302], variables[302][4];
    MISSION_STATS stats;
} SNAPSHOT;

static struct
{
    uint32 match, slot, coop, serial, tick, epoch, loaded, paused, last, choice;
    uint32 tokens[8], seed, mask, maximum, inactive, radius[4];
    sint32 scores[4];
    char names[4][17];
    uint32 joining, ack[4], previous, predicted, authority;
    NET_SESSION_INPUT wire;
    uint32 movement, wire_movement, changes[WINDOW];
    NET_SESSION_FRAME history[WINDOW];
    PLAYER_CHECKPOINT before[WINDOW];
    uint8 hits[4][4], killed[NPC_BYTES], lives[4];
    uint32 published, cursor, priority, corrected, accepted, predicted_once, retained;
    STEP candidate;
    SNAPSHOT snapshot;
} game;

// keep entity boundaries independent of local actor allocation order
static uint32 state_record(const uint8 *data, uint32 size, uint32 offset, uint32 ordinal, uint32 *key)
{
    (void)data;
    if (offset >= size || (size != sizeof(STEP) && size != sizeof(SNAPSHOT)))
        return 0;
    *key = ordinal;
    if (offset < offsetof(STEP, players))
        return offsetof(STEP, players) - offset;
    if (offset < offsetof(STEP, npcs))
        return sizeof(PLAYER_CHECKPOINT);
    if (offset < offsetof(STEP, hits))
        return sizeof(NPC_POSE);
    if (offset < sizeof(STEP))
        return sizeof(STEP) - offset;
    if (offset < offsetof(SNAPSHOT, objectives))
        return sizeof(WORLD_ACTOR);
    return size - offset;
}

uint32 online_capacity(void)
{
    return online_playing() ? game.maximum : 2;
}

uint32 online_present(uint32 slot)
{
    return !online_playing() || (slot < game.maximum && (game.mask & (1u << slot)));
}

sint32 online_playing(void)
{
    return online && game.match;
}

uint32 online_slot(void)
{
    return game.slot;
}

sint32 online_coop(void)
{
    return online_playing() && game.coop;
}

const char *online_name(uint32 slot)
{
    static char display[4][17];
    if (slot >= 4)
        return "";
    uint32 i = 0;
    for (; i < 16 && game.names[slot][i]; i++)
    {
        uint8 c = (uint8)game.names[slot][i];
        if (c >= 'a' && c <= 'z')
            c -= 32;
        display[slot][i] = c >= 32 && c <= 92 ? c : '?';
    }
    display[slot][i] = 0;
    return display[slot];
}

sint32 online_paused(void)
{
    return online_playing() && game.paused;
}

void online_poll(void)
{
    if (online)
        net_session_poll(online);
}

static struct
{
    uint32 active;
    PLAYER_PROGRESS progress;
    MISSION missions[8];
    MISSION_PROGRESS campaign[10];
    MISSION_STATS stats;
    MISSION_RESULT result;
    LEVEL_SELECTION selection;
    GAME_SETTINGS settings;
    SHELL_SESSION shell;
    MULTIPLAYER_SETTINGS multiplayer;
} saved;

static void save_profile(void)
{
    if (saved.active)
        return;
    saved.active = 1;
    saved.progress = player_progress;
    memcpy(saved.missions, missions, sizeof(missions));
    memcpy(saved.campaign, campaign, sizeof(campaign));
    saved.stats = mission_stats;
    saved.result = mission_result;
    saved.selection = level_selection;
    saved.settings = game_settings;
    saved.shell = shell_session;
    saved.multiplayer = multiplayer_settings;
    progress_new_campaign();
    for (uint32 i = 0; i < 2; ++i)
    {
        game_settings.controls[i].auto_aim = 1;
        game_settings.controls[i].layout = 1;
        game_settings.controls[i].invert_y = 0;
        game_settings.controls[i].auto_center = 0;
        game_settings.controls[i].zoom = 0;
    }
}

static XportCleanup previous_quit;

static void quit_online(void)
{
    #if defined(AP_WIN)
    // flush the leave request before closing the directory or the LAN links
    if (online && net_session_view(online)->admitted && net_session_leave(online) == NET_OK)
    {
        DWORD start = GetTickCount();
        do
        {
            net_session_poll(online);
            if (!net_session_view(online)->admitted)
                break;
            Sleep(1);
        } while (GetTickCount() - start < 1200);
    }
    #endif
    online_close();
    if (previous_quit)
        previous_quit();
}

void online_watch_quit(void)
{
    #if defined(AP_WIN)
    previous_quit = xport_set_quit_handoff(quit_online);
    #else
    previous_quit = xport_get_cleanup();
    xport_set_cleanup(quit_online);
    #endif
}

void online_close(void)
{
    if (online)
    {
    #if defined(AP_WIN)
        xport_set_quit_handoff(previous_quit);
    #else
        xport_set_cleanup(previous_quit);
    #endif
        if (directory_session)
            net_session_close(directory_session);
        if (nearby_session)
            net_session_close(nearby_session);
        online = directory_session = nearby_session = NULL;
    }
    if (saved.active)
    {
        player_progress = saved.progress;
        memcpy(missions, saved.missions, sizeof(missions));
        memcpy(campaign, saved.campaign, sizeof(campaign));
        mission_stats = saved.stats;
        mission_result = saved.result;
        level_selection = saved.selection;
        game_settings = saved.settings;
        shell_session = saved.shell;
        multiplayer_settings = saved.multiplayer;
        saved.active = 0;
    }
    memset(&game, 0, sizeof(game));
}

static const NET_SESSION_PLAYER *self(const NET_SESSION_VIEW *v)
{
    for (uint32 i = 0; i < v->player_count; i++)
    {
        if (v->players[i].token == v->token)
            return v->players + i;
    }
    return NULL;
}

sint32 online_begin(void)
{
    const NET_SESSION_VIEW *v = net_session_view(online);
    const NET_SESSION_SETTINGS *r = &v->room.settings;
    const NET_SESSION_PLAYER *local = self(v);
    if (!v->match || !v->seed || !local || (local->slot >= r->maximum && local->slot != NET_SESSION_CAPACITY) || !local->ready || (r->maximum < 2 || r->maximum > 4) || r->stage >= 31 || r->score_limit >= 8 || r->minutes >= 5)
        return 0;
    memset(&game, 0, sizeof(game));
    save_profile();
    online_status[0] = 0;
    net_session_events(online, state_record);
    game.match = v->match;
    game.seed = v->seed;
    game.epoch = v->room.directory.epoch;
    game.slot = local->slot;
    game.maximum = r->maximum;
    game.joining = local->slot == NET_SESSION_CAPACITY;
    for (uint32 i = 0; i < v->player_count; ++i)
    {
        if (v->players[i].slot < game.maximum)
            game.mask |= 1u << v->players[i].slot;
    }
    if (game.joining)
    {
        game.slot = 0;
        while (game.slot < game.maximum && (game.mask & (1u << game.slot)))
        {
            ++game.slot;
        }
        if (game.slot >= game.maximum)
        {
            game.match = 0;
            return 0;
        }
    }
    game.coop = r->stage >= CAMPAIGN;
    mission_result = (MISSION_RESULT){0};
    for (uint32 i = 0; i < v->player_count; i++)
    {
        const NET_SESSION_PLAYER *p = v->players + i;
        if (p->slot >= game.maximum || p->choice >= 29)
            continue;
        game.tokens[p->slot] = p->token;
        snprintf(game.names[p->slot], 17, "%s", p->name);
        shell_session.uniform[p->slot] = p->choice;
    }
    if (game.coop)
    {
        uint32 stage = r->stage - CAMPAIGN, mission = 0;
        while (mission < 8 && stage >= missions[mission].stage_count)
        {
            stage -= missions[mission].stage_count;
            ++mission;
            if (mission == 6)
                ++mission;
        }
        if (mission >= 8)
        {
            game.match = 0;
            return 0;
        }
        player_progress.mission = mission;
        missions[mission].stage = stage;
        level_selection.lives = 5;
        level_selection.difficulty = 0;
    }
    else
    {
        multiplayer_settings.map = r->stage;
        multiplayer_settings.game_type = r->score_limit;
        multiplayer_settings.weapons = r->minutes;
    }
    player_progress.active_cheats = 0;
    player_progress.captain_dye = 0;
    shell_prepare_level(game.coop ? 1 : 2);
    random_seed(game.seed);
    online_loading(game.coop ? "LOADING CAMPAIGN" : "LOADING DEATHMATCH");
    return 1;
}

static uint8 mouse_byte(sint32 n)
{
    return (uint8)(128 + (n < -127 ? -127 : n > 127 ? 127 : n));
}

static NET_SESSION_INPUT sample(void)
{
    XportDesktopInput d = {0};
    uint32 raw = xport_input_read(0) & 65535;
    if (!xport_desktop_input(&d))
        memset(d.axes, 128, sizeof(d.axes));
    game.movement = 0;
    uint32 edge = raw & ~game.last;
    game.last = raw;
    if (edge & PADstart)
    {
        game.paused ^= 1;
        game.choice = 0;
    }
    if (game.paused)
    {
        if (edge & (PADLup | PADLdown))
            game.choice ^= 1;
        if (edge & PADRup)
            game.paused = 0;
        if (edge & PADRdown)
        {
            if (game.choice)
                game.paused = 2;
            else
                game.paused = 0;
        }
        return (NET_SESSION_INPUT){0, 0, 0x80808080, 2};
    }
    uint32 buttons = d.buttons[0] & 65535;
    const uint8 *k = d.keys;
    if (k[1])
        buttons |= PADR2;
    if (k[32])
        buttons |= PADRdown;
    if (k['Q'])
        buttons |= PADRup;
    if (k['C'])
        buttons |= PADRright;
    if (k['E'])
        buttons |= PADL1;
    if (k[2])
        buttons |= PADL2;
    if (k['R'])
        buttons |= PADRleft;
    if (k['G'])
        buttons |= PADR1;
    // keyboard movement is digital even though the game consumes it as stick axes
    game.movement = k['W'] | (k['S'] << 1) | (k['A'] << 2) | (k['D'] << 3);
    uint8 *axes = d.axes[0];
    if (raw & (PADLup | PADLdown))
        axes[3] = raw & PADLup ? 0 : 255;
    if (raw & (PADLleft | PADLright))
        axes[2] = raw & PADLleft ? 0 : 255;
    if (k['W'] || k['S'])
        axes[3] = k['W'] ? 0 : 255;
    if (k['A'] || k['D'])
        axes[2] = k['A'] ? 0 : 255;
    sint16 type = 2;
    if (d.dx || d.dy)
    {
        type = 3;
        axes[0] = mouse_byte(d.dx);
        axes[1] = mouse_byte(d.dy);
    }
    uint32 packed = axes[0] | (uint32)axes[1] << 8 | (uint32)axes[2] << 16 | (uint32)axes[3] << 24;
    uint32 aux = 0;
    for (uint32 i = 0; i < 10; i++)
    {
        if (k['0' + (i + 1) % 10])
            aux = i + 1;
    }
    if (d.wheel)
        aux = d.wheel > 0 ? 11 : 12;
    return (NET_SESSION_INPUT){(uint16)((buttons & ~(PADstart | 0xF000)) | (aux << 12)), (uint16)((raw & ~PADstart) | (type == 3 ? PADstart : 0)), packed, type};
}

static NET_SESSION_INPUT network_sample(NET_SESSION_INPUT local, uint32 serial)
{
    const NET_SESSION_INPUT *held = &game.wire;
    if (!(serial % NETWORK_STEPS) || held->type != local.type || held->buttons != local.buttons || held->raw_buttons != local.raw_buttons || game.wire_movement != game.movement)
        return local;

    // relative mouse motion is additive, only absolute stick samples can be replaced
    uint32 relative = local.type == 3 ? 0xFFFFu : 0;
    local.axes = (local.axes & relative) | (held->axes & ~relative);
    return local;
}

static void decode(XportDesktopInput *out, COMMAND command)
{
    memset(out, 0, sizeof(*out));
    uint32 aux = command.buttons >> 12;
    out->buttons[0] = command.buttons & 0xFFF;
    out->buttons[1] = command.raw & ~PADstart;
    if (aux && aux <= 10)
        out->keys['0' + aux % 10] = 1;
    if (aux == 11 || aux == 12)
        out->wheel = aux == 11 ? 1 : -1;
    for (uint32 i = 0; i < 4; i++)
    {
        out->axes[0][i] = (uint8)(command.axes >> (i * 8));
    }
    if (command.raw & PADstart)
    {
        out->dx = (sint32)out->axes[0][0] - 128;
        out->dy = (sint32)out->axes[0][1] - 128;
        out->axes[0][0] = out->axes[0][1] = 128;
    }
}

static void capture(PLAYER_CHECKPOINT *out, uint32 slot)
{
    const ACTOR_SLOT *a = registered_actor_slot(actors.players[slot]);
    memcpy(out->pos, a->motion.pos.axis, sizeof(out->pos));
    memcpy(out->rotation, a->motion.rot.axis, sizeof(out->rotation));
    memcpy(out->velocity, a->motion.vel.axis, sizeof(out->velocity));
    out->health = a->health;
    out->score = a->player.score;
    out->pitch = a->player.sight.pitch;
    out->yaw = a->player.sight.yaw;
    out->inventory = a->inventory;
    game.scores[slot] = a->player.score;
}

void online_hit(uint32 slot, uint32 direction)
{
    if (!online_coop() || !game.authority || slot >= game.maximum || direction >= 4)
        return;
    ++game.hits[slot][direction];
    if (slot == game.slot)
        level_panels.damage_ticks[direction] = 40;
}

void online_reset_npcs(void)
{
    memset(game.killed, 0, sizeof(game.killed));
}

void online_kill_npc(uint32 object)
{
    if (!online_coop() || !game.authority)
        return;
    const ACTOR_SLOT *a = registered_actor_slot(object);
    for (uint32 d = 0; d < level_scene.desc_count; ++d)
    {
        if (a->desc == level_scene.descs + d)
        {
            game.killed[d >> 3] |= 1u << (d & 7);
            break;
        }
    }
}

static uint32 killed(const STEP *step, uint32 d)
{
    return step->killed[d >> 3] & (1u << (d & 7));
}

static void feedback(const STEP *step)
{
    // counters survive dropped frames without replaying hits on entry
    for (uint32 i = 0; i < 4; ++i)
    {
        if (!game.joining && game.hits[game.slot][i] != step->hits[game.slot][i])
            level_panels.damage_ticks[i] = 40;
    }
    memcpy(game.hits, step->hits, sizeof(game.hits));
    memcpy(game.killed, step->killed, sizeof(game.killed));
}

static void capture_npcs(STEP *step)
{
    uint32 count = 0;
    for (const ACTOR_SLOT *a = actors.head; a && count < sizeof(step->npcs) / sizeof(step->npcs[0]); a = a->next)
    {
        if (!a->steering.allocation || !a->desc || a->pending_removal || (a->flags & 0x80000))
            continue;
        for (uint32 d = 0; d < level_scene.desc_count; ++d)
        {
            if (a->desc != level_scene.descs + d)
                continue;
            if (game.authority && a->health)
                game.killed[d >> 3] &= ~(1u << (d & 7));
            else if (game.authority && (a->flags & 0x20000000))
                game.killed[d >> 3] |= 1u << (d & 7);
            NPC_POSE *pose = step->npcs + count++;
            pose->descriptor = d + 1;
            pose->identity = a->desc->identity;
            pose->kind = a->kind;
            pose->health = a->health;
            memcpy(pose->pos, a->motion.pos.axis, sizeof(pose->pos));
            memcpy(pose->rot, a->motion.rot.axis, sizeof(pose->rot));
            memcpy(pose->velocity, a->motion.vel.axis, sizeof(pose->velocity));
            break;
        }
    }
    memcpy(step->lives, game.lives, sizeof(step->lives));
    memcpy(step->hits, game.hits, sizeof(step->hits));
    memcpy(step->killed, game.killed, sizeof(step->killed));
}

void online_sync_npc(uint32 object)
{
    if (!online_coop() || game.authority || !game.corrected)
        return;
    ACTOR_SLOT *a = registered_actor_slot(object);
    const STEP *step = &game.snapshot.step;
    for (uint32 i = 0; i < sizeof(step->npcs) / sizeof(step->npcs[0]); ++i)
    {
        const NPC_POSE *pose = step->npcs + i;
        if (!pose->descriptor)
            break;
        if (pose->descriptor > level_scene.desc_count || a->desc != level_scene.descs + (pose->descriptor - 1) || a->kind != pose->kind || a->desc->identity != pose->identity)
            continue;
        // correct the root before building the matrix shared by rendering and hit tests
        memcpy(a->motion.pos.axis, pose->pos, sizeof(pose->pos));
        memcpy(a->motion.rot.axis, pose->rot, sizeof(pose->rot));
        memcpy(a->motion.vel.axis, pose->velocity, sizeof(pose->velocity));
        if (a->health && !pose->health)
        {
            a->frame_flags |= 0x4000;
            a->flags |= 0x20000000;
        }
        if (a->health)
            a->health = pose->health;
        if (step->tick % 30 == 1 && !game.predicted && getenv("MOH_LAN_TRACE"))
            printf("NPC SYNC %u desc %u at %d %d %d yaw %d\n", step->tick, pose->descriptor, a->motion.pos.x >> 16, a->motion.pos.y >> 16, a->motion.pos.z >> 16, a->motion.rot.y >> 16);
        return;
    }
    // a dropped death frame can leave a live local actor after its pose disappears
    if (a->health && a->desc)
    {
        for (uint32 d = 0; d < level_scene.desc_count; ++d)
        {
            if (a->desc == level_scene.descs + d && killed(step, d))
            {
                a->frame_flags |= 0x4000;
                a->flags |= 0x20000000;
                a->health = 0;
                break;
            }
        }
    }
}

static void world(SNAPSHOT *s, uint32 write)
{
    // scene descriptors are stable across different local actor allocations
    if (write)
        s->descriptors = level_scene.desc_count;
    for (uint32 d = 0; d < s->descriptors; ++d)
    {
        SCENE_DESCRIPTOR *desc = level_scene.descs + d;
        if (write)
        {
            s->removed[d] = (desc->flags & 2) != 0;
            memcpy(s->variables[d], desc->variables, 4);
        }
        else
        {
            if (s->removed[d] || (game.coop && killed(&s->step, d)))
                desc->flags |= 2;
            else if (game.coop)
                desc->flags &= ~2u;
            memcpy(desc->variables, s->variables[d], 4);
        }
    }
    for (uint32 i = 0; i < 256; ++i)
    {
        ACTOR_SLOT *a = &actors.slots[i];
        if (!a->occupied || !a->desc || (a->flags & 1))
            continue;
        uint32 d = 0;
        while (d < s->descriptors && a->desc != level_scene.descs + d)
        {
            ++d;
        }
        if (d == s->descriptors)
            continue;
        WORLD_ACTOR *w = s->objects + i;
        if (write)
        {
            w->descriptor = d + 1;
            w->identity = a->desc->identity;
            w->kind = a->kind;
            w->health = a->health;
            w->script_flags = a->script_flags;
            memcpy(w->variables, a->script_variables, sizeof(w->variables));
            memcpy(w->pos, a->motion.pos.axis, sizeof(w->pos));
            memcpy(w->rot, a->motion.rot.axis, sizeof(w->rot));
            memcpy(w->vel, a->motion.vel.axis, sizeof(w->vel));
        }
        else
        {
            if ((game.coop && killed(&s->step, d)) || (s->removed[d] && (a->desc->kind == 2 || a->desc->kind == 3 || a->desc->kind == 6 || (game.coop && a->kind == 0x65))))
            {
                if (game.coop)
                    level_remove_actor(actor_id(a));
                else
                    multiplayer_remove_actor(actor_id(a));
                continue;
            }
            uint32 j = 0;
            while (j < 256 && s->objects[j].descriptor != d + 1)
            {
                ++j;
            }
            if (j == 256)
                continue;
            w = s->objects + j;
            if (w->identity != a->desc->identity || w->kind != a->kind)
                continue;
            a->health = w->health;
            a->script_flags = w->script_flags;
            memcpy(a->script_variables, w->variables, sizeof(w->variables));
            memcpy(a->motion.pos.axis, w->pos, sizeof(w->pos));
            memcpy(a->motion.rot.axis, w->rot, sizeof(w->rot));
            memcpy(a->motion.vel.axis, w->vel, sizeof(w->vel));
        }
    }
    if (write)
    {
        s->stats = mission_stats;
        s->count = level_text.objective_count;
        s->primary = level_text.primary_complete;
        for (uint32 i = 0; i < s->count && i < 10; ++i)
        {
            s->objectives[i] = level_text.objectives[i].id;
            s->complete[i] = level_text.objectives[i].complete;
            s->text_id[i] = level_text.objectives[i].text_id;
        }
    }
    else
    {
        mission_stats = s->stats;
        level_text.primary_complete = s->primary;
        level_text.objective_count = s->count;
        for (uint32 i = 0; i < s->count; ++i)
        {
            level_text.objectives[i] = (LEVEL_OBJECTIVE){hud_message(s->text_id[i]), s->objectives[i], s->complete[i], s->text_id[i]};
        }
    }
}

static void relocate(uint32 slot, const uint32 pos[3])
{
    ACTOR_SLOT *a = registered_actor_slot(actors.players[slot]);
    ACTOR_SLOT *camera = registered_actor_slot(actors.cameras[slot]);
    for (uint32 k = 0; k < 3; ++k)
    {
        camera->motion.pos.axis[k] += pos[k] - a->motion.pos.axis[k];
        a->motion.pos.axis[k] = pos[k];
    }
    camera->motion.frame_pos = camera->motion.prev_pos = camera->motion.pos;
    a->motion.frame_pos = a->motion.prev_pos = a->motion.pos;
    a->parent_handle = a->support_flags = 0;
    memset(&a->motion.delta, 0, sizeof(a->motion.delta));
}

static void revive(ACTOR_SLOT *a)
{
    a->health = a->initial_health;
    a->frame_flags &= ~0x4000u;
    a->flags &= ~0x20000000u;
    a->player.charge_ticks = a->player.throw_ticks = a->player.trigger_held = 0;
    if (a->player.port == game.slot)
        memset(level_panels.damage_ticks, 0, sizeof(level_panels.damage_ticks));
}

static void restore(const STEP *step, uint32 slot, uint32 fresh)
{
    ACTOR_SLOT *a = registered_actor_slot(actors.players[slot]);
    PLAYER_CHECKPOINT p = step->players[slot];
    uint32 local = slot == game.slot;
    NET_SESSION_REPLAY plan;
    if (game.coop && p.health)
    {
        if (game.lives[slot] != step->lives[slot])
        {
            fresh = 1;
            revive(a);
            if (local)
                memset(game.history, 0, sizeof(game.history));
        }
        a->frame_flags &= ~0x4000u;
        a->flags &= ~0x20000000u;
    }
    game.lives[slot] = step->lives[slot];
    // rebase pending movement only, without replaying shots, scripts or sounds
    if (local && !fresh && p.health && a->health && net_session_replay_plan(&plan, game.history, WINDOW, slot, game.serial - 1, game.previous, game.cursor, 0) && plan.count)
    {
        PLAYER_CHECKPOINT origin = game.before[(plan.acknowledged + 1) % WINDOW];
        const PLAYER_CHECKPOINT *base = &origin;
        uint32 nearby = base->health != 0;
        for (uint32 i = 0; i < 3; ++i)
        {
            sint32 error = (sint32)(p.pos[i] - base->pos[i]) >> 16;
            if (error < -256 || error > 256)
                nearby = 0;
        }
        if (nearby)
        {
            for (uint32 i = 0; i < 3; ++i)
            {
                p.pos[i] += a->motion.pos.axis[i] - base->pos[i];
                p.rotation[i] += a->motion.rot.axis[i] - base->rotation[i];
                p.velocity[i] = a->motion.vel.axis[i];
            }
            p.pitch += a->player.sight.pitch - base->pitch;
            p.yaw += a->player.sight.yaw - base->yaw;
            // keep the remaining prediction samples in the corrected coordinate space
            for (uint32 j = 1; j <= plan.count; ++j)
            {
                PLAYER_CHECKPOINT *pending = &game.before[(plan.acknowledged + j) % WINDOW];
                for (uint32 k = 0; k < 3; ++k)
                {
                    pending->pos[k] += p.pos[k] - a->motion.pos.axis[k];
                    pending->rotation[k] += p.rotation[k] - a->motion.rot.axis[k];
                }
                pending->pitch += p.pitch - a->player.sight.pitch;
                pending->yaw += p.yaw - a->player.sight.yaw;
            }
        }
    }
    if (fresh && game.coop)
        relocate(slot, p.pos);
    else
        memcpy(a->motion.pos.axis, p.pos, sizeof(p.pos));
    memcpy(a->motion.rot.axis, p.rotation, sizeof(p.rotation));
    memcpy(a->motion.vel.axis, p.velocity, sizeof(p.velocity));
    a->player.sight.pitch = p.pitch;
    a->player.sight.yaw = p.yaw;
    a->health = p.health;
    a->player.score = p.score;
    game.scores[slot] = p.score;
    if (fresh || (game.coop && !local))
    {
        uint32 changed = a->inventory.selection.packed != p.inventory.selection.packed;
        a->inventory = p.inventory;
        // rebuild the empty-magazine animation state on late entry
        if (changed || (game.coop && game.joining && p.inventory.loaded[p.inventory.selection.active.slot]))
        {
            if (game.coop)
                level_equip_weapon(actors.players[slot]);
            else
                multiplayer_equip_weapon(actors.players[slot]);
        }
    }
}

static sint32 wait_for_players(void)
{
    uint64 until = xport_frame() + 60 * FIELD_RATE;
    if (net_session_loaded(online, game.match) != NET_OK)
        return 0;
    online_loading("WAITING FOR PLAYERS");
    while (xport_frame() < until)
    {
        online_poll();
        const NET_SESSION_VIEW *v = net_session_view(online);
        if (!v->admitted || v->match != game.match || (xport_input_read(0) & PADRup))
            break;
        const NET_SESSION_PLAYER *player = self(v);
        if (player && player->slot < game.maximum && v->prepared && (v->loaded & (1u << player->slot)))
        {
            game.slot = player->slot;
            game.loaded = 1;
            return 1;
        }
        psx_native_poll_events();
        xport_timer_wait_frame(xport_frame() + 1);
    }
    return 0;
}

static void deploy(uint32 slot, uint32 joining)
{
    uint32 object = actors.players[slot];
    ACTOR_SLOT *guest = registered_actor_slot(object);
    if (!joining && guest->health)
        return;
    uint32 target = joining ? actors.players[game.slot] : level_closest_player(object);
    const ACTOR_SLOT *owner = registered_actor_slot(target);
    if (!owner->health || target == object)
        return;
    if (!guest->health)
    {
        revive(guest);
        ++game.lives[slot];
    }
    guest->motion.floor_y = owner->motion.floor_y;
    guest->motion.grounded = owner->motion.grounded;
    relocate(slot, owner->motion.pos.axis);
    memset(&guest->motion.vel, 0, sizeof(guest->motion.vel));
    guest->motion.rot = owner->motion.rot;
    guest->player.sight.yaw = owner->player.sight.yaw;
    guest->player.sight.pitch = owner->player.sight.pitch;
}

static void roster(const NET_SESSION_VIEW *v, uint32 host)
{
    uint32 used = 0;
    for (uint32 i = 0; i < v->player_count; ++i)
    {
        const NET_SESSION_PLAYER *p = v->players + i;
        if (p->slot >= game.maximum)
            continue;
        used |= 1u << p->slot;
        game.tokens[p->slot] = p->token;
        snprintf(game.names[p->slot], 17, "%s", p->name);
        shell_session.uniform[p->slot] = p->choice;
    }
    game.mask = used & v->loaded;
    if (!host)
        return;
    for (uint32 i = 0; i < v->player_count; ++i)
    {
        const NET_SESSION_PLAYER *p = v->players + i;
        if (!p->ready || p->slot != NET_SESSION_CAPACITY || p->token == v->token)
            continue;
        uint32 slot = game.maximum;
        for (uint32 j = 0; j < game.maximum; ++j)
        {
            if (used & (1u << j))
                continue;
            if (game.tokens[j] == p->token)
            {
                slot = j;
                break;
            }
            if (slot == game.maximum || (!game.tokens[j] && game.tokens[slot]))
                slot = j;
        }
        if (slot >= game.maximum)
            continue;
        if (!v->room.settings.join_in_progress)
        {
            net_session_resume_decision(online, p->token, game.tokens[slot] == p->token);
            if (game.tokens[slot] != p->token)
                continue;
        }
        if (net_session_player_loaded(online, p->token) && net_session_assign_slot(online, p->token, slot) == NET_OK)
        {
            used |= 1u << slot;
            game.tokens[slot] = p->token;
            game.ack[slot] = 0;
            snprintf(game.names[slot], 17, "%s", p->name);
        }
    }
}

static void presence(uint32 i)
{
    ACTOR_SLOT *a = registered_actor_slot(actors.players[i]);
    uint32 bit = 1u << i;
    if (!online_present(i))
    {
        if (!(game.inactive & bit))
        {
            game.radius[i] = a->col_radius;
        }
        a->col_radius = 0;
        game.inactive |= bit;
    }
    else if (game.inactive & bit)
    {
        a->col_radius = game.radius[i];
        game.inactive &= ~bit;
    }
}

static uint32 priority(const STEP *step)
{
    uint32 hash = step->mask;
    for (uint32 i = 0; i < game.maximum; ++i)
    {
        if (!(step->mask & (1u << i)))
            continue;
        const PLAYER_CHECKPOINT *p = step->players + i;
        hash = hash * 31 + p->health;
        hash = hash * 31 + p->score;
        hash = hash * 31 + step->lives[i];
    }
    for (uint32 i = 0; i < NPC_BYTES; ++i)
    {
        hash = hash * 31 + step->killed[i];
    }
    return hash;
}

static uint32 write_prediction(uint8 *data, uint32 size)
{
    if (size != sizeof(STEP))
        return 0;
    memcpy(data, &game.candidate, size);
    return size;
}

static void predict(uint32 tick)
{
    STEP *p = &game.candidate;
    *p = (STEP){PROTOCOL, tick, game.match, game.seed, level_timing.ticks, game.mask, 0};
    for (uint32 i = 0; i < game.maximum; ++i)
    {
        capture(p->players + i, i);
        p->tokens[i] = game.tokens[i];
        p->ack[i] = game.snapshot.step.ack[i];
    }
    if (game.coop)
        capture_npcs(p);
    net_session_verify(online, tick, priority(p), 0);
    net_session_predict(online, game.match, tick, sizeof(*p), write_prediction);
}

// only rebase the age of this correction and any unconfirmed input edges
static uint32 replay_cursor(uint32 age, uint32 ack)
{
    uint32 current = game.serial - 1;
    uint32 cursor = age < current ? current - age : 0;
    if (cursor < ack)
        cursor = ack;
    uint32 first = current >= WINDOW ? current - WINDOW + 2 : 1;
    if (first <= ack)
        first = ack + 1;
    for (uint32 n = first; n <= cursor; ++n)
    {
        // unsent stick samples are local history, not pending remote changes
        if (game.history[n % WINDOW].tick == n && game.changes[n % WINDOW] == n)
        {
            cursor = n - 1;
            break;
        }
    }
    return cursor < game.previous ? game.previous : cursor;
}

sint32 online_step(XportDesktopInput inputs[4])
{
    if (!game.loaded && !wait_for_players())
        return 0;
    online_poll();
    const NET_SESSION_VIEW *v = net_session_view(online);
    if (!v->admitted || v->match != game.match || !v->room.directory.playing || v->finished)
        return 0;
    uint32 host = v->token == v->room.directory.host;
    uint32 promoted = host && !game.authority;
    if (game.epoch != v->room.directory.epoch)
    {
        game.epoch = v->room.directory.epoch;
        game.serial = game.previous = game.predicted = 0;
        game.wire = (NET_SESSION_INPUT){0};
        memset(game.changes, 0, sizeof(game.changes));
        game.published = game.cursor = game.accepted = game.predicted_once = 0;
        memset(game.history, 0, sizeof(game.history));
        memset(game.ack, 0, sizeof(game.ack));
        NET_SESSION_STATE state;
        if (promoted && game.tick)
        {
            // only promote the checkpoint already validated and applied by this guest
            game.corrected = 1;
            game.retained = game.snapshot.step.mask;
            STEP *confirmed = &game.snapshot.step;
            if (net_session_state_read(online, game.match, &state) != NET_OK || state.size != (confirmed->full ? sizeof(SNAPSHOT) : sizeof(STEP)) || confirmed->tick != game.tick || memcmp(state.data, &game.snapshot, state.size))
                return 0;
            for (uint32 i = 0; i < game.maximum; ++i)
            {
                restore(confirmed, i, 1);
                game.tokens[i] = confirmed->tokens[i];
            }
            if (game.coop)
            {
                for (ACTOR_SLOT *a = actors.head; a; a = a->next)
                {
                    if (a->steering.allocation && a->desc && !a->pending_removal)
                        online_sync_npc(actor_id(a));
                }
            }
            net_session_state_applied(online, state.tick);
            game.serial = state.tick;
        }
        if (getenv("MOH_LAN_TRACE"))
        {
            printf("EPOCH %u host %u tick %u\n", game.epoch, host, game.tick);
            fflush(stdout);
        }
    }
    game.authority = host;
    // on handback the new owner may advertise its own loaded bit first
    if (!host && (!(v->loaded & (1u << game.slot)) || !v->prepared))
    {
        if (!wait_for_players())
            return 0;
        if (game.epoch != v->room.directory.epoch)
            return online_step(inputs);
    }
    uint32 previous_mask = game.mask;
    if (host && game.retained)
    {
        uint32 connected = 0;
        for (uint32 i = 0; i < v->player_count; ++i)
        {
            const NET_SESSION_PLAYER *p = v->players + i;
            if (p->slot < game.maximum && game.tokens[p->slot] == p->token)
                connected |= 1u << p->slot;
        }
        game.retained &= connected;
    }
    roster(v, host);
    while (host && net_session_handoff_wait(online, xport_frame()))
    {
        psx_native_poll_events();
        xport_timer_wait_frame(xport_frame() + 1);
        online_poll();
        if (!v->admitted || v->match != game.match)
            return 0;
        if (game.epoch != v->room.directory.epoch)
            return online_step(inputs);
    }
    NET_SESSION_INPUT cmd = sample();
    if (game.paused == 2)
        return 0;
    if (game.joining && !host)
        cmd = (NET_SESSION_INPUT){0, 0, 0x80808080, 4};
    NET_SESSION_FRAME frame = {0};
    NET_SESSION_INPUT wire = network_sample(cmd, game.serial + 1);
    if (net_session_step(online, game.match, game.serial + 1, &wire, &frame) != NET_OK)
        return 0;
    if (wire.axes != game.wire.axes || wire.buttons != game.wire.buttons || wire.raw_buttons != game.wire.raw_buttons || wire.type != game.wire.type)
        game.changes[(game.serial + 1) % WINDOW] = game.serial + 1;
    game.wire = wire;
    game.wire_movement = game.movement;
    ++game.serial;
    STEP *step = &game.snapshot.step;
    game.corrected = 0;
    net_session_flush(online);
    COMMAND neutral = {0x80808080, 0, 0};
    if (host)
    {
        *step = (STEP){PROTOCOL, game.tick + 1, game.match, game.seed, level_timing.ticks, game.mask, (game.mask & ~previous_mask) != 0};
        for (uint32 i = 0; i < game.maximum; ++i)
        {
            if (game.coop && game.tick && online_present(i))
                deploy(i, i != game.slot && !((previous_mask | game.retained) & (1u << i)));
            capture(step->players + i, i);
            NET_SESSION_INPUT c = frame.commands[i];
            step->tokens[i] = game.tokens[i];
            step->ack[i] = game.ack[i];
            if (c.type == 4 && online_present(i) && frame.source[i] != game.ack[i])
                step->full = 1;
            game.ack[i] = i == game.slot ? 0 : frame.source[i];
        }
        if (game.coop)
            capture_npcs(step);
        if (step->full)
        {
            memset(game.snapshot.objects, 0, sizeof(game.snapshot.objects));
            world(&game.snapshot, 1);
        }
        game.retained &= ~game.mask;
        uint32 hash = priority(step);
        uint32 urgent = !game.published || promoted || step->full || game.mask != previous_mask || game.priority != hash;
        if (urgent || !(game.serial % VERIFY_TICKS))
        {
            if (!urgent)
                net_session_verify(online, game.serial, hash, VERIFY_TICKS * 2);
            if (net_session_state_publish(online, game.match, game.serial, (const uint8 *)&game.snapshot, step->full ? sizeof(SNAPSHOT) : sizeof(STEP)) != NET_OK)
                return 0;
            game.published = game.serial;
            game.priority = hash;
        }
        game.tick = step->tick;
    }
    else
    {
        uint64 deadline = xport_frame() + 15 * FIELD_RATE;
        for (;;)
        {
            // process promotion before waiting for another packet from the former host
            if (v->room.directory.epoch != game.epoch)
                return online_step(inputs);
            NET_SESSION_STATE state;
            if (net_session_state_read(online, game.match, &state) == NET_OK && (state.size == sizeof(STEP) || state.size == sizeof(SNAPSHOT)))
            {
                STEP incoming;
                memcpy(&incoming, state.data, sizeof(incoming));
                if (incoming.protocol != PROTOCOL || incoming.match != game.match || incoming.seed != game.seed || !!incoming.full != (state.size == sizeof(SNAPSHOT)))
                    return 0;
                if (incoming.tick > game.tick && (!game.joining || (incoming.full && incoming.tokens[game.slot] == v->token && (incoming.mask & (1u << game.slot)))))
                {
                    for (uint32 i = 0; i < game.maximum; ++i)
                    {
                        const PLAYER_INVENTORY *inv = &incoming.players[i].inventory;
                        if (inv->selection.active.kind >= 13 || inv->selection.active.slot >= 4)
                            return 0;
                    }
                    uint32 ack = incoming.ack[game.slot];
                    if (ack > game.serial || ack < game.accepted || incoming.tick != state.tick || incoming.tokens[game.slot] != v->token || (incoming.mask >> game.maximum))
                        return 0;
                    uint32 now = game.tick + game.predicted + 1;
                    uint32 age = !game.joining && now > incoming.tick ? now - incoming.tick : 0;
                    game.accepted = ack;
                    game.cursor = replay_cursor(age, ack);
                    memcpy(&game.snapshot, state.data, state.size);
                    game.mask = step->mask;
                    if (game.joining)
                    {
                        if (game.snapshot.count > 10 || game.snapshot.descriptors > 302 || game.snapshot.descriptors != level_scene.desc_count)
                            return 0;
                        for (uint32 i = 0; i < game.snapshot.count; ++i)
                        {
                            if (!hud_try_message(game.snapshot.text_id[i]))
                                return 0;
                        }
                        world(&game.snapshot, 0);
                        memset(game.history, 0, sizeof(game.history));
                        if (getenv("MOH_LAN_TRACE"))
                            printf("SNAPSHOT %u slot %u\n", step->tick, game.slot);
                    }
                    if (game.coop)
                        feedback(step);
                    // a delayed packet must not rewind the running campaign animation clock
                    if (!game.coop || game.joining || !game.tick)
                        level_timing.ticks = step->clock;
                    for (uint32 i = 0; i < game.maximum; ++i)
                    {
                        restore(step, i, game.joining);
                        game.tokens[i] = step->tokens[i];
                    }
                    game.tick = step->tick;
                    game.previous = game.cursor;
                    game.predicted = age < VERIFY_TICKS ? age : 0;
                    game.joining = 0;
                    game.corrected = 1;
                    net_session_state_applied(online, state.tick);
                    break;
                }
            }
            if (!game.joining && game.tick && game.predicted < 4 * VERIFY_TICKS)
            {
                ++game.predicted;
                break;
            }
            if (!v->admitted || v->finished || xport_frame() >= deadline || (game.joining && (xport_input_read(0) & PADRup)))
                return 0;
            psx_native_poll_events();
            online_poll();
    #if defined(AP_WIN)
            Sleep(1);
    #else
            emscripten_sleep(1);
    #endif
        }
        uint32 tick = game.tick + game.predicted;
        if (!game.corrected && (!game.predicted_once || !(tick % VERIFY_TICKS)))
        {
            predict(tick);
            game.predicted_once = 1;
        }
        uint32 idx = game.serial % WINDOW;
        NET_SESSION_FRAME *saved_frame = &game.history[idx];
        saved_frame->tick = saved_frame->source[game.slot] = game.serial;
        saved_frame->commands[game.slot] = cmd;
        capture(&game.before[idx], game.slot);
    }
    random_seed(game.seed ^ ((game.tick + game.predicted) * 2654435761u));
    for (uint32 i = 0; i < game.maximum; ++i)
    {
        presence(i);
        NET_SESSION_INPUT sample = i == game.slot ? cmd : frame.commands[i];
        COMMAND c = sample.type == 4 || !sample.type ? neutral : (COMMAND){sample.axes, sample.buttons, sample.raw_buttons};
        decode(inputs + i, online_present(i) ? c : neutral);
    }
    if ((game.tick + game.predicted) % 30 == 1 && getenv("MOH_LAN_TRACE"))
    {
        for (uint32 i = 0; i < game.maximum; ++i)
        {
            const ACTOR_SLOT *a = registered_actor_slot(actors.players[i]);
            printf("POS %u %d %d %d hp %u\n", i, a->motion.pos.x >> 16, a->motion.pos.y >> 16, a->motion.pos.z >> 16, a->health);
        }
        printf("NET P%u tick %u mask %x host %u ack %u pause %u\n", game.slot + 1, game.tick + game.predicted, game.mask, host, game.accepted, game.paused);
        fflush(stdout);
    }
    return 1;
}

void online_end(void)
{
    if (!online_playing())
        return;
    online_poll();
    const NET_SESSION_VIEW *v = net_session_view(online);
    if (game.paused == 2 || !game.tick || !v->admitted || (!v->finished && v->token != v->room.directory.host && online_status[0]))
    {
        net_session_leave(online);
        game.match = 0;
        return;
    }
    if (v->token == v->room.directory.host)
    {
        if (game.published != game.serial && net_session_state_publish(online, game.match, game.serial, (const uint8 *)&game.snapshot.step, sizeof(STEP)) != NET_OK)
        {
            net_session_leave(online);
            game.match = 0;
            return;
        }
        NET_SESSION_STANDINGS result = {0};
        result.elapsed = game.tick;
        result.winner = game.slot;
        for (uint32 i = 0; i < game.maximum; i++)
        {
            if (online_present(i) && game.scores[i] > game.scores[result.winner])
                result.winner = i;
            snprintf(result.names[i], 17, "%s", game.names[i]);
            result.scores[i] = game.coop ? mission_result.success : game.scores[i];
            result.choices[i] = shell_session.uniform[i];
        }
        if (net_session_finish(online, game.match, game.serial, game.tokens, &result) != NET_OK)
            net_session_leave(online);
    }
    game.match = 0;
}

uint32 online_pause_choice(void)
{
    return game.choice;
}
#endif

#include "hud.h"

#include "actors.h"
#include "diagnostics.h"
#include "game_main.h"
#include "level2p_display.h"
#include "level_display.h"

LEVEL_PANELS level_panels;

#if defined(AP_WIN)
const char pause_controls[] = "CLICK OR A TO SELECT  ESC TO RESUME";
#elif defined(AP_WEB)
const char pause_controls[] = "CLICK TO SELECT  ENTER TO RESUME";
#else
const char pause_controls[] = ",X, TO ACCEPT ,START, TO CONTINUE";
#endif
const char pause_insert_first[] = "INSERT CONTROLLER 1 AND PRESS ,START,";

LEVEL_PAUSE level_pause;

LEVEL_TEXT level_text;

const LEVEL_GLYPH level_glyphs[60] = {
    {234, 126},
    {234, 140},
    {234, 112},
    {234, 105},
    {234, 133},
    {234, 154},
    {234, 168},
    {224, 0  },
    {224, 0  },
    {224, 147},
    {224, 0  },
    {234, 147},
    {224, 0  },
    {234, 161},
    {234, 168},
    {234, 35 },
    {234, 42 },
    {234, 49 },
    {234, 56 },
    {234, 63 },
    {234, 70 },
    {234, 77 },
    {234, 84 },
    {234, 91 },
    {234, 98 },
    {224, 0  },
    {224, 0  },
    {224, 161},
    {224, 0  },
    {224, 154},
    {234, 119},
    {224, 0  },
    {224, 0  },
    {224, 7  },
    {224, 14 },
    {224, 21 },
    {224, 28 },
    {224, 35 },
    {224, 42 },
    {224, 49 },
    {224, 56 },
    {224, 63 },
    {224, 70 },
    {224, 77 },
    {224, 84 },
    {224, 91 },
    {224, 98 },
    {224, 105},
    {224, 112},
    {224, 119},
    {224, 126},
    {224, 133},
    {224, 140},
    {234, 0  },
    {234, 7  },
    {234, 14 },
    {234, 21 },
    {234, 28 },
    {0,   0  },
    {0,   0  },
};

LEVEL_LOADOUT level_loadout;
LEVEL_WEAPON level_weapons[13];

uint32 hud_allocate_panel(uint32 count, uint32 border)
{
    uint32 idx = 0;
    HUD_PANEL *panel;
    while (level_panels.panels[idx].active)
    {
        ++idx;
    }
    panel = &level_panels.panels[idx];
    panel->layers = (uint16)count;
    panel->border = (uint8)border;
    for (uint32 row = 0; row < 10; ++row)
    {
        for (uint32 packet_idx = 0; packet_idx < 2; ++packet_idx)
        {
            POLY_F4 *quad = &panel->quads[row][packet_idx];
            quad->tag = quad->tag & 0xFFFFFF | 0x05000000;
            quad->rgbc.code = 0x2A;
        }
    }
    return idx;
}

void hud_move_panel(HUD_PANEL *panel, uint32 x, uint32 y)
{
    uint32 count = panel->layers * (panel->border ? 5 : 1);
    for (uint32 packet_idx = 0; packet_idx < 2; ++packet_idx)
    {
        XY origin = panel->quads[0][packet_idx].p[0];
        uint32 dx = x - origin.x;
        uint32 dy = y - origin.y;
        for (uint32 quad_idx = 0; quad_idx < count; ++quad_idx)
        {
            XY *points = panel->quads[quad_idx][packet_idx].p;
            for (uint32 vertex = 0; vertex < 4; ++vertex)
            {
                points[vertex].x = (sint16)((uint32)points[vertex].x + dx);
                points[vertex].y = (sint16)((uint32)points[vertex].y + dy);
            }
        }
    }
}

static XY panel_corner(uint32 x, uint32 y)
{
    XY point;
    point.x = (sint16)x;
    point.y = (sint16)y;
    return point;
}

void hud_resize_panel(HUD_PANEL *panel, uint32 width, uint32 height)
{
    uint32 border = panel->border;
    for (uint32 packet_idx = 0; packet_idx < 2; ++packet_idx)
    {
        XY origin = panel->quads[0][border ? 0 : packet_idx].p[0];
        uint32 x = origin.x, y = origin.y;
        uint32 right = x + width, bottom = y + height;
        XY tl = origin, tr = panel_corner(right, y);
        XY bl = panel_corner(x, bottom), br = panel_corner(right, bottom);
        XY outer_tl = panel_corner(x - border * 2, y - border);
        XY outer_tr = panel_corner(right + border * 2, y - border);
        XY outer_bl = panel_corner(x - border * 2, bottom + border);
        XY outer_br = panel_corner(right + border * 2, bottom + border);
        const XY faces[5][4] = {
            {tl,       tr,       bl,       br      },
            {outer_tl, outer_tr, tl,       tr      },
            {outer_tl, tl,       outer_bl, bl      },
            {tr,       outer_tr, br,       outer_br},
            {bl,       br,       outer_bl, outer_br},
        };
        uint32 quad_idx = 0;
        for (uint32 face = 0; face < (border ? 5 : 1u); ++face)
        {
            for (uint32 layer = 0; layer < panel->layers; ++layer)
            {
                POLY_F4 *quad = &panel->quads[quad_idx++][packet_idx];
                for (uint32 vertex = 0; vertex < 4; ++vertex)
                {
                    quad->p[vertex] = faces[face][vertex];
                }
            }
        }
    }
}

void hud_tint_panel(HUD_PANEL *panel, uint32 r, uint32 g, uint32 b)
{
    uint32 quad_idx = 0;
    panel->r = (uint8)r;
    panel->g = (uint8)g;
    panel->b = (uint8)b;
    for (uint32 face = 0; face < (panel->border ? 5 : 1u); ++face)
    {
        uint32 face_r = r, face_g = g, face_b = b;
        if (face)
        {
            face_r = (sint32)r >> 1;
            face_g = (sint32)g >> 1;
            face_b = (sint32)b >> 1;
            if (face <= 2)
            {
                face_r += r;
                face_g += g;
                face_b += b;
            }
        }
        for (uint32 layer = 0; layer < panel->layers; ++layer, ++quad_idx)
        {
            for (uint32 packet_idx = 0; packet_idx < 2; ++packet_idx)
            {
                RGBC *color = &panel->quads[quad_idx][packet_idx].rgbc;
                color->r = (uint8)face_r;
                color->g = (uint8)face_g;
                color->b = (uint8)face_b;
            }
        }
    }
}

void set_ammo_labels(const uint16 *label_bits)
{
    static const char *const labels[13] = {
        "PISTOL ROUNDS",
        "SMG ROUNDS",
        "BAZOOKA SHELL",
        "GRENADES",
        "SHOTGUN SHELLS",
        "RIFLE ROUNDS",
        "SMG ROUNDS",
        " ",
        "PISTOL ROUNDS",
        "PISTOL ROUNDS",
        "STIELHANDGRANATE STICK GRENADES",
        "SMG ROUNDS",
        "RIFLE ROUNDS",
    };
    for (uint32 idx = 0; idx < 13; ++idx)
    {
        level_text.ammo_labels[idx] = labels[idx];
        /* the original eight-byte muzzle offset includes half of the label word */
        level_weapons[idx].muzzle_offset.label_bits = label_bits[idx];
    }
}

uint16 *weapon_magazine(PLAYER_INVENTORY *inventory, sint32 slot)
{
    /* a failed weapon cycle selects the last reserve ceiling */
    if (slot == -1)
        return &inventory->ceiling[3];
    if ((uint32)slot >= 4)
        runtime_error("Invalid magazine slot", (uint32)slot);
    return &inventory->loaded[slot];
}

uint16 *weapon_reserve(PLAYER_INVENTORY *inventory, sint32 slot)
{
    /* the preceding halfword is the little-endian slot and kind pair */
    if (slot == -1)
        return &inventory->selection.packed;
    if ((uint32)slot >= 4)
        runtime_error("Invalid reserve slot", (uint32)slot);
    return &inventory->reserve[slot];
}

uint8 equipped_weapon_kind(sint32 slot)
{
    /* a failed cycle selects the high byte of the preceding word */
    if (slot == -1)
        return (uint8)((active_module == 2 ? level_loadout.player_models : level_loadout.count) >> 24);
    return level_loadout.kinds[slot];
}

uint32 text_buffer_begin(uint32 image, uint32 packet_idx, uint32 *limit)
{
    if (image == 0)
        return level_packet_cursor(packet_idx, limit);
    if (image == 1)
        return multiplayer_packet_cursor(packet_idx, limit);
    runtime_error("Unknown native text packet buffer image", image);
    return 0;
}

const char *hud_message(uint32 id)
{
    const char *text = hud_try_message(id);
    if (!text)
        runtime_error("Invalid message index", id);
    return text;
}

const char *hud_try_message(uint32 id)
{
    static const char *const messages[] = {"IN SHADOW",
                                           "OUT OF SHADOW",
                                           "AMBUSH SETUP",
                                           "AMBUSH STARTED",
                                           "AMBUSH GUY STARTED",
                                           "YOURE IN MY 10 PERCENT",
                                           "PARADE GOT COMMIT SUICIDE",
                                           "PARADE GOT ENTERED DISABLE SUICIDE",
                                           "PARADE GOT LEFT DISABLE SUICIDE",
                                           "PARADE GOT IS DEAD",
                                           "NPARADE CREATE GROUP BY ID",
                                           "NPARADE DISABLED STATE",
                                           "NPARADE ENABLED STATE",
                                           "NPARADE HANDLE SUPPRESSED MESSAGE",
                                           "NPARADE I DIED",
                                           "NPARADE ENTERED DISABLE PARADE",
                                           "NPARADE LEFT DISABLE PARADE",
                                           "NPARADE NONVIS",
                                           "FIND PLANE",
                                           "RECOVER LOGBOOK",
                                           "ENTER TOWN",
                                           "G3 PLANE FOUND",
                                           "PILOT LOGBOOK RECOVERED",
                                           "ENTRANCE TO TOWN LOCATED",
                                           "ENTER COMMAND BUILDING",
                                           "OBTAIN PRISONER LIST",
                                           "ENTER PRISON AREA",
                                           "COMMAND BUILDING ENTERED",
                                           "PRISONER LIST FOUND",
                                           "PRISON AREA FOUND",
                                           "LOCATE THE CURATOR INVENTORY",
                                           "LOCATE AND DISARM ALL BOMBS",
                                           "CURATOR INVENTORY LOCATED",
                                           "1 OF 12 BOMBS DISARMED",
                                           "2 OF 12 BOMBS DISARMED",
                                           "3 OF 12 BOMBS DISARMED",
                                           "4 OF 12 BOMBS DISARMED",
                                           "5 OF 12 BOMBS DISARMED",
                                           "6 OF 12 BOMBS DISARMED",
                                           "7 OF 12 BOMBS DISARMED",
                                           "8 OF 12 BOMBS DISARMED",
                                           "9 OF 12 BOMBS DISARMED",
                                           "10 OF 12 BOMBS DISARMED",
                                           "11 OF 12 BOMBS DISARMED",
                                           "ALL BOMBS DISARMED",
                                           "OBTAIN AUSWEIS BLAU \"ID BLUE\"",
                                           "OBTAIN AUSWEIS ROT \"ID RED\"",
                                           "SWITCH TRACKS",
                                           "OBTAINED AUSWEIS BLAU \"ID BLUE\"",
                                           "OBTAINED AUSWEIS ROT \"ID RED\"",
                                           "TRACKS SWITCHED",
                                           "OBTAIN AUSWEIS GLEB \"ID YELLOW\"",
                                           "STEAL FREIGHT MANIFEST",
                                           "FIND GIFT PACKAGE",
                                           "DISABLE RESERVE ENGINE",
                                           "FOLLOW RAILS TO RAIL TUNNEL",
                                           "OBTAINED AUSWEIS GLEB \"ID YELLOW\"",
                                           "FREIGHT MANIFEST ACQUIRED",
                                           "FOUND GIFT PACKAGE",
                                           "RESERVE ENGINE DISABLED",
                                           "PROCURE GRENADES",
                                           "DESTROY FUEL CONTAINERS",
                                           "EXIT CANYON TO RAILGUN",
                                           "FOUND GRENADES",
                                           "FUEL CONTAINERS DESTROYED",
                                           "RAIL CANYON EXITED",
                                           "DESTROY RAILGUN GRETA",
                                           "RAILGUN GRETA DESTROYED",
                                           "GAIN ACCESS TO ENGINEERING",
                                           "GAIN ACCESS TO BRIDGE",
                                           "START PROPELLER SHAFT TEST",
                                           "DUMP OIL",
                                           "EXIT SHIP THROUGH CARGO HOLD",
                                           "ACQUIRED PASS TO ENGINEERING",
                                           "ACQUIRED PASS TO BRIDGE",
                                           "PROPELLER SHAFT TEST STARTED",
                                           "OIL DUMPED",
                                           "SHIP EXIT LOCATED",
                                           "LOCATE SMUGGLED WEAPONS",
                                           "SECURE DEPLOYMENT TIMETABLE",
                                           "BLOW UP TRUCK WITH DEMO CHARGES",
                                           "FIND HATCHWAY TO PRODUCTION FACILITY",
                                           "SMUGGLED WEAPONS FOUND",
                                           "DEPLOYMENT TIMETABLE SECURED",
                                           "TRUCK DESTROYED",
                                           "PRODUCTION FACILITY ENTERED",
                                           "FIND ENGINE SPECS",
                                           "FIND HULL BLUEPRINTS",
                                           "DESTROY SEA DOOR CONTROL",
                                           "LOCATE AND BOARD U 4901",
                                           "ENGINE SPECS FOUND",
                                           "HULL BLUEPRINTS FOUND",
                                           "SEA DOOR CONTROL DESTROYED",
                                           "U 4901 BOARDED",
                                           "RADIO COORDINATES TO HMS BELFAST",
                                           "LOCK FINS TO DIVE SETTING",
                                           "DESTROY FIN CONTROLS",
                                           "BLOW BALLAST TO SURFACE BOAT",
                                           "FIND EXIT HATCH",
                                           "LOCATE CROWBAR",
                                           "DESTROY STUKA DIVE BOMBER",
                                           "OPEN HATCH TO ENTER FORT",
                                           "CROWBAR LOCATED",
                                           "STUKA DIVE BOMBER DESTROYED",
                                           "HATCH TO FORT OPENED",
                                           "SEND FALSE SOS",
                                           "FIND ORDERS FROM COL MULLER",
                                           "ACQUIRE KEY TO LOWER LEVELS",
                                           "FIND GAS MASK",
                                           "FALSE SOS SENT",
                                           "ORDERS FOUND",
                                           "KEY ACQUIRED",
                                           "GAS MASK FOUND",
                                           "SET CHARGES ON ALL AUXILIARY PIPES",
                                           "ACTIVATE GAS VALVE 1",
                                           "ACTIVATE GAS VALVE 2",
                                           "EXIT FORT",
                                           "1 OF 4 GENERATOR FUEL TANKS DESTROYED",
                                           "2 OF 4 GENERATOR FUEL TANKS DESTROYED",
                                           "3 OF 4 GENERATOR FUEL TANKS DESTROYED",
                                           "ALL GENERATOR FUEL TANKS DESTROYED",
                                           "CHARGE 1 SET",
                                           "CHARGE 2 SET",
                                           "CHARGE 3 SET",
                                           "CHARGE 4 SET",
                                           "ETHYLENE RELEASED",
                                           "SULFUR CHLORIDE RELEASED",
                                           "FORT EXITED",
                                           "STOP WATER FLOW IN CENTER PIPE",
                                           "ENTER HYDRO PLANT",
                                           "DESTROY ALL POWER RELAYS",
                                           "SHUT DOWN MAIN POWER GRID",
                                           "WATER FLOW STOPPED",
                                           "HYDRO PLANT ENTERED",
                                           "1 OF 6 POWER RELAYS DESTROYED",
                                           "2 OF 6 POWER RELAYS DESTROYED",
                                           "3 OF 6 POWER RELAYS DESTROYED",
                                           "4 OF 6 POWER RELAYS DESTROYED",
                                           "5 OF 6 POWER RELAYS DESTROYED",
                                           "ALL POWER RELAYS SHUT DOWN",
                                           "MAIN POWER GRID SHUT DOWN",
                                           "DISABLE ALL GENERATORS",
                                           "SHUT DOWN FLOW TO HEATING TANKS",
                                           "DESTROY ALL RESEARCH FILES",
                                           "LOCATE D2O OUTPUT REPORT",
                                           "LOCATE ELEVATOR",
                                           "GENERATOR 1 OF 3 SHUT DOWN",
                                           "GENERATOR 2 OF 3 SHUT DOWN",
                                           "ALL GENERATORS DISABLED",
                                           "FLOW TO HEATING TANKS SHUT DOWN",
                                           "1 OF 6 FILE CABINETS DESTROYED",
                                           "2 OF 6 FILE CABINETS DESTROYED",
                                           "3 OF 6 FILE CABINETS DESTROYED",
                                           "4 OF 6 FILE CABINETS DESTROYED",
                                           "5 OF 6 FILE CABINETS DESTROYED",
                                           "ALL RESEARCH FILES DESTROYED",
                                           "D2O OUTPUT REPORT FOUND",
                                           "ELEVATOR FOUND",
                                           "DIVERT HEAVY WATER VATS",
                                           "OPEN EMERGENCY RELEASE VALVE",
                                           "ACQUIRE DELIVERY SCHEDULE",
                                           "LOCATE GARAGE",
                                           "DISABLE TRUCK",
                                           "ALL HEAVY WATER VATS DIVERTED",
                                           "EMERGENCY RELEASE VALVE OPENED",
                                           "DELIVERY SCHEDULE ACQUIRED",
                                           "GARAGE LOCATED",
                                           "TRUCK DISABLED",
                                           "DISABLE BOTH TRUCKS",
                                           "SABOTAGE FERRY",
                                           "1 OF 2 TRUCKS DISABLED",
                                           "BOTH TRUCKS DISABLED",
                                           "FERRY SABOTAGED",
                                           "DESTROY GENERATOR FUEL",
                                           "LOCATE MINE ENTRANCE",
                                           "GENERATOR FUEL DESTROYED",
                                           "MINE ENTRANCE LOCATED",
                                           "ACQUIRE ELEVATOR KEY",
                                           "ELIMINATE 8 SS DEMO SQUAD MEMBERS",
                                           "ELEVATOR KEY ACQUIRED",
                                           "SS DEMO SQUAD NEUTRALIZED",
                                           "ELEVATOR LOCATED",
                                           "FIND SNIPER RIFLE",
                                           "FIND THE UNDERCOVER OSS NOTEBOOK",
                                           "ELIMINATE COMMANDANT SCHMITT",
                                           "SNIPER RIFLE FOUND",
                                           "OSS NOTEBOOK FOUND",
                                           "COMMANDANT SCHMITT ELIMINATED",
                                           "ESCAPE CASTLE COLDITZ",
                                           "ESCAPE SUCCESSFUL",
                                           "FIND V1 TARGET LIST",
                                           "OPEN BLAST DOORS",
                                           "DESTROY ALL ONSITE BUZZ BOMBS",
                                           "DESTROY V1 LAUNCH CONTROL SYSTEM",
                                           "V1 TARGET LIST FOUND",
                                           "BLAST DOORS OPEN",
                                           "1 V1 OF 6 BUZZ BOMB DESTROYED",
                                           "2 V1 OF 6 BUZZ BOMBS DESTROYED",
                                           "3 V1 OF 6 BUZZ BOMBS DESTROYED",
                                           "4 V1 OF 6 BUZZ BOMBS DESTROYED",
                                           "5 V1 OF 6 BUZZ BOMBS DESTROYED",
                                           "ALL BUZZ BOMBS DESTROYED",
                                           "V1 LAUNCH CONTROL SYSTEM DESTROYED",
                                           "FIND SCIENTIST ROSTER",
                                           "ACQUIRE V2 SCHEMATICS",
                                           "ACQUIRE V2 TRANSPORT MANIFEST",
                                           "GAIN ACCESS TO GUIDANCE LAB",
                                           "SABOTAGE GYRO GUIDANCE SYSTEM",
                                           "SCIENTIST ROSTER FOUND",
                                           "V2 SCHEMATICS ACQUIRED",
                                           "TRANSPORT MANIFEST ACQUIRED",
                                           "GUIDANCE LAB ENTERED",
                                           "LOCATE AND ENTER LAUNCH GANTRY",
                                           "LAUNCH GANTRY ENTERED",
                                           "LAUNCH SABOTAGED V2",
                                           "SABOTAGED V2 LAUNCHED",
                                           "NEUTRALIZE GESTAPO THREAT",
                                           "DESTROY RADIO TRANSMITTER",
                                           "LOCATE MAQUIS HIDEOUT",
                                           "GESTAPO THREAT NEUTRALIZED",
                                           "ALL GESTAPO NEUTRALIZED",
                                           "RADIO TRANSMITTER DESTROYED",
                                           "MAQUIS HIDEOUT LOCATED",
                                           "ACQUIRE G3 ATTACHE CASE",
                                           "LOCATE MAQUIS WEAPON CACHE",
                                           "EXIT SEWER",
                                           "ATTACHE CASE ACQUIRED",
                                           "WEAPON CACHE LOCATED",
                                           "SEWER EXIT LOCATED",
                                           "COORDINATES TRANSMITTED",
                                           "FINS LOCKED",
                                           "FIN CONTROLS DESTROYED",
                                           "BALLAST RELEASED",
                                           "BOAT EXITED",
                                           "DISABLE ALL FORT DEFENSES",
                                           "ALL FORT DEFENSES DISABLED",
                                           "RAIL TUNNEL FOUND",
                                           "FIND LAUNCH AREA",
                                           "GUIDANCE SYSTEM SABOTAGED",
                                           "LAUNCH AREA FOUND",
                                           "1 OF 4 VATS DIVERTED",
                                           "2 OF 4 VATS DIVERTED",
                                           "3 OF 4 VATS DIVERTED",
                                           "THIS DOOR IS LOCKED",
                                           "ALL GESTAPO NEUTRALIZED",
                                           "BONUS SAVE ART OBJECTS",
                                           "6 OF 7 POWER RELAYS SHUT DOWN",
                                           "75 PERCENT OF ARTWORK LOST",
                                           "50 PERCENT OF ARTWORK LOST",
                                           "25 PERCENT OF ARTWORK LOST",
                                           "ALL ARTWORK SAVED",
                                           "REQUIRES AUSWEIS BLAU \"ID BLUE\"",
                                           "REQUIRES AUSWEIS ROT \"ID RED\"",
                                           "REQUIRES AUSWEIS GLEB \"ID YELLOW\"",
                                           "GAIN ACCESS TO PROMENADE",
                                           "ACQUIRED GENERAL PASS",
                                           "FIND 2 WRENCHES",
                                           "1 WRENCH FOUND",
                                           "ALL WRENCHES FOUND",
                                           "JAM ENGINE",
                                           "ENGINE JAMMED",
                                           "ALL ENGINES JAMMED",
                                           "ALL OIL DUMPED",
                                           "ACQUIRE KEYS TO CARGO HOLD",
                                           "CARGO HOLD KEYS FOUND",
                                           "HALF OF OIL DUMPED",
                                           "FIND WRENCH",
                                           "FOUND WRENCH",
                                           "GAINED ACCESS TO BRIDGE",
                                           "GAINED ACCESS TO ENGINEERING",
                                           "GAINED ACCESS TO PROMENADE",
                                           "END OF LEVEL LOCATED",
                                           "WARNING! NOT ALL OBJECTIVES MET!",
                                           "DISABLE POWER STATION",
                                           "POWER STATION DISABLED",
                                           "1 0F 2 HEATING TANKS SHUT DOWN",
                                           "RECOVER DAHOOD MANUSCRIPT",
                                           "DAHOOD MANUSCRIPT RECOVERED",
                                           "HALF OF DEMO SQUAD NEUTRALIZED",
                                           "LOCATE EMERGENCY HATCH",
                                           "EMERGENCY HATCH LOCATED",
                                           "FIND LAUNCH GANTRY",
                                           "LAUNCH GANTRY FOUND",
                                           "PRESS ACTION BUTTON TO OPEN",
                                           "NEW OBJECTIVE ADDED",
                                           "EXIT HATCH FOUND",
                                           "GYRO GUIDANCE SYSTEM SABOTAGED",
                                           "FIND ENTRANCE TO SUBLEVEL 1",
                                           "ENTRANCE TO SUBLEVEL 1 FOUND",
                                           "PRESS ACTION BUTTON TO OPEN DOOR",
                                           "PRESS ACTION BUTTON TO JAM ENGINE",
                                           "PRESS ACTION BUTTON TO OPEN CARGO DOOR",
                                           "THE CARGO DOOR IS LOCKED",
                                           "HALF OF GESTAPO THREAT NEUTRALIZED"};
    if (id >= sizeof(messages) / sizeof(messages[0]))
        return NULL;
    return messages[id];
}

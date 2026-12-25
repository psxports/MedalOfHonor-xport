#include "batch.h"
#include "xport_trace.h"

uint32 sub_80045CA0(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 explicit_point, uint32 first_parameter, uint32 second_parameter, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 state)
{
    FUNCTION_MARKER(0x80045CA0u, "LEVEL.BIN");
    return rocket_create_point_refs_native(owner, first_bone, second_bone, xport_guest_ref(explicit_point),
        first_parameter, second_parameter, timed, kind, object_flags, role_flags, state);
}

uint32 rocket_create_point_refs_native(uint32 owner, uint32 first_bone, uint32 second_bone, XportMemoryRef explicit_point, uint32 first_parameter, uint32 second_parameter, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 state)
{
    uint32 object, data, flags, role, x, y, z;
    object = projectile_create_point_refs_native(owner, kind, 0x9EED43D5u, 0xC80000u, first_bone, second_bone,
        explicit_point, 0x20u, 0x1E0000u, 30u, 0xB64u, 0u, first_parameter, second_parameter,
        timed, object_flags, role_flags, state);
    if (!object) return 0u;
    data = r_u32(object + 0x388u);
    w_u32(data, data + 0x90u);
    w_u32(object + 0x37Cu, 0x80043AD4u);
    flags = r_u32(object + 0xCu);
    role = r_u32(object + 0x10u);
    w_u32(object + 0xCu, flags | 0x4000000u);
    w_u32(object + 0x10u, role | 4u);
    w_u16(data + 0x38u, 0x130u);
    x = r_s16(object + 0x21Au);
    y = (sint16)(r_s16(object + 0x21Eu) - 25);
    z = r_s16(object + 0x222u);
    sub_8006E8D8(r_u32(data), 2u, 100u, 1u, 0u, 3u, 3u, x, y, z, 12u, 20u, 12u,
        5u, 5u, 5u, 0x50000u, 0x190000u, 6u, 8u, 0u, 0xFFFFE000u, 0u, 0x50000u,
        0x230000u, 0u, 0u, 1u, 2u, 40u);
    sub_80070704(r_u32(data), 0x278u, 0x1ECu, 31u, 19u, 400u, 0x1F5u, 2u);
    if ((r_u32(owner + 0xCu) & 1u) && (player_progress.active_cheats & 0x20u))
        w_u16(data + 0x38u, r_u16(data + 0x38u) | 0xA40u);
    level_sub_8003F454(object, 0u, 1u, 0u);
    w_u8(0x800AA188u, 180u);
    w_u8(0x800AA189u, 160u);
    w_u8(0x800AA18Au, 16u);
    w_u16(0x800AA18Cu, 500u);
    w_u32(0x800AA190u, 250000u);
    w_u32(0x8009D650u, object);
    return object;
}

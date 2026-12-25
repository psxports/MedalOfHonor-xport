#ifndef GAME_LEVEL2P_SIGNATURES_H
#define GAME_LEVEL2P_SIGNATURES_H

#include "game_draft_signatures.h"
#include "xport_trace.h"

void level2p_sub_80049D88(void);
uint32 level2p_sub_80049E24(void);
void sub_8005367C(uint32 value);
uint32 sub_8005A974(uint32 index, uint32 object);
void level2p_sub_8005C828(void);
void level2p_sub_8005C830(void);
void level2p_sub_8005CBA8(void);
void sub_8005D788(void);
void sub_8005F9D4(uint32 object, uint32 property);
void sub_8005FC2C(uint32 object, uint32 property);
void level2p_sub_80066C08(void);
void level2p_sub_800684D4(uint32 object, uint32 first, uint32 second, uint32 third);
uint32 level2p_sub_80068974(uint32 value);
uint32 level2p_sub_80068A40(uint32 unused, uint32 low, uint32 high);
uint32 sub_80068A50(uint32 object);
void level2p_sub_80068A5C(uint32 object);
void level2p_sub_80068E58(uint32 object);
void level2p_sub_8006A9C4(uint32 object, uint32 first, uint32 second, uint32 third);
void level2p_sub_8006F44C(uint32 object);
void level2p_sub_80085F78(void);
void level2p_sub_800864D8(void);
uint32 level2p_sub_80087870(void);
void level2p_sub_80089E74(void);
void level2p_sub_80089E7C(void);
uint32 level2p_sub_80089E84(void);
void level2p_sub_80089E8C(void);
uint32 level2p_sub_8008AFF4(uint32 object);
void sub_8008BCC4(void);
void sub_8008BCCC(void);
void level2p_sub_8008BCD4(void);
void sub_80060010(uint32 object, uint32 property);
void sub_80060630(uint32 object, uint32 property);
void sub_800609E8(uint32 object, uint32 property);
void sub_80060C6C(uint32 object, uint32 property);
void sub_8006107C(uint32 owner, uint32 instance, uint32 property);

uint32 sub_8005309C(uint32 owner, uint32 instance, uint32 category);
uint32 sub_8005311C(uint32 left_owner, uint32 left_instance, uint32 right_owner, uint32 right_instance, uint32 category);
void level2p_sub_8005F984(void);
void sub_8005F9A0(uint32 format, ...);
uint32 sub_8005F9B8(uint32 object);
uint32 sub_80061148(uint32 owner, uint32 instance, uint32 offset);
uint32 sub_80061174(uint32 owner, uint32 instance);
void sub_8006123C(uint32 flags, uint32 object);
uint32 sub_80061250(void);
void sub_800613D4(void);
uint32 sub_80061410(uint32 event, uint32 owner, uint32 instance, uint32 payload);
uint32 sub_80061430(void);
uint32 sub_8006145C(void);
uint32 sub_800614FC(void);
void sub_800615E4(uint32 owner, uint32 instance, uint32 event);
#define level2p_sub_800615E4 sub_800615E4
void sub_80061700(uint32 owner, uint32 instance);
void sub_80061740(uint32 owner, uint32 instance);
uint32 sub_800618D4(void);
void sub_800619A0(void);
uint32 sub_800619D8(void);
void sub_80061A5C(uint32 entry);
uint32 sub_80061FE4(uint32 event, uint32 owner, uint32 instance, uint32 payload, uint32 receiver);
uint32 sub_8006222C(uint32 registration, uint32 owner, uint32 instance, uint32 sender, uint32 event);
void sub_80062424(uint32 message);
#define level2p_sub_80062424 sub_80062424
uint32 sub_800645E0(uint32 offset, uint32 alignment);
uint32 sub_8006460C(uint32 index, uint32 handlers);
uint32 sub_800652C8(uint32 message);
uint32 level2p_sub_80068A04(uint32 destination, uint32 source);
uint32 sub_80068A64(uint32 handle);

void sub_80064658(uint32 context, uint32 handlers, uint32 handler_id);
void level2p_sub_80064858(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80064A34(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80064AAC(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80064B4C(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80064BB8(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80064C10(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80064C58(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80064CCC(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80064E08(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80064E48(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80064EA0(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80064F30(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80064F88(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80064FC8(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80065008(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80065070(uint32 context, uint32 handlers, uint32 handler_id);
void sub_800650B0(uint32 context, uint32 handlers, uint32 handler_id);
void sub_80065108(uint32 context, uint32 handlers, uint32 handler_id);
void sub_8006517C(uint32 context, uint32 handlers, uint32 handler_id);
void sub_8006520C(uint32 context, uint32 handlers, uint32 handler_id);
uint32 sub_80061A70(uint32 event, uint32 owner, uint32 instance, uint32 filter, uint32 other_owner, uint32 other_instance, uint32 category, uint32 code, uint32 handler_id);
uint32 sub_80061D58(uint32 event, uint32 owner, uint32 instance, uint32 filter, uint32 other_owner, uint32 other_instance, uint32 category);
void sub_800529C8(uint32 instance);
void sub_800529FC(uint32 owner);
void level2p_sub_80052A1C(uint32 command, uint32 value);
void sub_80052A94(uint32 owner, uint32 instance, uint32 command);
uint32 sub_80052F54(uint32 owner, uint32 unused, uint32 command, uint32 choice, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8, uint32 parameter9);
void sub_80052FC4(uint32 channel);
void sub_80052FE4(uint32 unused_instance, uint32 unused_owner, uint32 text_id);
uint32 sub_80053274(uint32 owner, uint32 instance, uint32 selector);
void sub_800532AC(uint32 id, uint32 text_id);
void sub_8005338C(uint32 id);
void sub_80053430(uint32 id);
void sub_8005348C(uint32 id);
void sub_800534AC(uint32 first, uint32 second);
uint32 sub_800534CC(uint32 id);
void level2p_sub_8006F390(uint32 instance);
void level2p_sub_80066C64(uint32 owner);
void multiplayer_stop_voice(uint32 channel);
void multiplayer_advance_face_animation(uint32 id);
void multiplayer_set_face_frame(uint32 first, uint32 second);
uint32 level2p_sub_8006EDF8(void);
void level2p_sub_80066BA8(uint32 owner);
uint32 sub_8005ABFC(uint32 text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 parameter7, uint32 parameter8, uint32 parameter9, uint32 parameter10, uint32 output);
uint32 sub_80050C78(uint32 parameter1, uint32 parameter2, uint32 parameter3, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8, uint32 parameter9, uint32 parameter10);

uint32 sub_80053528(uint32 owner);
uint32 sub_80053534(uint32 owner);

uint32 level2p_sub_8006EFEC(uint32 table, uint32 instance);

uint32 level2p_sub_8006F080(uint32 table, uint32 instance);

void level2p_sub_8006F21C(uint32 instance);

void multiplayer_detach_object_voices(uint32 owner);

void level2p_sub_80066C10(uint32 owner);

void level2p_sub_80068C08(uint32 owner);

uint32 level2p_sub_8006EC30(uint32 kind);

void sub_8005A1B8(uint32 owner, uint32 field, uint32 value);

struct TSP_ANIMATION;
void multiplayer_apply_face_frame(const struct TSP_ANIMATION *entry, uint32 group);

sint32 multiplayer_find_free_voice(void);

void multiplayer_pan_voice(uint32 channel, sint16 *left_out, sint16 *right_out, sint32 mode);

void multiplayer_start_sample(uint32 bank, uint32 choice, uint32 channel, uint32 left, uint32 right, uint32 parameter6, uint32 parameter7);

uint32 level2p_sub_80066934(uint32 kind, uint32 size, uint32 id, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8);

uint32 level2p_sub_80065BF8(uint32 id);

uint32 level2p_sub_8006654C(uint32 destination, uint32 id, uint32 kind, uint32 mode);

void sub_8004D8D4(uint32 owner);

void sub_8006591C(uint32 owner);

void level2p_sub_8004DFBC(uint32 owner);

uint32 sub_80068A50(uint32 owner);

uint32 level2p_sub_80065BB8(uint32 index);


uint32 level2p_sub_800688DC(uint32 data, uint32 instance);

void level2p_sub_8006EE70(uint32 owner, uint32 instance);

uint32 level2p_sub_800828C0(uint32 instance, uint32 data, uint32 id);

void level2p_sub_80069AF0(uint32 data, uint32 parameter2, uint32 parameter3, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8, uint32 parameter9, uint32 parameter10, uint32 parameter11, uint32 parameter12, uint32 parameter13, uint32 parameter14, uint32 parameter15, uint32 parameter16, uint32 parameter17, uint32 parameter18, uint32 parameter19, uint32 parameter20, uint32 parameter21, uint32 parameter22, uint32 parameter23, uint32 parameter24, uint32 parameter25, uint32 parameter26, uint32 parameter27, uint32 parameter28, uint32 parameter29, uint32 parameter30);

void level2p_sub_8006B91C(uint32 data, uint32 parameter2, uint32 parameter3, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8);

void multiplayer_relative_sound_position(uint32 owner, const uint16 *position, sint16 *output);

sint32 level2p_sub_80042D90(sint32 distance, sint32 mode);

uint32 level2p_sub_8005CA84(uint32 instance, uint32 data);

uint32 level2p_sub_8003F764(uint32 owner, uint32 animation, uint32 enabled, uint32 mode);

void level2p_sub_8003FC00(uint32 owner);

void level2p_sub_80068AE8(uint32 owner, uint32 value);

void level2p_sub_800666C4(uint32 owner);

uint32 level2p_sub_80065C9C(uint32 destination, uint32 data, uint32 parameter, uint32 owner);


uint32 level2p_sub_80068A40(uint32 unused, uint32 index, uint32 generation);

void sub_8005A940(uint32 owner);

uint32 sub_8005AAA4(uint32 instance, uint32 data);

void sub_8005AA78(uint32 owner);

void sub_8006543C(uint32 owner);

void sub_800653D8(uint32 owner);

void level2p_sub_8004B2AC(uint32 owner, uint32 lower, uint32 upper, uint32 padding);

uint32 level2p_sub_8003FF0C(uint32 owner);

void level2p_sub_800665BC(uint32 model, uint32 owner, uint32 mode);

void sub_80088FA8(uint32 allocation, uint32 kind);

uint32 sub_8004E288(uint32 player, uint32 mask, uint32 edge, uint32 inverted);

uint32 sub_8005A9C8(uint32 cursor, uint32 owner, uint32 state, uint32 model_state, uint32 parameter5, uint32 stream);

void level2p_sub_8003F508(uint32 owner);

void sub_8004D148(uint32 owner, uint32 mask, sint32 kind, sint32 radius, sint32 power);

void level2p_sub_8006F44C(uint32 owner);

void level2p_sub_800824D4(uint32 kind, uint32 index_out, uint32 id_out);

void sub_8008BB44(uint32 position, uint32 rotation, uint32 scale, uint32 output);

uint32 level2p_sub_8008C5E4(uint32 owner, uint32 bone, uint32 output, uint32 offset, uint32 matrix);

void level2p_sub_8004DA08(uint32 owner, uint32 model, uint32 matrix, uint32 records, uint32 count, uint32 attached);

uint32 level2p_sub_8005BDE4(uint32 owner, uint32 output);

uint32 level2p_sub_8008BCF0(uint32 owner, uint32 model, uint32 bone, uint32 output, uint32 parameter5, uint32 parameter6);

sint32 level2p_sub_8005BD4C(uint32 owner, uint32 output);

sint32 level2p_sub_8005BBFC(uint32 position, uint32 surface_out, uint32 data_out);

void sub_8005B490(void);

uint32 sub_8005B504(uint32 x, uint32 z, uint32 group);

uint32 sub_8005BAA8(uint32 position, uint32 surface_out, uint32 data_out);

uint32 sub_8005B9A4(uint32 position, uint32 surface_out, uint32 index_out);

uint32 sub_8005B810(uint32 position, uint32 faces, uint32 indices, uint32 count, uint32 index_out);

uint32 sub_8005B570(uint32 position, uint32 face);

sint32 sub_8005B73C(uint32 face, uint32 position);

void sub_80065698(uint32 owner, uint32 draw);

void level2p_sub_800804C8(uint32 owner);

void level2p_sub_80080508(uint32 owner);

void level2p_sub_800807DC(uint32 owner, uint32 data);

void sub_8008561C(uint32 owner);

void level2p_sub_800855FC(uint32 owner, uint32 model);

uint32 level2p_sub_8008CC6C(uint32 owner);

void level2p_sub_8007CED8(uint32 owner, uint32 model);

void sub_80065630(uint32 owner);

void level2p_sub_800684E4(uint32 owner, uint32 draw, uint32 mode);

sint32 level2p_sub_8003F140(uint32 position, uint32 surface_output, uint32 mode, uint32 normal_output, uint32 flag1, uint32 flag2);

void level2p_sub_80084610(uint32 owner, uint32 model);

uint32 level2p_sub_8008C840(uint32 minimum, uint32 maximum);

void level2p_sub_80083774(uint32 first, uint32 second, uint32 output, uint32 count);

uint32 level2p_sub_800838F4(uint32 model, uint32 animation, uint32 frame, uint32 output);

void level2p_sub_80085658(uint32 first, uint32 second, uint32 output, uint32 count);


uint32 level2p_sub_80083794(uint32 source, uint32 output, uint32 count);

void sub_8008BA7C(uint32 owner);


uint32 sub_8007FB10(uint32 model, uint32 draw1, uint32 draw2, uint32 mode);

void level2p_sub_8003EF14(void);

uint32 level2p_sub_8003EF88(sint32 x, sint32 z, uint32 index);

sint32 level2p_sub_8003EC18(uint32 position, uint32 surface, uint32 mode, uint32 info, uint32 flag1, uint32 flag2);

sint32 level2p_sub_8003DEE0(uint32 position, uint32 surface, uint32 index_output, uint32 flags);

sint32 level2p_sub_8003DDCC(uint32 position, uint32 surface, uint32 index_output, uint32 flags);

sint32 level2p_sub_8003DC48(uint32 position, uint32 faces, uint32 indices, sint16 count, uint32 index_output, uint32 flag1, uint32 flag2);

uint32 level2p_sub_8003D9A8(uint32 position, uint32 face);

sint32 level2p_sub_8003DB74(uint32 face, uint32 position);

uint32 sub_800802E8(uint32 model, uint32 draw, uint32 index);

uint32 sub_8007FF88(uint32 model, uint32 draw, uint32 index, uint32 mode);

uint32 sub_8007F31C(uint32 model, uint32 ordering, uint32 index, uint32 pass, sint32 *depth);

uint32 sub_8007DE4C(uint32 model, uint32 ordering, uint32 index, uint32 pass, sint32 *depth, uint32 temporary);

uint32 sub_8007E414(uint32 model, uint32 ordering, uint32 index, uint32 temporary);

uint32 sub_8007EB04(uint32 model, uint32 ordering, uint32 index, uint32 temporary);

uint32 sub_8005365C(uint32 kind, uint32 *limit_output);

void sub_8005367C(uint32 cursor);

void sub_800836C0(uint32 model, uint32 format, uint32 source, uint32 output);

uint32 sub_8007DAC0(uint32 model, sint32 *minimum_output, uint32 temporary);

uint32 level2p_sub_8003DF20(uint32 context);

uint32 level2p_sub_8003E700(uint32 start, uint32 end, uint32 normal, uint32 point, uint32 fraction_output, uint32 hit, uint32 flags);


uint32 level2p_sub_8003EE54(uint32 source);

uint32 level2p_sub_8003EFF4(uint32 start, uint32 end, uint32 index);

uint32 level2p_sub_8003F4C8(uint32 source, uint32 index);

sint32 level2p_sub_8003FA98(uint32 owner);

sint32 level2p_sub_8003FB68(uint32 owner, uint32 target);

uint32 level2p_sub_800402B4(uint32 owner);




void sub_8005A1B8(uint32 owner, uint32 property, uint32 value);


void level2p_sub_80041104(uint32 owner);

void multiplayer_initialize_audio(void);

void level2p_sub_800416A8(void);

void multiplayer_reset_sample_banks(void);

void multiplayer_release_sample_bank(uint32 index);

void multiplayer_reset_bank_slots(void);

void multiplayer_reserve_music_blocks(void);

uint32 multiplayer_upload_sample_bank(const uint8 *vab, uint32 bytes, uint32 slot);

uint32 multiplayer_sample_pitch(uint32 sample, uint32 programs, const uint8 *header);

void multiplayer_update_voices(void);

uint32 multiplayer_restart_voice(uint32 bank, uint32 choice, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 parameter8, uint32 repeat, uint32 channel, uint32 mode);

void multiplayer_queue_voice_stop(uint32 channel, uint32 *mask);

void multiplayer_fade_object_voices(uint32 owner, uint32 fade);

void level2p_sub_8004285C(uint32 delay, uint32 choice, uint32 kind, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 repeat, uint32 mode, uint32 parameter11, uint32 parameter12);

void level2p_sub_8004294C(void);

void level2p_sub_80042BC4(void);

void level2p_sub_800433C4(uint32 owner, uint32 index, uint32 amount);

void level2p_sub_800434E8(uint32 owner);


void level2p_sub_80046AF8(uint32 output, sint32 number, uint32 offset, uint32 width);

void level2p_sub_80046BE4(uint32 owner);

uint32 level2p_sub_8006B804(uint32 position, uint32 rotation, uint32 scale, uint32 first_color, uint32 second_color);

uint32 level2p_sub_8006B4F8(uint32 x, uint32 y, uint32 z, uint32 direction, uint32 red, uint32 green, uint32 blue, uint32 parameter8, uint32 parameter9, uint32 parameter10, sint32 count, uint32 mode);

uint32 level2p_sub_800441E0(uint32 owner, uint32 parameter2, uint32 target, uint32 index);

uint32 level2p_sub_800443BC(uint32 owner, uint32 parameter2, uint32 target, uint32 parameter4);

uint32 level2p_sub_8004CC0C(uint32 owner, uint32 parameter2, uint32 target, uint32 parameter4);


void level2p_sub_8004B60C(uint32 owner, uint32 damage, uint32 target);

void level2p_sub_8004B21C(uint32 target);

void level2p_sub_8007D310(uint32 player, uint32 change);

void level2p_sub_8007D3EC(uint32 player);

void level2p_sub_8005F760(void);

void level2p_sub_8007D0A4(uint32 player, uint32 data);

uint32 level2p_sub_80087824(uint32 index);

void level2p_sub_8007D5E4(void);

void sub_8005AF7C(uint32 tag);

void sub_8005AF10(uint32 index);

void level2p_sub_800444C8(uint32 owner);

uint32 sub_800517E8(uint32 owner, uint32 target);

uint32 sub_800552C8(uint32 owner, uint32 first_mask, uint32 second_mask);

uint32 sub_800548C4(uint32 vector);

uint32 sub_800548B0(uint32 value);

void level2p_sub_80044818(uint32 owner);

uint32 level2p_sub_80069CD8(uint32 owner);

void level2p_sub_80044CD4(uint32 owner, uint32 context);

void level2p_sub_80044EB4(uint32 owner, uint32 context);

void level2p_sub_80044FA4(uint32 owner);

void level2p_sub_800450D8(uint32 origin, uint32 target, uint32 output, sint32 height);

void level2p_sub_800451CC(uint32 owner, uint32 output, uint32 first_bone, uint32 second_bone, uint32 model, uint32 first_parameter, uint32 second_parameter, uint32 first_output, uint32 second_output);

void level2p_sub_800452B0(uint32 owner, uint32 output);

void level2p_sub_800466FC(uint32 owner, uint32 context);

uint32 level2p_sub_8008C61C(uint32 model, uint32 bone, uint32 output);

void level2p_sub_80045444(uint32 owner, uint32 moving);

void level2p_sub_80045520(uint32 owner, uint32 output);

void level2p_sub_80045544(uint32 owner, uint32 origin, uint32 output);

sint32 level2p_sub_8006883C(uint32 origin, uint32 target);

void level2p_sub_800452D0(uint32 owner, uint32 origin, uint32 output, uint32 explicit_point, uint32 model, uint32 first_point, uint32 second_point);

void level2p_sub_80045570(uint32 owner, uint32 moving, uint32 first_bone, uint32 second_bone, uint32 explicit_point, uint32 model, uint32 first_parameter, uint32 second_parameter, uint32 timed);

uint32 level2p_sub_80045718(uint32 owner, uint32 kind, uint32 model, uint32 speed, uint32 first_bone, uint32 second_bone, uint32 explicit_point, uint32 parameter8, uint32 damage, uint32 duration, uint32 extra_bytes, uint32 draw_model, uint32 first_parameter, uint32 second_parameter, uint32 timed, uint32 object_flags, uint32 role_flags, uint32 state);

void level2p_sub_80045B1C(uint32 owner, uint32 red, uint32 green, uint32 blue, uint32 end_red, uint32 end_green, uint32 end_blue);

void level2p_sub_80066BC8(uint32 owner);

uint32 level2p_sub_80045BF8(uint32 owner, uint32 model, uint32 first_bone, uint32 second_bone, uint32 timer, uint32 speed, uint32 explicit_point, uint32 first_parameter, uint32 second_parameter);

uint32 level2p_sub_80045E68(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 explicit_point, uint32 model, uint32 first_parameter, uint32 second_parameter, uint32 damage, uint32 spread, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 state);

uint32 level2p_sub_8004609C(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 explicit_point, uint32 first_parameter, uint32 second_parameter, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 state);

uint32 level2p_sub_80046318(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 explicit_point, uint32 model, uint32 first_parameter, uint32 second_parameter, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 state);

uint32 level2p_sub_80046500(uint32 owner);

void level2p_sub_8004696C(uint32 owner);

void level2p_sub_80046C6C(uint32 owner);

void level2p_sub_80046DD8(void);

void level2p_sub_80046E80(uint32 owner, uint32 x, uint32 y, uint32 z);

void level2p_sub_80046E98(uint32 owner, uint32 first, uint32 second);

void level2p_sub_80046EAC(uint32 state);

void level2p_sub_800470FC(uint32 destination, uint32 owner);

void level2p_sub_80047678(uint32 owner);

void level2p_sub_8008B000(uint32 allocation, uint32 mode);

void level2p_sub_8008B250(uint32 allocation, uint32 mode);

void level2p_sub_80047DC8(uint32 owner);

void level2p_sub_80047E10(uint32 state);

uint32 level2p_sub_8008B1E8(uint32 allocation);

void level2p_sub_80047EC8(uint32 owner);

uint32 level2p_sub_80048038(void);

void level2p_sub_8004819C(uint32 owner, uint32 target);

void level2p_sub_80048B98(uint32 owner, uint32 target);

void level2p_sub_80047BA0(uint32 owner);

void level2p_sub_800497AC(uint32 owner, uint32 target, uint32 offset);

void level2p_sub_800498D0(uint32 view, uint32 owner);

void level2p_sub_8008AEC8(uint32 input, uint32 output);

void level2p_sub_8008B804(uint32 plane);

void level2p_sub_8008B028(uint32 output, uint32 first_point, uint32 origin, uint32 second_point);

void level2p_sub_8008B2CC(uint32 view);

void level2p_sub_80049B20(uint32 owner);

void multiplayer_read_stream(uint32 sector, uint32 count, uint32 slot);

void multiplayer_continue_stream(void);

void multiplayer_initialize_files(void);

void multiplayer_refill_music(uint32 slot, uint32 count);

uint32 level2p_sub_80049E2C(uint32 output, uint32 input);


uint8 *multiplayer_begin_stream(uint32 filename, uint32 slot, uint32 count, uint8 *buffer);

void multiplayer_wait_for_read(void);


uint32 multiplayer_load_cached_file(uint32 filename, uint32 size_output, uint32 supplied_buffer);

uint32 level2p_sub_8004ACE8(XportMemoryRef header, uint32 count_out);

uint32 level2p_sub_8004AD5C(uint32 filename, uint32 selected);

void level2p_sub_8004B01C(void);

void level2p_sub_8004B180(uint32 owner);

void level2p_sub_8004B820(uint32 owner, uint32 input, uint32 output);

void level2p_sub_8004B8F8(uint32 owner, uint32 first, uint32 first_output, uint32 second, uint32 second_output, uint32 third, uint32 third_output);





uint32 sub_8004F0BC(uint32 vector, uint32 output);

uint32 sub_8004F37C(uint32 vector);


void sub_8004EBE8(uint32 first_radius, uint32 second_radius, uint32 vector);

void sub_8004ED84(uint32 first_radius, uint32 second_radius, uint32 vector);

void sub_8004EF20(uint32 first_radius, uint32 second_radius, uint32 vector);

uint32 sub_8004F500(uint32 x, uint32 y, uint32 width, uint32 height, uint32 border, uint32 red, uint32 green, uint32 blue, uint32 count, uint32 blend, uint32 mask);

void sub_8004F664(uint32 owner, uint32 channel);

void sub_8004F900(uint32 index);

void sub_8004F928(uint32 index, uint32 x, uint32 y);

void sub_8004FB74(uint32 index, uint32 width, uint32 height);

void sub_8004FF84(uint32 index, uint32 red, uint32 green, uint32 blue);

void sub_800501F0(uint32 owner);

uint32 sub_800504E0(void);

uint32 sub_80050528(uint32 flags, uint32 delay, uint32 duration, uint32 hold, uint32 red, uint32 green, uint32 blue, uint32 target_red, uint32 target_green, uint32 target_blue, uint32 rectangle);

void sub_80050A08(uint32 owner);

void sub_800503D8(uint32 owner, uint32 view);

void sub_80050B9C(uint32 owner, uint32 view);

void sub_80050FA8(uint32 display, uint32 unused, uint32 height_value);

void sub_80050FCC(uint32 display, uint32 x, uint32 y);

void sub_80051120(uint32 display, uint32 width, uint32 height, uint32 distance);

void sub_80051240(uint32 display, uint32 edge);

void sub_8005154C(void);

void sub_800515A4(void);

void sub_800515F0(uint32 owner, uint32 buffer);

void sub_8005173C(void);

void sub_80053614(uint32 buffer);

void level2p_sub_8008CE50(void);

void level2p_sub_8008CD00(void);

void level2p_sub_8008CDBC(void);

uint32 level2p_sub_8006F2D0(void);

void level2p_sub_8006F368(void);

void level2p_sub_80068C40(void);

void multiplayer_update_compartments(void);

uint32 multiplayer_has_compartment(uint32 resource);

void multiplayer_find_missing_compartments(void);

uint32 multiplayer_compartment_not_requested(uint32 resource);

void multiplayer_find_replaceable_compartments(void);

void level2p_sub_8008AE58(uint32 index);

void level2p_sub_8008AC7C(uint32 filename, uint32 index);

void sub_8005134C(void);

void sub_8005F45C(void);

void level2p_sub_800677FC(uint32 view, uint32 object);

void level2p_sub_8007CE34(uint32 owner, uint32 view);

void level2p_sub_8005C624(uint32 owner);

uint32 sub_8005B1DC(uint32 ordering_table, uint32 buffer, uint32 channel);

uint32 level2p_sub_8006888C(uint32 owner, uint32 other);

uint32 level2p_sub_8005C1A8(uint32 owner, uint32 channel, uint32 ordering_table, uint32 buffer);

void sub_80051E2C(uint32 owner, uint32 other);

void sub_80051840(uint32 owner, uint32 model, uint32 attachment, uint32 bone);

void sub_80051F80(uint32 owner, uint32 target, uint32 kind, uint32 model);

void sub_80053548(void);

void sub_80053688(void);

void multiplayer_clear_compartment(uint32 index);

void multiplayer_clear_file_cache(void);

void multiplayer_release_compartments(uint32 owner);

void sub_800536A8(uint32 owner, uint32 view);

void level2p_sub_8008A560(uint32 packet, uint32 u, uint32 v, uint32 width, uint32 height, uint32 clut_x, uint32 clut_y);

void level2p_sub_8008A62C(void);

uint32 level2p_sub_8008A440(uint32 resource, uint32 ordering_table, uint32 buffer, uint32 index);

void multiplayer_load_initial_compartments(void);

void level2p_sub_8008ADB4(uint32 filename, uint32 index);

uint32 level2p_sub_8008AA78(uint32 state, uint32 index);

void multiplayer_load_face_animations(uint32 data, uint32 offset, uint32 count, uint32 index);

void multiplayer_clear_face_animations(uint32 index);



uint32 level2p_sub_80088818(uint32 cursor, uint32 limit, uint32 resource, uint32 ordering_table, uint32 index);

uint32 multiplayer_create_compartments(void);

void multiplayer_reset_compartment_request(void);

void level2p_sub_80053DD0(uint32 value);

void multiplayer_reset_face_animations(void);

uint32 sub_80054510(uint32 owner, uint32 point, uint32 angle_output);

uint32 sub_80054718(uint32 owner, uint32 target, uint32 limit);

uint32 sub_80054850(uint32 angle);

uint32 level2p_sub_80054948(uint32 owner);

uint32 level2p_sub_8007D038(uint32 owner);


uint32 sub_80054EB0(uint32 owner, uint32 state, uint32 index);

uint32 sub_800551A4(uint32 owner, uint32 kind);

uint32 sub_80055430(uint32 owner, uint32 flags, uint32 step);

uint32 sub_80055660(uint32 identifier);

uint32 sub_800556C8(uint32 owner, uint32 index);

uint32 sub_800557D8(uint32 owner, uint32 command);

uint32 sub_80055B0C(uint32 owner, uint32 command, uint32 flags);

uint32 sub_8005A984(uint32 bit_index, uint32 flags, uint32 value, uint32 owner);

uint32 sub_80055E5C(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056128(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056170(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056238(uint32 owner, uint32 command, uint32 flags);

uint32 sub_800562F0(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056424(uint32 owner, uint32 command, uint32 flags);

uint32 sub_800564F0(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056674(uint32 owner, uint32 command);

uint32 sub_80056694(uint32 owner, uint32 command);

uint32 sub_800566B4(uint32 owner, uint32 command);

uint32 sub_800569C0(uint32 owner, uint32 command, uint32 flags);

uint32 level2p_sub_8007D408(uint32 owner);

uint32 sub_80056A44(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056AC8(uint32 owner, uint32 command);

uint32 sub_80056AF0(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056B68(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056C00(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056C54(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056CA8(uint32 owner, uint32 command);

uint32 sub_80056CDC(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056D8C(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056E3C(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056EC0(uint32 owner, uint32 command);

uint32 sub_80056EE8(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056F3C(uint32 owner, uint32 command, uint32 flags);

void level2p_sub_80068710(uint32 owner);

uint32 level2p_sub_80068740(uint32 kind, uint32 parameter);

void sub_8008BCDC(uint32 model, uint32 value);

uint32 sub_8005C838(uint32 kind, uint32 parameter);

uint32 sub_80056FD8(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80057154(uint32 owner, uint32 command, uint32 flags);

uint32 sub_800572D8(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80057420(uint32 owner, uint32 command, uint32 flags);

uint32 sub_800574A4(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80057544(uint32 owner, uint32 command, uint32 flags);

uint32 sub_800575C8(uint32 owner, uint32 command, uint32 flags);

uint32 level2p_sub_800687CC(uint32 kind, uint32 identifier);

uint32 sub_800576C4(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80057804(uint32 owner, uint32 command, uint32 flags);

uint32 sub_8005787C(uint32 owner, uint32 command, uint32 flags);

uint32 sub_800578F4(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80057974(uint32 owner, uint32 command, uint32 flags);

uint32 sub_800579F8(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80057A7C(uint32 owner, uint32 command, uint32 flags);

void sub_8005A2E8(uint32 owner, uint32 field, uint32 value);

void sub_8005A33C(uint32 owner, uint32 field, uint32 value);

void sub_8005A390(uint32 owner, uint32 field, uint32 value);

uint32 level2p_sub_8006FDCC(uint32 group, uint32 index);

uint32 sub_80057FB0(uint32 owner, uint32 command, uint32 flags);

void sub_80058540(uint32 owner);
void sub_800585DC(uint32 owner);
void sub_80058628(uint32 state);
uint32 sub_8005863C(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80058BF4(uint32 owner, uint32 command, uint32 flags);
uint32 level2p_sub_80058C78(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059288(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059384(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005955C(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005970C(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005985C(uint32 owner, uint32 command, uint32 flags);
uint32 sub_800599C4(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059A44(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80059A98(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059B44(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059BC8(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059C4C(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059CA8(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80059D00(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059D98(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059E30(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005A130(uint32 owner, uint32 command, uint32 flags);
void sub_8005ABD0(void);
uint32 sub_8005AD58(uint32 text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 parameter7, uint32 parameter8, uint32 parameter9, uint32 parameter10, uint32 tag, uint32 duration, uint32 red_step, uint32 green_step, uint32 blue_step, uint32 output);

void sub_8005B00C(void);

void level2p_sub_8005BE40(uint32 buffer_index);
void level2p_sub_8005BF8C(uint32 buffer_index);
void level2p_sub_8005C7F0(void);
void sub_8005C8A0(uint32 owner);
uint32 sub_8005C968(uint32 instance, uint32 parameter);
void level2p_sub_8005CAB8(void);
uint32 level2p_sub_8007863C(void);
void level2p_sub_800782D4(uint32 owner);
uint32 level2p_sub_800784E4(uint32 owner);

uint32 level2p_sub_80078320(uint32 owner, uint32 state, uint32 reset);
void level2p_sub_80078428(uint32 owner, uint32 state);
void level2p_sub_800784A8(uint32 owner, uint32 state);

void level2p_sub_8005CB34(uint32 instance);
void sub_8005CB80(void);
void sub_8005CC20(void);
void sub_8004EB7C(void);

void sub_80089004(void);
void sub_8004EB18(void);
void level2p_sub_80077BFC(void);
void level2p_sub_8005CBB8(void);
void level2p_sub_8005CCF4(void);
void multiplayer_finish_compartment_read(uint32 index);
void level2p_sub_80089030(void);
void level2p_sub_8004EBA8(void);
void level2p_sub_80066D94(uint32 head);
void sub_8004E66C(void);
void sub_8004E4D4(uint32 player, uint32 buttons);

void level2p_sub_80065A20(uint32 owner);
void level2p_sub_8004E178(uint32 owner);
void level2p_sub_800775E4(uint32 owner);
void level2p_sub_80083550(uint32 owner);
uint32 sub_80067924(uint32 object);
#define level2p_sub_80067924 sub_80067924

void level2p_sub_80079AC0(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 trigger, uint32 parameter5);
void level2p_sub_8007A150(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 trigger);
void level2p_sub_800833A8(uint32 owner);
uint32 level2p_sub_80082CD8(uint32 point, uint32 parameter, uint32 descriptor);
void level2p_sub_80083088(uint32 owner);
void level2p_sub_80083014(uint32 owner, uint32 descriptor);
void level2p_sub_80082E98(uint32 owner, uint32 descriptor);

uint32 level2p_sub_80082930(uint32 point, uint32 radius, uint32 center, uint32 shape_radius);
uint32 level2p_sub_80082998(uint32 point, uint32 center, uint32 radius, uint32 first_height, uint32 second_height);
uint32 level2p_sub_80082A60(uint32 point, uint32 descriptor);

void level2p_sub_80082D90(uint32 owner, uint32 descriptor);
void level2p_sub_80082E14(uint32 owner, uint32 descriptor);
void level2p_sub_80082F0C(uint32 owner, uint32 descriptor);
void level2p_sub_80082F90(uint32 owner, uint32 descriptor);
void level2p_sub_8006F0F8(uint32 descriptor);
void level2p_sub_8006F144(uint32 descriptor);
uint32 level2p_sub_8006EF50(uint32 kind, uint32 descriptor);

void sub_8004E5D4(uint32 player, uint32 small_motor, uint32 strength, uint32 ticks, uint32 shift);
uint32 level2p_sub_80087920(uint32 owner, uint32 point, uint32 parameter);

uint32 sub_8004D6EC(uint32 point, uint32 target, uint32 direction, uint32 distance_output);
uint32 sub_8004D8B4(uint32 owner, uint32 target, uint32 direction, uint32 distance_output);

uint32 sub_8004D48C(uint32 owner, uint32 direction, uint32 squared_length, uint32 target, uint32 shape_output);
uint32 sub_8004D4B4(uint32 owner, uint32 owner_shape_output, uint32 target, uint32 target_shape_output);
uint32 sub_8004D63C(uint32 owner, uint32 target);
void level2p_reset_statistics(void);

void level2p_sub_800678F0(uint32 owner);
void level2p_sub_80065B2C(uint32 owner, uint32 output);
uint32 sub_80073B10(uint32 owner, uint32 normal, uint32 previous_position, uint32 contact_output);
#define level2p_sub_80073B10 sub_80073B10

void level2p_sub_80071C58(void);
uint32 level2p_sub_800739DC(uint32 point, uint32 radius, uint32 height, uint32 normal, uint32 auxiliary_output, uint32 plane_output, uint32 distance_output, uint32 capacity, uint32 parameter9, uint32 parameter10);
uint32 sub_80072270(uint32 point, uint32 radius, uint32 height, uint32 mode, uint32 first_vertex, uint32 second_vertex, uint32 third_vertex, uint32 plane);
#define level2p_sub_80072270 sub_80072270
uint32 level2p_sub_800738CC(uint32 begin, uint32 count, uint32 previous_position, uint32 position, uint32 radius, uint32 height, uint32 planes, uint32 distances);
void level2p_sub_800737FC(uint32 plane, uint32 position, uint32 previous_position, uint32 height, uint32 radius);
uint32 level2p_sub_8007377C(uint32 plane, uint32 position, uint32 height, uint32 radius);

uint32 level2p_sub_800735E8(uint32 x, uint32 z, uint32 index);
uint32 level2p_sub_80073654(uint32 x, uint32 z, uint32 radius, uint32 index);
uint32 level2p_sub_80073370(uint32 point, uint32 radius, uint32 height, uint32 normal, uint32 auxiliary_output, uint32 plane_output, uint32 distance_output, uint32 capacity, uint32 parameter9, uint32 parameter10);

uint32 level2p_sub_8007303C(uint32 point, uint32 radius, uint32 height, uint32 triangles, uint32 indices, uint32 index_count, uint32 normal, uint32 mode, uint32 auxiliary_output, uint32 plane_output, uint32 distance_output, uint32 capacity, uint32 previous_count, uint32 filter);

uint32 sub_80071CCC(uint32 point, uint32 radius, uint32 height, uint32 first_vertex, uint32 second_vertex, uint32 third_vertex, uint32 plane);
#define level2p_sub_80071CCC sub_80071CCC

void sub_8005D0DC(uint32 owner, uint32 state);
void level2p_sub_80078148(uint32 owner, uint32 bind_player);
void level2p_sub_8007A898(uint32 owner);

void level2p_sub_800742C8(uint32 owner, uint32 player);
void level2p_sub_80078060(uint32 owner, uint32 state, uint32 target_state);
void level2p_sub_80082394(uint32 owner, uint32 force);
void level2p_sub_80082300(uint32 owner);
void level2p_sub_80068E64(uint32 effect, uint32 owner, uint32 mode, uint32 kind, uint32 parameters);

void level2p_sub_8006921C(uint32 output, uint32 parameter2, uint32 parameter3, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8, uint32 parameter9, uint32 parameter10);

void level2p_sub_8007045C(uint32 player, uint32 axis, uint32 value, uint32 mode);
void level2p_sub_8006FFC0(uint32 player, uint32 axis, uint32 value, uint32 mode);
uint32 level2p_sub_800700F8(uint32 player, uint32 axis);
void level2p_sub_80081A70(uint32 owner);
void level2p_sub_80082138(uint32 owner, uint32 state, uint32 kind);
uint32 level2p_sub_800717E4(uint32 player, uint32 layout, uint32 inverted, uint32 mode);

void level2p_sub_80070378(uint32 player, uint32 axis, uint32 source, uint32 inverted);
void level2p_sub_8006FED0(uint32 player, uint32 axis, uint32 positive, uint32 negative, uint32 inverted);
uint32 level2p_sub_80070980(uint32 player, uint32 layout, uint32 inverted);

void level2p_sub_8006FD98(uint32 player, uint32 button, uint32 mask, uint32 mode);
void level2p_sub_800703AC(uint32 player, uint32 axis, uint32 source, uint32 parameter4, uint32 parameter5, uint32 sensitivity, uint32 inverted);
void level2p_sub_8006FF1C(uint32 player, uint32 axis, uint32 positive, uint32 negative, uint32 parameter5, uint32 parameter6, uint32 sensitivity, uint32 inverted, uint32 reset);
void level2p_sub_800700B0(uint32 player, uint32 axis, uint32 gain);
void level2p_sub_800707D4(uint32 player, uint32 mode);

void level2p_sub_8005D3B8(uint32 owner, uint32 mode);
void sub_8005D45C(void);
uint32 level2p_sub_8006F800(uint32 player);
uint32 level2p_sub_8006F890(uint32 owner);
uint32 level2p_sub_8006F9B8(uint32 owner);

void level2p_sub_8005D490(void);
void multiplayer_stop_music(void);
void level2p_sub_800890E4(void);
void level2p_sub_8006FD40(void);
void level2p_sub_8006F53C(void);
void level2p_sub_8006F1DC(void);
void level2p_sub_80087CE0(void);
void level2p_sub_80087D9C(void);
uint32 level2p_sub_800892E8(uint32 filename);

void level2p_sub_80087A50(void);
void level2p_sub_80087B60(uint32 points, uint32 count);
void multiplayer_start_music_voice(uint32 channel);

void level2p_sub_8005D708(uint32 owner);
void sub_8005D790(uint32 mode);
void sub_8005D850(void);
void level2p_sub_8005D904(void);
void level2p_sub_80085F80(uint32 mode);
void multiplayer_show_return_screen(uint32 mode);

uint32 multiplayer_upload_return_images(const uint8 *resource, uint32 readable_bytes);
uint32 multiplayer_load_return_image(const char *filename);
uint32 level2p_sub_80089E0C(uint32 width, uint32 height, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 fade_target);

void level2p_sub_8005D944(void);
uint32 level2p_sub_8005D9F4(void);
uint32 sub_8005DA58(uint32 player);
uint32 sub_8005DAD0(uint32 player);
uint32 sub_800705BC(uint32 player, uint32 record, uint32 source, uint32 gated);
uint32 sub_800706F4(uint32 player, uint32 axis, uint32 gated);
uint32 level2p_sub_8008695C(uint32 mission, uint32 level);

uint32 multiplayer_upload_taf_images(const uint8 *data, uint32 bytes);
void multiplayer_upload_taf_banks(const uint8 *table, uint32 bytes, uint32 first_slot);
uint32 level2p_sub_8006F740(uint32 data);
void level2p_sub_800860FC(uint32 scene);
void level2p_sub_80086178(uint32 scene);
void level2p_sub_800861EC(uint32 scene);
void level2p_sub_80086294(uint32 scene);
void level2p_sub_80086310(uint32 scene);
void level2p_sub_80086384(uint32 scene);
void level2p_sub_800863F8(uint32 data);

void level2p_sub_8006F454(uint32 data);
void level2p_sub_8006F4E8(uint32 data);
void level2p_sub_8006F504(uint32 data);
void level2p_sub_8006F520(uint32 data);
uint32 level2p_sub_8006F5D0(uint32 owner);
void level2p_sub_800864E0(uint32 owner, uint32 scene, uint32 base);
void level2p_sub_800866F4(void);
void level2p_sub_800867C0(uint32 filename);
uint32 level2p_sub_80085BF8(uint32 owner);
void level2p_sub_800786F4(uint32 owner);

void level2p_sub_80076118(uint32 owner, uint32 state, uint32 port);
uint32 level2p_sub_80077FA4(uint32 owner, uint32 state);

void level2p_sub_80070808(uint32 player, uint32 source);
void level2p_sub_80070858(uint32 player);
void level2p_sub_800708A0(uint32 player, uint32 source);
void level2p_sub_80074480(uint32 owner, uint32 port);

uint32 level2p_sub_8005DB48(void);
uint32 sub_8004E368(uint32 input, uint32 mask, uint32 inverse);
uint32 sub_8004E38C(uint32 count, uint32 port, uint32 mask, uint32 edge, uint32 inverse);
void level2p_sub_8005F418(void);

void level2p_sub_8005F088(void);
uint32 level2p_sub_8005F280(void);
void level2p_sub_8007D528(void);

void level2p_sub_800685CC(uint32 owner);
void level2p_sub_80068694(uint32 owner, uint32 scene);
void level2p_sub_8008BC04(uint32 position, uint32 rotation, uint32 scale);

void level2p_sub_80068F0C(uint32 effect, uint32 scene);

uint32 level2p_sub_80069270(uint32 position, uint32 scale, uint32 angle, uint32 color, uint32 texture, uint32 scene, uint32 packet, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered);

#endif

#ifndef MOH_LEVEL_PARTICLES_H
#define MOH_LEVEL_PARTICLES_H

#include "psx.h"

uint32 level_create_particle_bank(uint32 x, uint32 y, uint32 z, const SVECTOR *dir, uint32 r, uint32 g, uint32 b, uint32 end_r, uint32 end_g, uint32 end_b, sint32 count, uint32 lifetime, uint32 width_shift);
void level_set_particle_origin(uint32 object, uint32 x, uint32 y, uint32 z);
void level_update_particle_bank(uint32 object);
uint32 level_create_repeating_billboards(void);
void level_initialize_particles(uint32 object, uint32 flags, uint32 budget, uint32 interval, uint32 interval_range, uint32 count, uint32 count_range, uint32 dir_x, uint32 dir_y, uint32 dir_z, uint32 range_x, uint32 range_y, uint32 range_z, uint32 extent_x, uint32 extent_y, uint32 extent_z, uint32 speed, uint32 speed_range, uint32 life, uint32 life_range, uint32 acceleration_x, uint32 acceleration_y, uint32 acceleration_z, uint32 damping, uint32 limit, uint32 variation, uint32 variation_range, uint32 frames, uint32 frame_ticks, uint32 intensity);
void level_initialize_billboards(uint32 object, uint32 x, uint32 y, uint32 width, uint32 height, uint32 pal_x, uint32 pal_y, uint32 blend);
uint32 level_emit_particle_bank(uint32 pos[3], const SVECTOR *dir, uint32 scale, sint32 count, uint32 lifetime, uint32 width_shift, const uint8 *start_color, const uint8 *end_color);
uint32 level_simulate_particles(uint32 object);
void level_draw_particle_bank(uint32 object);
void level_update_fixed_particles(uint32 object);
void level_draw_fixed_particles(uint32 object);
uint32 level_create_fixed_particles(uint32 x, uint32 y, uint32 z, const SVECTOR *dir, uint32 r, uint32 g, uint32 b, uint32 unused_r, uint32 unused_g, uint32 unused_b, sint32 count, uint32 lifetime);
uint32 level_emit_fixed_particles(uint32 pos[3], const SVECTOR *n, uint32 strength, const uint8 *start_color, const uint8 *end_color);
uint32 level_create_particle_burst(uint32 pos[3], uint32 spread, sint32 count, uint32 vel_base, uint32 vel_range, uint32 color, uint32 color_range, uint32 tex_x, uint32 tex_y, uint32 clut_x, uint32 clut_y, uint32 tex_mode, uint32 scale, uint32 smoke_enabled, sint32 smoke_count);

#endif

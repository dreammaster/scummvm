/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef BAK_WORLDHIT_H
#define BAK_WORLDHIT_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short g_wSkyColorR;
extern unsigned short g_wSkyColorG;
extern unsigned short g_wSkyColorB;
extern ImageRecord **g_pMapIconsTable;
extern unsigned char g_abActorAnimTemplateDefault[10];
extern unsigned char g_abActorAnimTemplateRanged[10];

extern void world_render_scene_dispatch(int animate);
extern void world_render_frame(int animate);
extern void world_render_sky_texture_load(void);
extern void world_render_sky_texture_free(void);
extern void world_render_frame_full(void);
extern void world_render_tick_objects(void);
extern void world_render_frame_with_hittest(void);
extern void world_rndr_apply_window_vport(void);
extern void world_render_actor_at_position(int actor_kind, int gridX, int gridY);
extern void world_render_actor_at_tile(int actor_id, int tile_x, int tile_y, int z, unsigned int yaw,
									   Combatant *override_actor);
extern void world_render_actor_swap_textures(int actor_id, int nGrid_x, int nGrid_y);
extern void world_render_with_overlay(void *overlay_target);
extern void world_render_view(int force_overlay, int chapter_split);
extern int world_rndr_actor_angle_actor(Combatant *from, Combatant *to);
extern Combatant *world_rndr_ranged_attack_anim(Combatant *attacker, Combatant *target,
												int *p_hit_out, unsigned short action_id, int speed,
												char anim_override);
extern void world_render_combat_grid_sprite(WorldObject *actor);
extern void world_render_record_marker_dot(WorldObject *entry);

} // namespace Src
} // namespace Krondor

#endif

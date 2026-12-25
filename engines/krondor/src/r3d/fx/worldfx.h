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

#ifndef BAK_WORLDFX_H
#define BAK_WORLDFX_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern VfxRec *g_pVfxSparkleScratch;
extern VfxRec *g_pVfxParticlePool;
extern short g_nVfxTickCountdown;
extern unsigned short g_nVfxParticleColor;
extern VfxRec *g_pVfxVelocityPool;
extern unsigned short g_wVfxActiveParticleCount;
extern unsigned short g_nVfxParticleBurstOriginY;
extern SavedClipRect g_savedClip;

extern void worldfx_sparkle_burst(Combatant *actor, int color);
extern void worldfx_flux_vortex_step_particle(int slot, int base_ang_step);
extern void worldfx_render_particle_blast(Combatant *actor, int color);
extern void worldfx_flux_vortex_play(int color);
extern void worldfx_ptcl_overlay_step_back(Combatant *pActor);
extern void worldfx_ptcl_overlay_render_front(Combatant *pActor);
extern void worldfx_rndr_rand_flash_at_actor(Combatant *actor);
extern void worldfx_render_world_100_frames(void);
extern void worldfx_combat_damage_ptcl_burst(Combatant *actor, int spread);
extern void worldfx_render_star(int index);
extern void worldfx_sparkle_update_particles(int y_max, int y_min);
extern void worldfx_sparkle_tick(void);
extern void worldfx_sparkle_render(void);
extern void worldfx_render_flame_at_actor(Combatant *actor);
extern void worldfx_actor_box_scr_verts(Vec3Short *vertex_buf, Combatant *actor);
extern void worldfx_draw_actor_box_wireframe(Combatant *actor, int color_idx);
extern void worldfx_draw_actor_box_wireframe_front(Combatant *entity, int color_mod);
extern void worldfx_state_arm_minus2(void);
extern void worldfx_depth_clip_actor_scr_y(Combatant *actor);
extern void worldfx_clip_rect_restore(void);
extern void worldfx_rndr_spr_shadow(short shadow_palette_idx);
extern void worldfx_draw_path_segment(int gridX, int gridY);
extern void worldfx_draw_world_line(int x1, int y1, int x2, int y2);
extern void worldfx_draw_world_line_color(int x1, int y1, int x2, int y2, int color);

} // namespace Src
} // namespace Krondor

#endif

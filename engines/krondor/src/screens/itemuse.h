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

#ifndef BAK_ITEMUSE_H
#define BAK_ITEMUSE_H

#include "krondor/src/include/structs.h"
#include "krondor/src/game/actor/actor.h"

namespace Krondor {
namespace Src {

extern int itemuse_dispatch_on_target(Actor *param_1, ItemSlot *param_2,
									  ItemSlot *param_3, int param_4);
extern void itemuse_apply_stat_effects(Combatant *actor, ItemSlot *item,
									   ItemRecord *record);
extern void itemuse_actor_spawn_clone_inv(Actor *src_actor, unsigned int kind, long world_x,
										  long world_y);
extern void itemuse_ground_pile_open_inv(void);
extern void itemuse_party_tick_temporary(void);
extern void itemuse_view_look_south_modal(void);
extern void itemuse_cam_vert_raise_anim(long amplitude_z, int apex_hold_frames);

} // namespace Src
} // namespace Krondor

#endif

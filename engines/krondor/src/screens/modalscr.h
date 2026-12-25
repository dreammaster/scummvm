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

#ifndef BAK_MODALSCR_H
#define BAK_MODALSCR_H

#include "krondor/src/include/structs.h"
#include "krondor/src/game/actor/actor.h"

namespace Krondor {
namespace Src {

extern int modalscreen_pending_scene_trans(void);
extern void modalscreen_teleport_dat_load(int n_index);
extern void modalscreen_inventory_request(unsigned int category_mask, int discount_pct);
extern void modalscreen_rest_until_time(Actor *pActor);
extern int modalscreen_teleport_spell_run(int current_city, long cost_base, int cost_per_unit);
extern void modalscreen_req_inv_run(int kind_or_id, int tax, int qty_mult, int char_slot);

} // namespace Src
} // namespace Krondor

#endif

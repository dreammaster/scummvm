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

#ifndef BAK_ACTSPAWN_H
#define BAK_ACTSPAWN_H

#include "krondor/src/include/structs.h"
#include "krondor/src/game/actor/actor.h"

namespace Krondor {
namespace Src {

extern Actor *actorspawn_enc_location(int kind, long world_x, long world_y);
extern Actor *actorspawn_objfixed(int kind, long world_x, long world_y);
extern void actorspawn_destroy_and_persist(Actor *actor);
extern void actorspawn_persist_to_temp(Actor *actor);
extern void actorspawn_npc_prox_periodic(Actor *actor);
extern int actorspawn_for_location_by_time(int location_id);
extern long actorspawn_location_lookup(int location_id);

} // namespace Src
} // namespace Krondor

#endif

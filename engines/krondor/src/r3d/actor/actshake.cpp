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

#include "krondor/src/r3d/actor/actorovl.h"
#include "krondor/src/include/structs.h"
#include "krondor/src/r3d/actor/actshake.h"
#include "krondor/src/sys/rand.h"
#include "krondor/src/r3d/actor/actrendr.h"

namespace Krondor {
namespace Src {

void far render_actor_with_shake(WorldObject far *visible_entry) {
	unsigned short savedState;

	if (g_bShakeActorEnabled != 0) {
		savedState = visible_entry->state.stateBits;
		g_bShakeJitterX = RND2(4);
		g_bShakeJitterY = RND(5);
		visible_entry->state.stateBits = (unsigned short)((unsigned char near *)&g_bShakeJitterX);
		actorrender_entity(visible_entry);
		visible_entry->state.stateBits = savedState;
		return;
	}
	actorrender_entity(visible_entry);
	return;
}

} // namespace Src
} // namespace Krondor

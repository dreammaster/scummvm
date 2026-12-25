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
#include "krondor/src/r3d/vis/visentry.h"
#include "krondor/src/r3d/actor/actrendr.h"
#include "krondor/src/r3d/tblstore/shapetbl.h"

namespace Krondor {
namespace Src {

void far visentry_mark_dollar_flag14(VisibleEntryList *list) {
	WorldObject far *entry;
	unsigned short state;
	int i;
	int count;

	entry = list->pEntries;
	count = list->wEntry_count;
	i = 0;
	if (i < count) {
		do {
			if (ts_get_shape(entry->shapeId)->kind == 0x24) {
				state = 1;
				entry->state.stateBits = state;
			}
			i++;
			entry++;
		} while (i < count);
	}
	return;
}

void far visentry_render_actor_tmp_anim(WorldObject far *entry) {
	unsigned short savedState;
	unsigned char stateLow;

	savedState = entry->state.stateBits;
	stateLow = savedState & 0xff;
	g_render_actor_wstate_scratch[0] = 0;
	g_render_actor_wstate_scratch[1] = stateLow;
	entry->state.stateBits = (unsigned short)g_render_actor_wstate_scratch;
	actorrender_entity(entry);
	entry->state.stateBits = savedState;
	return;
}

} // namespace Src
} // namespace Krondor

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

#include "krondor/src/game/gmain.h"
#include "krondor/src/r3d/actor/actorovl.h"
#include "krondor/src/include/structs.h"
#include "krondor/src/game/enc/worlddor.h"
#include "krondor/src/r3d/actor/actrendr.h"
#include "krondor/src/game/state/gstate.h"
#include "krondor/src/game/actor/actspawn.h"
#include "krondor/src/game/actor/actorrec.h"

namespace Krondor {
namespace Src {

void far worlddoor_pref_slots_clear_all(void) {
	unsigned int i;

	i = 0;
	do {
		gstate_event_write(DOOR_OPEN(i), 0);
		i = i + 1;
	} while (i < 0x100);
	return;
}

void far worlddoor_load_door_records(VisibleEntryList *list) {
	WorldObject far *cur;
	register int i;
	register int count;
	Actor far *actor;
	ActorSubrecord far *sub20;
	ActorSubrecord far *sub1;
	short door_variant;
	unsigned int flags_val;
	unsigned int stateWord;
	unsigned int event_result;

	cur = list->pEntries;
	count = list->wEntry_count;
	i = 0;
	if (i < count) {
		do {
			if (cur->shapeId == 0x5c || cur->shapeId == 0x5d) {
				actor = actorspawn_objfixed(g_gameState.nZoneId, cur->pos.xy.nWorld_x,
											cur->pos.xy.nWorld_y);
				if (actor != 0 && actor->bResidence == RES_FIXED_OBJECT) {
					if ((sub20 = actorrec_get_subrecord(actor, SUBREC_DOOR_VARIANT)) != 0) {
						sub1 = actorrec_get_subrecord(actor, SUBREC_PARAMS);
						door_variant = sub20->door_variant.nDoor_variant;
						flags_val = (sub1 != 0) ? sub1->interact_msg.bFlags : 0;
						actorspawn_destroy_and_persist(actor);
						event_result = gstate_event_read(DOOR_OPEN(door_variant));
						if (event_result != 0) {
							cur->shapeId = 0x5d;
							stateWord = 7;
						} else {
							cur->shapeId = 0x5c;
							stateWord = 0;
						}
						stateWord |= (unsigned int)door_variant << 3;
						if (event_result != 0) {
							stateWord |= 0x800;
						}
						cur->state.stateBits = stateWord;
						cur->orientation.pitch = flags_val;
						goto next_iter;
					}
				}
				cur->state.stateBits = 0;
			}
		next_iter:
			i++;
			cur++;
		} while (i < count);
	}
}

void far worlddoor_rndr_enc_mark_actor(WorldObject far *entry) {
	short saved_variant;
	unsigned int state;
	unsigned char color_idx;

	saved_variant = entry->orientation.pitch;
	state = entry->state.stateBits;
	if (state != 0) {
		color_idx = state & 7;
		if (state & 0x800) {
			entry->shapeId = 0x5d;
		} else {
			entry->shapeId = 0x5c;
		}
		g_nEncounterMarkerColorIdx = color_idx;
		entry->state.stateBits = (unsigned short)&g_nEncounterMarkerColorIdx;
		entry->orientation.pitch = 0;
		actorrender_entity(entry);
		entry->state.stateBits = state;
		entry->orientation.pitch = saved_variant;
		return;
	}
	actorrender_entity(entry);
}

} // namespace Src
} // namespace Krondor

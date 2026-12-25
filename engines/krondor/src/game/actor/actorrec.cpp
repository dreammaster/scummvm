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

/**
 * @file  ACTORREC.C
 * @brief Implements @ref actorrec_get_subrecord and @ref actorrec_payload_size,
 *        the accessors for the variable-length @ref Actor record.
 */

#include "krondor/src/include/structs.h"
#include "krondor/src/game/actor/actorrec.h"

namespace Krondor {
namespace Src {

ActorSubrecord far *actorrec_get_subrecord(Actor far *actor, int which_subrecord) {
	unsigned char mask;
	ActorSubrecord far *p;

	mask = actor->flags;
	if (!(which_subrecord & mask))
		goto L_null;

	p = (ActorSubrecord far *)(ACTOR_ITEMS(actor) + actor->itemCapacity);

	if (mask & SUBREC_PARAMS) {
		if (which_subrecord & SUBREC_PARAMS)
			return p;
		*(unsigned *)&p += sizeof(ActorSubrec01_Params);
	}
	if (mask & SUBREC_INTERACT_MSG) {
		if (which_subrecord & SUBREC_INTERACT_MSG)
			return p;
		*(unsigned *)&p += sizeof(ActorSubrec02_InteractMsg);
	}
	if (mask & SUBREC_EVENT_STATE) {
		if (which_subrecord & SUBREC_EVENT_STATE)
			return p;
		*(unsigned *)&p += sizeof(ActorSubrec04_EventState);
	}
	if (mask & SUBREC_HOTSPOT) {
		if (which_subrecord & SUBREC_HOTSPOT)
			return p;
		*(unsigned *)&p += sizeof(ActorSubrec08_HotspotAction);
	}
	if (mask & SUBREC_LAST_TOUCH) {
		if (which_subrecord & SUBREC_LAST_TOUCH)
			return p;
		*(unsigned *)&p += sizeof(ActorSubrec10_LastTouch);
	}
	if (mask & SUBREC_DOOR_VARIANT) {
		if (which_subrecord & SUBREC_DOOR_VARIANT)
			return p;
	}

L_null:
	return NULL;
}

int actorrec_payload_size(Actor far *actor) {
	int size;

	size = actor->itemCapacity * sizeof(ItemSlot);
	if ((actor->flags & SUBREC_PARAMS) != 0) {
		size = size + sizeof(ActorSubrec01_Params);
	}
	if ((actor->flags & SUBREC_INTERACT_MSG) != 0) {
		size = size + sizeof(ActorSubrec02_InteractMsg);
	}
	if ((actor->flags & SUBREC_EVENT_STATE) != 0) {
		size = size + sizeof(ActorSubrec04_EventState);
	}
	if ((actor->flags & SUBREC_HOTSPOT) != 0) {
		size = size + sizeof(ActorSubrec08_HotspotAction);
	}
	if ((actor->flags & SUBREC_LAST_TOUCH) != 0) {
		size = size + sizeof(ActorSubrec10_LastTouch);
	}
	if ((actor->flags & SUBREC_DOOR_VARIANT) != 0) {
		size = size + sizeof(ActorSubrec20_DoorVariant);
	}
	return size;
}

} // namespace Src
} // namespace Krondor

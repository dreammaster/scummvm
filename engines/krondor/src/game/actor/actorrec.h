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
 * @file  ACTORREC.H
 * @brief Accessors for the variable-length @ref Actor record: locate an optional
 *        subrecord, and measure the record's variable payload.
 */
#ifndef BAK_ACTORREC_H
#define BAK_ACTORREC_H

#include "krondor/src/include/structs.h"
#include "krondor/src/game/actor/actor.h"

namespace Krondor {
namespace Src {

/**
 * @brief Locate an actor's optional subrecord of a given kind.
 *
 * Actor records are variable-length: the item array is followed by the optional
 * subrecords selected by @ref Actor::flags. This returns the in-record address of
 * the requested one, or reports it absent.
 *
 * @param actor           Actor record to search; must be non-NULL.
 * @param which_subrecord A single presence bit from @ref SUBREC_MASK (e.g.
 *                        @ref SUBREC_EVENT_STATE) naming the desired subrecord.
 * @return Far pointer to the @ref ActorSubrecord, or NULL when @p actor does not
 *         carry it (the @p which_subrecord bit is clear in @ref Actor::flags).
 * @retval NULL The requested subrecord is not present.
 */
extern ActorSubrecord *actorrec_get_subrecord(Actor *actor, int which_subrecord);

/**
 * @brief Byte size of an actor record's variable payload, excluding the fixed
 *        @ref Actor header.
 *
 * Sums the item array (@ref Actor::itemCapacity slots of @ref ItemSlot) and every
 * subrecord whose bit is set in @ref Actor::flags. Callers add the header size to
 * get the whole record — allocating or persisting one takes
 * `actorrec_payload_size(actor) + sizeof(Actor)` bytes.
 *
 * @param actor Actor record to measure; must be non-NULL.
 * @return Payload size in bytes (item array + present subrecords), header excluded.
 */
extern int actorrec_payload_size(Actor *actor);

} // namespace Src
} // namespace Krondor

#endif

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

#ifndef BAK_SHOP_H
#define BAK_SHOP_H

#include "krondor/src/include/structs.h"
#include "krondor/src/game/actor/actor.h"

namespace Krondor {
namespace Src {

extern void shop_items_compute_actor_prices(Actor *actor);
extern int shop_sell_item(Actor *shop_inv, Actor *actor, ItemSlot *item_slot);
extern int shop_npc_transaction(Actor *actor, Actor *merchant, ItemSlot *item);
extern int shop_haggle_attempt_purchase(Actor *actor, Combatant *combatant,
										ItemSlot *item, int mode);

} // namespace Src
} // namespace Krondor

#endif

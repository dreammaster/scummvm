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

#ifndef BAK_CMBINV_H
#define BAK_CMBINV_H

#include "krondor/src/include/structs.h"
#include "krondor/src/game/actor/actor.h"

namespace Krondor {
namespace Src {

extern unsigned short g_inventory_screen_mode;
extern unsigned char g_bIsRestEncounter;
extern Actor *g_other_inventory_actor;
extern Actor *g_pDroppedItemActor;
extern MenuPage *g_pInventoryMenuPage;
extern ItemSlot *g_pStackHeadroomSlot;

extern int cmbinv_actor_transfer_item(Actor *src, Actor *dst, ItemSlot *item);
extern int cmbinv_actor_pickup_item(Actor *dst_actor, Actor *src_actor, ItemSlot *item);
extern int cmbinv_actor_drop_item_at_pos(Actor *src_actor, ItemSlot *item);
extern void cmbinv_actor_inv_remove_item(Actor *actor, ItemSlot *item_slot);
extern int cmbinv_member_can_equip_cat(int party_slot_plus_1, ItemSlot *item);
extern int cmbinv_actor_acquire_item(Actor *actor, ItemSlot *item);
extern int cmbinv_actor_classify_pickup(Actor *actor, ItemSlot *item);
extern int cmbinv_inventory_screen_run(Actor *actor, int idx, int flag);
extern void cmbinv_combat_encounter_begin(MenuPage *page, Actor *actor, int pageBase);
extern int cmbinv_item_field_32_or_1(ItemSlot *slot);
extern void cmbinv_combat_sort_initiative(Actor *actor);
extern void cmbinv_consolidate_stacks(Actor *actor);
extern ItemSlot *cmbinv_find_equipped_in_category(Actor *actor, int item_category);
extern int cmbinv_pty_distribute_item_stack(Actor *src, ItemSlot *item);

} // namespace Src
} // namespace Krondor

#endif

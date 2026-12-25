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

#ifndef BAK_ITEMTBL_H
#define BAK_ITEMTBL_H

#include "krondor/src/include/structs.h"
#include "krondor/src/game/actor/actor.h"

namespace Krondor {
namespace Src {

extern ItemRecord *g_pItemDefTable;
extern unsigned long *g_pItemPriceTable;

extern int itemtbl_slot_value_modifier(ItemSlot *slot);
extern void itemtbl_free(void);
extern int itemtbl_load(void);
extern ItemRecord *itemtbl_record_ptr(ItemSlot *slot_ptr);
extern ItemRecord *itemtbl_record_ptr_by_id(int id);
extern long *itemtbl_count(void);
extern long itemtbl_compute_value(ItemSlot *slot);
extern int itemtbl_find_by_full_record(ItemRecord *record);
extern int itemtbl_inv_count_by_kind(Actor *inv, unsigned int kind);
extern int itemtbl_partySize_by_kind(unsigned int kind);
extern int itemtbl_inv_consume_one_by_kind(Actor *inv, unsigned int kind);
extern int itemtbl_pty_consum_one_kind(unsigned int kind);

} // namespace Src
} // namespace Krondor

#endif

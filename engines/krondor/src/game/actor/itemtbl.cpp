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

#include <mem.h>
#include "krondor/src/game/gmain.h"
#include "krondor/src/include/structs.h"
#include "krondor/src/game/actor/actor.h"
#include "krondor/src/game/actor/itemtbl.h"
#include "krondor/src/io/resource.h"
#include "krondor/src/io/resfar.h"
#include "krondor/src/sys/farthunk.h"
#include "krondor/src/sys/dosmem.h"
#include "krondor/src/game/state/gstate.h"
#include "krondor/src/screens/cmbinv.h"
#include "krondor/src/include/defines.h"

namespace Krondor {
namespace Src {

ItemRecord far *g_pItemDefTable = {0};
unsigned long *g_pItemPriceTable = {0};

ItemRecord far *itemtbl_record_ptr(ItemSlot far *slot_ptr) {
	return g_pItemDefTable + slot_ptr->item_id;
}

ItemRecord far *itemtbl_record_ptr_by_id(int id) {
	return g_pItemDefTable + id;
}

int itemtbl_find_by_full_record(ItemRecord far *record) {
	int i;

	for (i = 0; i < 0x8a; i++) {
		if (_fmemcmp(record, g_pItemDefTable + i, sizeof(ItemRecord)) == 0) {
			return i;
		}
	}
	return 0;
}

long *itemtbl_count(void) {
	return (long *)g_pItemPriceTable;
}

void itemtbl_free(void) {
	my_free(g_pItemPriceTable);
	_freemem(g_pItemDefTable);
	g_pItemPriceTable = (unsigned long *)0x0;
	g_pItemDefTable = (ItemRecord far *)0x0;
	return;
}

int itemtbl_load(void) {
	ResFile *fp;
	int size;

	if (g_pItemDefTable == (ItemRecord far *)0) {

		size = 0x2b7a;
		fp = res_fopen("OBJINFO.DAT", "rb");
		g_pItemDefTable = (ItemRecord far *)alloc_far((long)size, 0);
		res_fread_far(g_pItemDefTable, 1, (long)size, fp);
		res_fclose(fp);
		g_pItemPriceTable = (unsigned long *)my_malloc(0x228);
		return 1;
	}
	return 0;
}

long itemtbl_compute_value(ItemSlot far *slot) {
	long value;
	ItemRecord far *rec;
	int far *sub;

	rec = g_pItemDefTable + slot->item_id;
	value = g_pItemPriceTable[slot->item_id];
	if (slot->item_id == 0x85) {

		sub = (int far *)((char far *)g_pItemDefTable + 0x2b20);
		value = sub[slot->condition];
	} else if (value >= 0) {
		if (rec->wFlags & 0x1000) {
			value = value * itemtbl_slot_value_modifier(slot) / 100L;
		} else if (rec->wFlags & 0xa000) {
			value = value * slot->condition / (long)(unsigned long)rec->bCharges_per_use;
		}
	}
	if ((long)g_pItemPriceTable[slot->item_id] >= 0) {
		if (value <= 1) {
			value = 1;
		}
	}
	return value;
}

int itemtbl_inv_count_by_kind(Actor far *inv, unsigned int kind) {
	int total;
	int i;

	i = total = 0;
	for (; i < (int)inv->itemCount; i++) {
		if (ACTOR_ITEM(inv, i).item_id == kind) {
			if (ACTOR_ITEM(inv, i).condition != 0) {
				total += ACTOR_ITEM(inv, i).condition;
			} else {
				total++;
			}
		}
	}
	return total;
}

int itemtbl_partySize_by_kind(unsigned int kind) {
	int n;
	int slot;
	int total;

	total = 0;
	g_gameState.nEvtArgActor0 = g_gameState.activeParty[0];
	for (slot = 0; slot < g_gameState.partySize; slot = slot + 1) {
		if (0 <
			(n = itemtbl_inv_count_by_kind(gstate_party_member_record(slot)->actor_record, kind))) {
			g_gameState.nEvtArgActor0 = g_gameState.activeParty[slot];
			total += n;
		}
	}
	total += itemtbl_inv_count_by_kind(g_gameState.shared_inventory, kind);
	return total;
}

int far itemtbl_slot_value_modifier(ItemSlot far *slot) {
	ItemRecord far *rec;
	int val;

	rec = itemtbl_record_ptr(slot);
	val = (rec->wFlags & 0x1000) ? slot->condition : 100;
	if (slot->flags & 0x2000) {
		val = (val * 6) / 4;
	}
	if (slot->flags & 0x4000) {
		val = (val * 7) / 4;
	}
	if (slot->flags & 0x8000) {
		val = (val << 3) / 4;
	}
	if (slot->flags & 0x10) {
		val = 0;
	}
	return val;
}

int itemtbl_inv_consume_one_by_kind(Actor far *inv, unsigned int kind) {
	int old_count;
	int i;

	inv->needsFlush = TRUE;
	for (i = 0; i < (int)inv->itemCount; i++) {
		if (ACTOR_ITEM(inv, i).item_id != kind || kind == 0x54) {
			continue;
		}
		if (ACTOR_ITEM(inv, i).condition > 1) {
			ACTOR_ITEM(inv, i).condition--;
			return 1;
		}
		{
			int wf;
			wf = g_pItemDefTable ? (int)g_pItemDefTable[kind].wFlags : 0;
			if ((wf & 0x2000) && !(wf & 0x10)) {
				old_count = ACTOR_ITEM(inv, i).condition;
				ACTOR_ITEM(inv, i).condition = 0;
				if (old_count != 0) {
					return 1;
				}
			} else {
				cmbinv_actor_inv_remove_item(inv, ACTOR_ITEMS(inv) + i);
				return 1;
			}
		}
	}
	return 0;
}

int itemtbl_pty_consum_one_kind(unsigned int kind) {
	int slot;

	g_gameState.nEvtArgActor0 = g_gameState.activeParty[0];
	for (slot = 0; slot < g_gameState.partySize; slot++) {
		if (itemtbl_inv_consume_one_by_kind(gstate_party_member_record(slot)->actor_record, kind) !=
			0) {
			g_gameState.nEvtArgActor0 = g_gameState.activeParty[slot];
			return 1;
		}
	}
	return 0;
}

} // namespace Src
} // namespace Krondor

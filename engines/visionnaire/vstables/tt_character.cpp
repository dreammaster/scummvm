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

#include "visionnaire/vstables/records.h"

#include <cstdlib>
#include <cstring>

#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

static bool sameId(const TVisObjRef &ref, const TVisionaireObject *object) {
	return std::memcmp(ref.GetId(), object->GetId(), 4) == 0;
}

// Adds an item to the inventory (false if the character already has it).
bool TTCharacter::AddItem(const TVisObjRef &item, bool scrollIntoView) {
	TVList items;

	GetLinks(kCharacterItems, TypeOrder::kValue0, items);
	for (TVisionaireObject *existing : items) {
		if (sameId(item, existing))
			return false;
	}

	items.push_back(item);
	SetValue(kCharacterItems, items, true);

	if (!scrollIntoView)
		return true;

	TVList interfaces;
	GetLinks(kCharacterInterfaces, TypeOrder::kValue0, interfaces);
	for (TVisionaireObject *object : interfaces) {
		TVisObjRef interfaceRef(object);
		TVList buttons;
		int itemButtons = 0;

		interfaceRef.GetLinks(kInterfaceButtons, TypeOrder::kValue0, buttons);
		for (TVisionaireObject *button : buttons) {
			if (button->GetInt(kButtonType) == 0)
				itemButtons++;
		}
		if (itemButtons == 0)
			continue;

		int step = std::abs(interfaceRef.GetInt(kInterfaceScrollStepSize));
		int scroll = interfaceRef.GetInt(kInterfaceItemsScrollPosition);

		if (step != 0 && itemButtons + scroll < (int)items.size()) {
			do {
				scroll += step;
			} while (itemButtons + scroll < (int)items.size());
			interfaceRef.SetValue(kInterfaceItemsScrollPosition, scroll, TSendEventEnum::kSendEvent);
		}
		break;
	}
	return true;
}

// Adds the items the character doesn't have yet.
void TTCharacter::AddItems(const TVList &newItems) {
	TVList items;

	GetLinks(kCharacterItems, TypeOrder::kValue0, items);
	for (TVisionaireObject *item : newItems) {
		bool found = false;

		for (TVisionaireObject *existing : items) {
			if (std::memcmp(item->GetId(), existing->GetId(), 4) == 0) {
				found = true;
				break;
			}
		}
		if (!found)
			items.push_back(TVisObjRef(item));
	}

	SetValue(kCharacterItems, items, true);
}

// The ids of the items in CharacterItems are compared with the id of the item.
bool TTCharacter::HasItem(const TVisObjRef &item) const {
	TVList items;

	GetLinks(kCharacterItems, TypeOrder::kValue0, items);
	for (TVisionaireObject *existing : items) {
		if (sameId(item, existing))
			return true;
	}

	return false;
}

bool TTCharacter::RemoveItem(const TVisObjRef &item) {
	TVList items;

	GetLinks(kCharacterItems, TypeOrder::kValue0, items);
	for (TVList::iterator it = items.begin(); it != items.end(); ++it) {
		if (sameId(item, *it)) {
			items.erase(it);
			SetValue(kCharacterItems, items, true);
			return true;
		}
	}
	return false;
}

} // End of namespace Visionnaire

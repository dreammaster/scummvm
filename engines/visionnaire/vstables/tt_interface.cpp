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

#include <cstring>

#include "visionnaire/vstables/tt_button.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

// Makes the next command button (one that is a command and active) after the active one - in the order of the
// buttons, wrapping around - the active command.
void TTInterface::SetNextCommand() {
	TVisObjRef active = GetLink(kInterfaceActiveCommand);
	TVList buttons;

	GetLinks(kInterfaceButtons, TypeOrder::kValue1, buttons);

	TVList::iterator current = buttons.begin();
	while (current != buttons.end() && std::memcmp(active.GetId(), (*current)->GetId(), 4) != 0)
		++current;
	if (current == buttons.end())
		return;

	TVList::iterator next = current + 1;
	for (; next != buttons.end(); ++next) {
		TTButton button((TVisObjRef(*next)));

		if (button.IsCommand() && button.IsActive())
			break;
	}

	if (next == buttons.end()) {
		// wrap around: from the first button up to the active one
		for (next = buttons.begin(); next != buttons.end(); ++next) {
			if (std::memcmp(active.GetId(), (*next)->GetId(), 4) == 0)
				break;

			TTButton button((TVisObjRef(*next)));

			if (button.IsCommand() && button.IsActive())
				break;
		}
	}

	if (next == buttons.end() || std::memcmp(active.GetId(), (*next)->GetId(), 4) == 0)
		return;

	SetLink(kInterfaceActiveCommand, TVisObjRef(*next), true);
}

} // End of namespace Visionnaire

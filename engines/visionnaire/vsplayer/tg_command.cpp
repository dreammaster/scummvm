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

#include "visionnaire/vsplayer/tg_command.h"

#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

// A click (mouse event 1, 3 or 4) makes the command the active one of the interface.
void TGCommand::ExecuteEvent(TGEventInfo &info) {
	if (info.mouseEvent == 1 || info.mouseEvent == 3 || info.mouseEvent == 4) {
		TVisObjRef panel = _objRef.GetParent();

		panel.SetLink(kInterfaceActiveCommand, _objRef, true);
	}

	TManagedObject::ExecuteEvent(info);
}

bool TGCommand::IsStandardCommand() const {
	return _objRef.GetParent().GetLink(kInterfaceStandardCommand) == _objRef;
}

} // End of namespace Visionnaire

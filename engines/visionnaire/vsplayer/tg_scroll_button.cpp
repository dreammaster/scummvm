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

#include "visionnaire/vsplayer/tg_scroll_button.h"

#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

TGScrollButton::TGScrollButton(const TVisObjRef &ref, TGInterface *owner) : THButton(ref, owner) {
	_scrollsBack = (_objRef.GetInt(kButtonType) == 1);
}

// For a click (mouse event 1, 3 or 4) the scroll position of the interface the button is in moves by one step,
// forward or back.
void TGScrollButton::ExecuteEvent(TGEventInfo &info) {
	if (info.mouseEvent == 1 || info.mouseEvent == 3 || info.mouseEvent == 4) {
		TVisObjRef panel = _objRef.GetParent();
		int position = panel.GetInt(kInterfaceItemsScrollPosition);
		int step = panel.GetInt(kInterfaceScrollStepSize);

		panel.SetValue(kInterfaceItemsScrollPosition, _scrollsBack ? position - step : position + step,
		               TSendEventEnum::kSendEvent);
	}

	TManagedObject::ExecuteEvent(info);
}

void TGScrollButton::HandlePostExecution(TGEventInfo &/*info*/, const TGActionInfo &/*actionInfo*/) {
}

} // End of namespace Visionnaire

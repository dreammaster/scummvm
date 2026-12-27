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

#include "visionnaire/vsplayer/handlers/th_interface.h"

#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

// TGameControl implements everything used from it here, but g_pGameControl is only
// declared as TMasterControl* (app_globals.h) - the same cast the other classes use.
static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

THInterface::THInterface(const TVisObjRef &object) : TGInterface(object) {
	_ref.RegisterEventHandler(this, TEventEnum::kChanged);
}

THInterface::~THInterface() {
	_ref.UnRegisterEventHandler(this);
}

void THInterface::OnEvent(TEventEnum /*event*/, int field, TVisionaireObject * /*object*/) {
	switch (field) {
	case kInterfaceVisibility:
		SetDestAlpha(_ref.GetInt(kInterfaceVisibility), 0);
		break;
	case kInterfaceDestVisibility:
		SetDestAlpha(_ref.GetInt(kInterfaceDestVisibility), _ref.GetInt(kInterfaceTimeToDestVisibility));
		break;
	case kInterfaceVisible:
		UpdateActiveStatus();
		gameControl()->AdjustInterfacesOnScreen(true, this);
		break;
	case kInterfaceDisplacement:
	case kInterfaceSize:
	case kInterfaceOffset:
		gameControl()->AdjustInterfacesOnScreen(false, this);
		break;
	case kInterfaceActiveCommand:
		SetActiveCommand(_ref.GetLink(kInterfaceActiveCommand), true);
		break;
	case kInterfaceItemsScrollPosition: {
		// the scroll position stays at an item
		int position = _ref.GetInt(kInterfaceItemsScrollPosition);

		if (position < 0 || _items.empty())
			_ref.SetValue(kInterfaceItemsScrollPosition, 0, TSendEventEnum::kNoEvent);
		else if (position >= (int)_items.size())
			_ref.SetValue(kInterfaceItemsScrollPosition, (int)_items.size() - 1, TSendEventEnum::kNoEvent);

		TestActiveObjects();
		break;
	}
	default:
		break;
	}
}

} // End of namespace Visionnaire

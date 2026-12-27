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

#ifndef VISIONNAIRE_VSPLAYER_MANAGED_TM_SAVEGAME_AREA_H
#define VISIONNAIRE_VSPLAYER_MANAGED_TM_SAVEGAME_AREA_H

#include "visionnaire/vsplayer/managed/t_managed_object.h"

namespace Visionnaire {

class TMSavegameArea : public TManagedObject {
public:
	explicit TMSavegameArea(const wxRect &rect) {
		_bypassReachCheck = true;
		_boundingRect = rect;
		_skipFinalPostExecution = true;
		_hasActionTypeFallback = false;
	}

	void GetActionList(TVList &/*outActions*/) const override {
	}
	void ExecuteEvent(TGEventInfo &/*info*/) override {
	}
	bool IsInside(const wxPoint &pt) const override {
		if (!_active)
			return false;
		return _boundingRect.Contains(pt);
	}
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_MANAGED_TM_SAVEGAME_AREA_H

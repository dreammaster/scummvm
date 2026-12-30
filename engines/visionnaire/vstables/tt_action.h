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

#ifndef VISIONNAIRE_VSTABLES_TT_ACTION_H
#define VISIONNAIRE_VSTABLES_TT_ACTION_H

#include "visionnaire/datastruct/type_grp.h"

#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/vsplayer/actions/tg_action_info.h"

namespace Visionnaire {

class TTAction : public TVisObjRef {
public:
	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);

	TTAction() = default;
	explicit TTAction(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	// The action's command, type and fixture.
	TVisObjRef GetCommand() const;
	int GetTypeAction() const;
	TVisObjRef GetFixture() const;

	// The names a new action gets by where it hangs.
	static wxString *strAction;
	static wxString *strRightClickAction;
	static wxString *strStartAction;

	// True for exactly the 16 literal values this enumerates; false for everything else.
	static bool IsImmediateExecutionType(TypeActionExecution type) {
		switch (static_cast<int>(type)) {
		case 1:
		case 2:
		case 7:
		case 13:
		case 15:
		case 16:
		case 18:
		case 19:
		case 20:
		case 22:
		case 24:
		case 26:
		case 28:
		case 34:
		case 35:
		case 36:
			return true;
		default:
			return false;
		}
	}

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSTABLES_TT_ACTION_H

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

#include "visionnaire/vsplayer/t_scene_action_area.h"

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vsplayer/tg_scene.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

TSceneActionArea::TSceneActionArea(const TVisObjRef &ref) : TVisObjRef(ref), _executeAlways(false) {
	Std::vector<wxPoint> points;

	GetPoints(kActionAreaPolygon, points);
	if (!CreatePolygonsFromPointList(points, _polygons) && wxLog::loglevel > 0) {
		wxLog::logexpanded("Illegal polygon border for action area '%s' (id: %d)", GetNameWithParents(3).mb_str().c_str(),
		                   GetObjectPointer()->GetId24());
	}

	_bounds = GetBoundingBox(_polygons);

	TVList actions;
	GetLinks(kActionAreaActions, TypeOrder::kValue0, actions);
	for (TVisionaireObject *action : actions) {
		if (action->GetBool(kAreaActionExecuteAlways)) {
			_executeAlways = true;
			break;
		}
	}
}

bool TSceneActionArea::CanTrigger(const TVisObjRef &character) const {
	if (!_executeAlways) {
		TGScene *scene = static_cast<TGameControl *>(g_pGameControl)->GetScene();

		if (!(character.GetLink(kCharacterScene) == scene->GetRef()))
			return false;
	}

	TVList actions;
	GetLinks(kActionAreaActions, TypeOrder::kValue0, actions);
	for (TVisionaireObject *action : actions) {
		TVisObjRef actionRef(action);
		TVisObjRef actionCharacter = actionRef.GetLink(kAreaActionCharacter);

		if (actionCharacter.IsAnyObject())
			return true;
		if (!actionCharacter.IsEmpty() && actionCharacter == character)
			return true;
	}
	return false;
}

bool TSceneActionArea::IsInside(const wxPoint &point) const {
	if (!_bounds.Contains(point))
		return false;

	return IsPointInsidePolygon(point, _polygons);
}

} // End of namespace Visionnaire

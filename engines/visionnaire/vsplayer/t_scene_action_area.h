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

#ifndef VISIONNAIRE_VSPLAYER_T_SCENE_ACTION_AREA_H
#define VISIONNAIRE_VSPLAYER_T_SCENE_ACTION_AREA_H

#include "visionnaire/baselib/t_polygon_list.h"
#include "visionnaire/datastruct/vis_obj_ref.h"

namespace Visionnaire {

class TSceneActionArea : public TVisObjRef {
public:
	explicit TSceneActionArea(const TVisObjRef &ref);
	~TSceneActionArea() = default;

	/**
	 * Whether one of the area's actions can be triggered by this character: one that executes always needs
	 * nothing, the others need the character to be in the current scene; then the action's character must be any
	 * character or this one.
	 */
	bool CanTrigger(const TVisObjRef &character) const;
	/** Whether the point is within the area. */
	bool IsInside(const wxPoint &point) const;

private:
	TPolygonList _polygons;
	wxRect _bounds;
	bool _executeAlways;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_T_SCENE_ACTION_AREA_H

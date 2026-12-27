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

#ifndef VISIONNAIRE_VSTABLES_TT_SCENE_H
#define VISIONNAIRE_VSTABLES_TT_SCENE_H

#include "common/std/list.h"
#include "common/std/vector.h"
#include "visionnaire/datastruct/type_grp.h"

#include "visionnaire/baselib/t_char_holder.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TVisionaireGame;

class TTScene : public TVisObjRef {
public:
	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);

	TTScene() = default;
	explicit TTScene(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	/** The first two points of the scene's points as a rectangle - the x and y of the first, then the x and y of the
	 *  second in the place of the width and the height (the points are -1, -1 where there are none). */
	wxRect GetLoadingRect();
	/** The name of the scene in the current text language (empty for an empty reference). */
	wxString GetNameLanguage() const;
	/** The files of the sounds that the actions of the scene start (the commands to play a sound, the scene music, loop a sound
	 *  and set the walking sound); the vector is emptied first. */
	void GetSoundsOnScene(Std::vector<TCharHolder> &sounds) const;
	/** The lines of the console's list of the scenes (by name): the name, the id, menu or playable, the brightness, the music. */
	static void PrintScenes(Std::list<wxString> &lines, TVisionaireGame &game);
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSTABLES_TT_SCENE_H

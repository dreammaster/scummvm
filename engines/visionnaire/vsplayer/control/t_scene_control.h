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

#ifndef VISIONNAIRE_VSPLAYER_CONTROL_T_SCENE_CONTROL_H
#define VISIONNAIRE_VSPLAYER_CONTROL_T_SCENE_CONTROL_H

#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vsplayer/tg_scene.h"

namespace Visionnaire {

class TGCharacter;

class TSceneControl {
public:
	TSceneControl();
	~TSceneControl();

	TGScene *GetScene() const;
	TGScene *GetScene();
	void Draw();
	void Set(const TVisObjRef &scene);

	void ShowScene(TVisObjRef &scene, bool immediate, bool flag);

	void ChangeScene(const TVisObjRef &character, const TVisObjRef &target, bool immediate, int direction);
	void ChangeScene(const TVisObjRef &character, TVisObjRef &scene, bool immediate, const wxPoint &pos,
	                 int direction);

	void GetLastPlayableSceneParams(TVisObjRef &outScene, wxPoint &outPos) const;

	bool FadingToNewScene() const;
	// The scene currently mid-fade-out, not the current one.
	bool OldSceneIsMenu() const;

	void SetNextStartScrollPos(const wxPoint &pos);

	const wxPoint &GetNextStartScrollPos() const {
		return _nextStartScrollPos;
	}
	void SetLastPlayableScrollPos(const wxPoint &pos) {
		_lastPlayableScrollPos = pos;
	}
	void SetNextStartScrollPosFromLastPlayable() {
		_nextStartScrollPos = _lastPlayableScrollPos;
	}
	void SetCurrentSceneRef(const TVisObjRef &ref) {
		_ref = ref;
	}
	TGScene *GetOldScene() const {
		return _oldScene;
	}

private:
	void ToScene(bool fade, TVisObjRef &scene, const TVisObjRef &character, const wxPoint &pos,
	             int direction, bool flag);

	// {-1, -1}.
	wxPoint _nextStartScrollPos{-1, -1};
	TVisObjRef _ref;
	wxPoint _lastPlayableScrollPos;
	bool _fadingToNewScene = false;
	// Gates whether Draw() below also draws _oldScene at all - distinct from both _fadingToNewScene above and
	// _drawingOldScene below.
	bool _hasOldScene = false;
	bool _drawingOldScene = false;
	TGScene *_currentScene = nullptr;
	TGScene *_oldScene = nullptr;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_CONTROL_T_SCENE_CONTROL_H

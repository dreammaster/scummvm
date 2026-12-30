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

#ifndef VISIONNAIRE_VSPLAYER_TG_SCENE_H
#define VISIONNAIRE_VSPLAYER_TG_SCENE_H

#include "common/std/list.h"
#include "common/std/map.h"
#include "common/std/vector.h"
#include "visionnaire/vsplayer/particles_game.h"
#include "visionnaire/graphicslib/particle_haduken.h"
#include "visionnaire/vsplayer/t_paint_control.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/graphicslib/picture.h"

namespace Visionnaire {

class TGCharacter;
class TManagedObject;
class TMSavegame;
class TMSavegameArea;
class TSceneActionArea;

class TGScene : public TPaintControl {
public:
	TGScene();
	~TGScene() override;

	void Prepare() override;
	void Draw() override;

	const TVisObjRef &GetRef() const {
		return _ref;
	}
	void SetRef(const TVisObjRef &ref) {
		_ref = ref;
	}

	void Clear();
	void EndScene();
	void BeginScene();
	void BeforeFade();
	bool IsMenu() const;

	// Builds the scene's own objects and savegame-slot click areas (see
	// SetScene()'s own comment in the .cpp), then characters and draw order.
	void SetScene();
	void InitialiseBackground();
	void SetCurrentLightmap();
	const TPictureIO &GetLightMap() const {
		return _lightmap;
	}
	float GetBrightness() const {
		return _brightness;
	}
	// Per-pixel lightmap colour at a screen position, tinted for `object`; with a Lua lightmap callback (set by
	// graphics.lightmapCallback) the function may replace the colour.
	unsigned int GetTint(const TVisObjRef &object, const wxPoint &pos) const;

	/** The name of the Lua function that may change the colour of a lightmap pixel (empty: none). */
	static Common::String *LuaLightmapCallback;

	// Looks the object up by id in the draw-order index.
	TManagedObject *GetObject(const TVisObjRef &object) const;
	// The topmost object under a screen position.
	TManagedObject *GetObject(const wxPoint &pos) const;

	Std::vector<TGCharacter *> &GetCharacters();
	void SetCharacters();
	void SetCharacter(const TVisObjRef &character, const TVisObjRef &scene, const wxPoint &pos, int direction);
	void SetCharacter(const TVisObjRef &character, const TVisObjRef &scene, int direction);
	void InitialiseCharacter(const TVisObjRef &character, const wxPoint &pos, int direction,
	                         const TVisObjRef &scene);

	// Called once per frame by TGameControl::Update().
	void SortAllObjects();

	// The savegame-slot-picker scene (a "load game" menu) tracks which slot is currently selected/hovered.
	TMSavegame *GetSelectedSavegame(bool create);
	TMSavegame *GetSavegameAt(const wxPoint &pos) const;
	void DeleteSelectedSavegame();
	void SelectSavegame(const wxPoint &pos);
	void SetSelectedSavegame(int index);
	/** The savegame-picker state that the scripts read (`system.savegamesCount`, `selectedSavegame`,
	 *  `savegamesScrollPos`). */
	int GetSavegameCount() const {
		return static_cast<int>(_savegames.size());
	}
	int GetSelectedSavegameIndex() const {
		return _selectedSavegame;
	}
	int GetFirstVisibleSavegame() const {
		return _firstVisibleSavegame;
	}
	void ScrollSavegames(bool backwards);
	void SetActiveSavegames();
	void SetSavegames();
	void ClearSavegames();

	// Snoop animations ("peek at what's hidden" overlays) fade in and out
	// over a duration, driven once per frame by UpdateSnoopAnimAlpha().
	void ShowSnoopAnimations(bool show, int durationMs);
	void UpdateSnoopAnimAlpha();
	float GetSnoopAnimAlpha() const {
		return _snoopAlpha;
	}

	// Modeled as static, same pattern as TGAction/ TGAnimation's entry points.
	static void InitActionAreas();
	static void ClearActionAreas();
	static Std::list<TSceneActionArea *> *GetActionAreas(const TVisObjRef &scene);

protected:
	TVisObjRef _ref;
	float _brightness = 1.0f;

private:
	static uint32 objectKey(const TVisObjRef &ref);
	int visibleSavegameEnd() const;
	void appendToDrawList(TManagedObject *object);
	void setSavegamesActive();

	static Std::unordered_map<int, Std::list<TSceneActionArea *> *> *s_sceneActionAreas;

	TPictureIO _background;
	TPictureIO _lightmap;
	float _lightmapScaleX = 0.0f;
	float _lightmapScaleY = 0.0f;
	bool _hasParticles = false;
	bool _particlesFromLua = false;
	TGParticleSystem _particleSystem;
	ParticleContainer *_particleContainer = nullptr;
	TTimer _particleTimer;

	Std::vector<TManagedObject *> _objects;
	Std::vector<TGCharacter *> _characters;
	Std::vector<TManagedObject *> _drawList;
	Std::unordered_map<uint32, int> _drawIndex;

	Std::vector<TMSavegame *> _savegames;
	Std::vector<TMSavegameArea *> _savegameAreas;
	int _slotWidth = 0;
	int _slotHeight = 0;
	int _selectedSavegame = 0;
	int _firstVisibleSavegame = 0;

	// 0 = hidden, 1 = fading in, 2 = shown, 3 = fading out.
	int _snoopState = 0;
	int _snoopDurationMs = 0;
	TTimer _snoopTimer;
	float _snoopAlpha = 0.0f;
	float _snoopFromAlpha = 0.0f;
	float _snoopToAlpha = 0.0f;

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_TG_SCENE_H

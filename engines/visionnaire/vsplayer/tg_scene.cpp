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

#include "visionnaire/vsplayer/tg_scene.h"
#include "visionnaire/baselib/sort.h"

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vsplayer/actions/tg_action.h"
#include "visionnaire/vsplayer/handlers/th_object.h"
#include "visionnaire/vsplayer/tg_character.h"
#include "visionnaire/vsplayer/managed/tm_savegame.h"
#include "visionnaire/vsplayer/managed/tm_savegame_area.h"
#include "visionnaire/vsplayer/t_scene_action_area.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/vscommon/scripting/argument.h"
#include "visionnaire/vscommon/scripting/lua.h"
#include "visionnaire/vscommon/scripting/particles.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

Std::unordered_map<int, Std::list<TSceneActionArea *> *> *TGScene::s_sceneActionAreas = nullptr;

TGScene::TGScene() {
	_selectedSavegame = -1;
}

TGScene::~TGScene() {
	delete _particleContainer;
	_particleContainer = nullptr;
	Clear();
}

// One past the last savegame slot that's both shown and has a click area to
// show it in (the loop bound Prepare()/Draw() use identically).
int TGScene::visibleSavegameEnd() const {
	return MIN(static_cast<int>(_savegames.size()),
	                static_cast<int>(_savegameAreas.size()) + _firstVisibleSavegame);
}

// One "Preparing Scene" label set around the whole method (g_loadingState), the background picture refreshed,
// every currently visible savegame slot's screenshot rect set and its own Prepare() run, then every scene
// object's Prepare().
void TGScene::Prepare() {
	g_loadingState = "Preparing Scene";
	if (IsActive()) {
		_background.RefreshSprite(false);

		int visibleEnd = visibleSavegameEnd();
		for (int i = _firstVisibleSavegame; i < visibleEnd; i++) {
			TMSavegame *savegame = _savegames.at(i);
			savegame->SetScreenshotRect(_savegameAreas[i - _firstVisibleSavegame]->GetBoundingRect());
			savegame->Prepare();
		}

		for (TManagedObject *object : _drawList)
			object->Prepare();
	}
	g_loadingState = "Loading";
}

// The particle effect is drawn through the backend's SetOffset() (by the negated scroll position, before and
// after) and Draw(TParticleSystem &), which draw nothing here (the GL backend's).
void TGScene::Draw() {
	if (!IsActive())
		return;

	SetCurrent();

	unsigned int color = 0xFFFFFFFF;
	if (_brightness != 1.0f) {
		unsigned int level = static_cast<unsigned char>(static_cast<int>(_brightness * 255.0f));
		color = 0xFF000000 | level | (level << 8) | (level << 16);
	}

	// The original's `defaultShader` substitution only takes effect when the global is nonzero.
	int shader = _ref.GetInt(kSceneShaderSet);
	if (shader == -1 && defaultShader != 0)
		shader = defaultShader;
	ShaderCallback(shader, &_ref);
	_background.SetShader(shader);
	_background.Draw(1.0f, color);

	int visibleEnd = visibleSavegameEnd();
	for (int i = _firstVisibleSavegame; i < visibleEnd; i++) {
		TMSavegame *savegame = _savegames.at(i);
		savegame->SetScreenshotRect(_savegameAreas[i - _firstVisibleSavegame]->GetBoundingRect());
		savegame->Draw();
	}

	for (TManagedObject *object : _drawList)
		object->Draw();

	for (int i = _firstVisibleSavegame; i < visibleEnd; i++) {
		TMSavegame *savegame = _savegames.at(i);
		savegame->SetScreenshotRect(_savegameAreas[i - _firstVisibleSavegame]->GetBoundingRect());
		savegame->DrawText();
	}

	if (_hasParticles) {
		if (_particlesFromLua && _particleContainer) {
			_particleContainer->Update(false, vec2(), 0.016666668f, true);

			const FloatPoint &scroll = gameControl()->GetScene()->GetFloatScrollPos();

			graphics->SetOffset(-scroll.x, -scroll.y);
			graphics->MultiplyByMatrix1();
			_particleContainer->Draw();
			graphics->SetOffset(0.0f, 0.0f);
		} else {
			long elapsed = _particleTimer.GetTime();
			if (elapsed > 24) {
				do {
					elapsed -= 25;
					_particleSystem.IncTime();
				} while (elapsed > 25);
				_particleTimer.SetTime();
				_particleTimer.AdjustTimer(-elapsed);
			}

			graphics->Draw(_particleSystem, false, true);
		}
	}

	for (TManagedObject *object : _drawList)
		object->DrawSnoopAnimation();
}

// Frees every scene object that isn't being kept alive by a lifetime counter (characters, which are not owned by
// the scene, are left alone), then forgets the objects, draw order and index, and frees every savegame slot.
void TGScene::Clear() {
	for (TManagedObject *object : _objects) {
		if (object->GetLifetime() > 0)
			continue;
		delete object;
	}
	_objects.clear();
	_drawList.clear();
	_drawIndex.clear();

	for (TMSavegameArea *area : _savegameAreas)
		delete area;
	_savegameAreas.clear();

	for (TMSavegame *savegame : _savegames)
		delete savegame;
	_savegames.clear();
}

// The scene's own "scene finished" actions (every action link of field 0x14F whose type field 0x9F is 32) run,
// then both pictures and the particle state are released.
void TGScene::EndScene() {
	_background.RemoveSprite();
	_lightmap.Clear();

	TVList links;
	if (!_ref.IsEmpty())
		_ref.GetLinks(kSceneActions, TypeOrder::kValue1, links);

	for (TVisionaireObject *link : links.items) {
		if (link->GetInt(kActionExecutionType) != 0x20)
			continue;
		TGAction *action = TGAction::AddRunningAction(TVisObjRef(*link));
		if (action)
			action->Execute(false, nullptr);
	}

	_particleSystem.Clear();
	delete _particleContainer;
	_particleContainer = nullptr;
}

void TGScene::ClearSavegames() {
	for (TMSavegameArea *area : _savegameAreas)
		delete area;
	_savegameAreas.clear();

	for (TMSavegame *savegame : _savegames)
		delete savegame;
	_savegames.clear();
}

// The topmost object under a position - the draw order walked back to front, each object asked whether it's hit
// (with the object manager's current detection settings), in this scene's own coordinates.
TManagedObject *TGScene::GetObject(const wxPoint &pos) const {
	if (!IsActive())
		return nullptr;

	TGDetectInfo info;
	gameControl()->GetObjectManager()->GetDetectInfo(info);
	wxPoint relative = GetRelativePoint(pos);

	for (auto it = _drawList.rbegin(); it != _drawList.rend(); ++it) {
		if ((*it)->IsInside(relative, info))
			return *it;
	}
	return nullptr;
}

Std::vector<TGCharacter *> &TGScene::GetCharacters() {
	return _characters;
}

// Puts a character into a scene.
void TGScene::InitialiseCharacter(const TVisObjRef &character, const wxPoint &pos, int direction,
                                  const TVisObjRef &scene) {
	TGCharacter *gameCharacter = gameControl()->GetCharacter(character);

	if (pos == wxPoint{-1, -1} || pos == wxPoint{0, 0}) {
		TVList links;
		_ref.GetList(kSceneObjects, links);
		if (links.size() != 0 && !links.front()->IsEmpty()) {
			wxPoint start = *links.front()->GetPoint(kObjectPosition);
			if (start.x > 0 && start.y > 0) {
				gameCharacter->AssignToScene(scene, start, direction);
				return;
			}
		}
	}

	gameCharacter->AssignToScene(scene, pos, direction);
}

void TGScene::BeforeFade() {
	Prepare();
}

bool TGScene::IsMenu() const {
	return _ref.GetBool(kSceneIsMenu);
}

uint32 TGScene::objectKey(const TVisObjRef &ref) {
	const uint8 *id = ref.GetId();
	return id[0] | (id[1] << 8) | (id[2] << 16) | (static_cast<uint32>(id[3]) << 24);
}

// Looks an object up by its data record's id in the draw-order index; null when absent.
TManagedObject *TGScene::GetObject(const TVisObjRef &object) const {
	auto it = _drawIndex.find(objectKey(object));
	if (it == _drawIndex.end())
		return nullptr;
	return _drawList[it->_value];
}

// Fades the "snoop" overlay in (show) or out (!show) over durationMs, restarting from wherever an unfinished
// fade in the opposite direction had got to - the fraction of the old duration already elapsed becomes the new
// fade's starting point and shortens its duration.
void TGScene::ShowSnoopAnimations(bool show, int durationMs) {
	if (show) {
		if (_snoopState != 0 && _snoopState != 3)
			return;
		bool wasFadingOut = _snoopState == 3;

		_snoopFromAlpha = 0.0f;
		_snoopToAlpha = 1.0f;
		if (wasFadingOut) {
			long elapsed = _snoopTimer.GetTime();
			if (elapsed < _snoopDurationMs) {
				double ratio = static_cast<double>(elapsed) / static_cast<double>(_snoopDurationMs);
				_snoopFromAlpha = 1.0f - static_cast<float>(ratio);
				_snoopDurationMs = static_cast<int>(durationMs * ratio);
			} else {
				_snoopDurationMs = durationMs;
			}
		} else {
			_snoopDurationMs = durationMs;
		}

		_snoopState = 1;
		_snoopTimer.SetTime();
		for (TManagedObject *object : _drawList)
			object->ShowSnoopAnimation(true);
	} else {
		if (_snoopState != 1 && _snoopState != 2)
			return;
		bool wasFadingIn = _snoopState == 1;

		_snoopFromAlpha = 1.0f;
		_snoopToAlpha = 0.0f;
		if (wasFadingIn) {
			long elapsed = _snoopTimer.GetTime();
			if (elapsed < _snoopDurationMs) {
				double ratio = static_cast<double>(elapsed) / static_cast<double>(_snoopDurationMs);
				_snoopFromAlpha = static_cast<float>(ratio);
				_snoopDurationMs = static_cast<int>(durationMs * ratio);
			} else {
				_snoopDurationMs = durationMs;
			}
		} else {
			_snoopDurationMs = durationMs;
		}

		_snoopState = 3;
		_snoopTimer.SetTime();
	}
}

// per-frame step of the fade above. Once the alpha has reached its target, a finished fade-in becomes "shown"
// and a finished fade-out hides every object's snoop animation again.
void TGScene::UpdateSnoopAnimAlpha() {
	if (_snoopAlpha == _snoopToAlpha) {
		if (_snoopState == 3) {
			for (TManagedObject *object : _drawList)
				object->ShowSnoopAnimation(false);
			_snoopState = 0;
		} else if (_snoopState == 1) {
			_snoopState = 2;
		}
		return;
	}

	long elapsed = _snoopTimer.GetTime();
	if (_snoopDurationMs != 0 && elapsed < _snoopDurationMs) {
		float fraction = static_cast<float>(elapsed) / static_cast<float>(_snoopDurationMs);
		_snoopAlpha = (_snoopToAlpha - _snoopFromAlpha) * fraction + _snoopFromAlpha;
	} else {
		_snoopAlpha = _snoopToAlpha;
	}
}

// Selects the slot whose click area contains `pos`, counting from the first visible slot.
void TGScene::SelectSavegame(const wxPoint &pos) {
	int index = _firstVisibleSavegame;
	for (TMSavegameArea *area : _savegameAreas) {
		if (area->IsInside(pos)) {
			_selectedSavegame = index;
			return;
		}
		index++;
	}
}

void TGScene::DeleteSelectedSavegame() {
	if (_selectedSavegame < 0 || _selectedSavegame >= static_cast<int>(_savegames.size()))
		return;

	delete _savegames[_selectedSavegame];
	_savegames.erase(_savegames.begin() + _selectedSavegame);
}

// The savegame behind whichever click area contains `pos`; null if none does or that slot has no savegame.
TMSavegame *TGScene::GetSavegameAt(const wxPoint &pos) const {
	int index = _firstVisibleSavegame;
	for (TMSavegameArea *area : _savegameAreas) {
		if (area->IsInside(pos)) {
			if (index < 0 || index >= static_cast<int>(_savegames.size()))
				return nullptr;
			return _savegames[index];
		}
		index++;
	}
	return nullptr;
}

// Moves the first visible slot by the scene's own page step (field 0x143), clamped at the start and - if that
// would run past the end - left where it was, then re-flags every savegame's own active state accordingly.
void TGScene::ScrollSavegames(bool backwards) {
	int oldFirst = _firstVisibleSavegame;
	int step = _ref.GetInt(kSceneSavegameScrollStep);

	if (backwards)
		_firstVisibleSavegame -= step;
	else
		_firstVisibleSavegame += step;
	if (_firstVisibleSavegame < 0)
		_firstVisibleSavegame = 0;
	else if (static_cast<int>(_savegames.size()) < _firstVisibleSavegame)
		_firstVisibleSavegame = oldFirst;

	setSavegamesActive();
}

void TGScene::setSavegamesActive() {
	int limit = static_cast<int>(_savegames.size()) + _firstVisibleSavegame;
	int index = 0;
	for (TMSavegame *savegame : _savegames) {
		savegame->SetActive(index >= _firstVisibleSavegame && index < limit);
		index++;
	}
}

void TGScene::SetActiveSavegames() {
	setSavegamesActive();
}

void TGScene::SetSelectedSavegame(int index) {
	_selectedSavegame = index;
}

// Loads the scene's lightmap (the per-pixel tint GetTint() reads) from the file named by field 0x226 into the
// shared lightmap memory block, remembering how much bigger/smaller it is than the background so a screen
// position can be mapped onto it; no file, or a load failure, leaves it cleared.
void TGScene::SetCurrentLightmap() {
	_lightmap.Clear();

	wxFileName path(_ref.GetPath(kSceneLightMap));
	if (!path.IsOk()) {
		_lightmap.Clear();
		return;
	}

	_lightmap.SetPath(TCharHolder(path.GetFullPath().mb_str()));
	_lightmap.SetMemoryBlock(graphics->GetLightMapMemBlock());

	wxFileName normalized = path;
	normalized.NormalizePath();
	if (_lightmap.LoadPicture(normalized, static_cast<TPictureIO::eLoadSetting>(2))) {
		_lightmapScaleX = static_cast<float>(_lightmap.GetWidth()) / static_cast<float>(_background.GetWidth());
		_lightmapScaleY = static_cast<float>(_lightmap.GetHeight()) / static_cast<float>(_background.GetHeight());
	} else {
		_lightmap.Clear();
	}
}

// Sets up this scene as the current one.
void TGScene::InitialiseBackground() {
	TSceneControl *sceneControl = gameControl()->GetSceneControl();
	if (!sceneControl->OldSceneIsMenu())
		sceneControl->SetLastPlayableScrollPos(sceneControl->GetOldScene()->GetScrollPos());

	_background.Set(_ref.GetSprite(kSceneSprite));
	_background.RefreshSprite(false);
	SetCurrentLightmap();
	_brightness = static_cast<float>(_ref.GetInt(kSceneBrightness)) / 100.0f;

	int windowWidth, windowHeight;
	gameControl()->GetWindowSize(&windowWidth, &windowHeight);
	SetVisibleSize(windowWidth, windowHeight);

	wxRect worktop = *_ref.GetRect(kSceneScrollableArea);
	SetWorktopArea(worktop, _background.GetWidth(), _background.GetHeight());
	SetIsScrollable(_ref.GetBool(kSceneScrollOnEdges));

	bool isMenu = _ref.GetBool(kSceneIsMenu);
	if (isMenu) {
		if (!sceneControl->OldSceneIsMenu()) {
			// Entering a menu from the game: freeze the game, remember (and close) any open dialog, mark
			// characters that aren't already being kept alive, and hand the menu the scroll position the game
			// was at.
			TGameControl::GetStopTime().SetTime();
			TGAction::StopRunningActions();
			TGAnimation::StopRunningAnimations();
			TGText::StopRunningTexts();

			TVisObjRef dialog = gameControl()->GetDialog()->GetTarget();
			TVisObjRef game = gameControl()->GetGameSystem()->GetGame();
			game.SetLink(kGameHiddenDialog, dialog, true);
			if (!dialog.IsEmpty())
				gameControl()->EndDialog();

			TVisObjRef game2 = gameControl()->GetGameSystem()->GetGame();
			if (game2.GetBool(kGameKeepCharacterSpritesDuringMenus)) {
				for (TGCharacter *character : _characters) {
					if (character->GetLifetime() <= 0)
						character->SetLifetime(3);
				}
			}

			sceneControl->SetNextStartScrollPosFromLastPlayable();
		}
	} else {
		if (sceneControl->OldSceneIsMenu()) {
			// Leaving a menu back into the game: resume it, and reopen the
			// dialog the menu was entered from, if any.
			TGAction::ContinueStoppedActions();
			TGAnimation::ContinueStoppedAnimations();
			TGText::ContinueStoppedTexts();
			for (TGCharacter *character : gameControl()->GetAllCharacters())
				character->AdjustTimers();

			TVisObjRef game = gameControl()->GetGameSystem()->GetGame();
			TVisObjRef dialog = game.GetLink(kGameHiddenDialog);
			if (!dialog.IsEmpty()) {
				gameControl()->StartDialog(dialog);
				TVisObjRef game2 = gameControl()->GetGameSystem()->GetGame();
				game2.ClearLink(kGameHiddenDialog, true);
			}
		}
		sceneControl->SetCurrentSceneRef(_ref);
	}

	if (sceneControl->GetNextStartScrollPos() == wxPoint{-1, -1}) {
		gameControl()->CenterScene();
	} else {
		AdjustWindowHorizontal(static_cast<float>(sceneControl->GetNextStartScrollPos().x));
		AdjustWindowVertical(static_cast<float>(sceneControl->GetNextStartScrollPos().y));
		sceneControl->SetNextStartScrollPos(wxPoint{-1, -1});
	}

	TGText::RestartTalkAnimations(_ref);
	gameControl()->AdjustInterfacesOnScreen(false, nullptr);

	if (isMenu) {
		TVisObjRef cursor = _ref.GetLink(kSceneCursor);
		gameControl()->GetCursorControl()->SetCursor(false, PackVisId(cursor.GetId()), true);
	} else {
		TVisObjRef game = gameControl()->GetVisionaire()->GetGame();
		TVisObjRef cursor = game.GetLink(kGameActiveCommand);
		if (!cursor.IsEmpty())
			gameControl()->GetCursorControl()->SetCursor(false, PackVisId(cursor.GetId()), false);
	}
}

// For every scene in the game data (list 4), registers a TSceneActionArea per entry of the scene's own
// action-area links (field 0x2A9), appended in order under the scene's packed id.
void TGScene::InitActionAreas() {
	TVList scenes;
	gameControl()->GetGameSystem()->GetList(4, scenes, false);

	for (TVisionaireObject *sceneObject : scenes.items) {
		TVisObjRef scene(*sceneObject);

		TVList links;
		scene.GetLinks(kSceneActionAreas, TypeOrder::kValue0, links);

		int key = PackVisId(scene.GetId());
		for (TVisionaireObject *link : links.items) {
			Std::list<TSceneActionArea *> *&areas = (*s_sceneActionAreas)[key];
			if (!areas)
				areas = new Std::list<TSceneActionArea *>();
			areas->push_back(new TSceneActionArea(TVisObjRef(*link)));
		}
	}
}

void TGScene::ClearActionAreas() {
	for (auto &entry : *s_sceneActionAreas) {
		for (TSceneActionArea *area : *entry._value)
			delete area;
		delete entry._value;
	}
	s_sceneActionAreas->clear();
}

Std::list<TSceneActionArea *> *TGScene::GetActionAreas(const TVisObjRef &scene) {
	auto it = s_sceneActionAreas->find(PackVisId(scene.GetId()));
	if (it == s_sceneActionAreas->end())
		return nullptr;
	return it->_value;
}

// Reconciles the scene's own character list with every character in the game.
void TGScene::SetCharacters() {
	Std::vector<TGCharacter *> oldCharacters = _characters;
	bool isMenu = _ref.GetBool(kSceneIsMenu);
	_characters.clear();

	for (TGCharacter *character : gameControl()->GetAllCharacters()) {
		if (character->GetRef().GetLink(kCharacterScene) == _ref) {
			character->CheckWalkingSound();
			character->SetRandomTime();
			character->InitWaySystem(_background.GetHeight());

			bool wasInScene = Common::find(oldCharacters.begin(), oldCharacters.end(), character) !=
			                  oldCharacters.end();
			if (!wasInScene && character->GetLifetime() <= 0) {
				character->PreloadAnimations();
				character->StartFittingAnimation();
			}
			character->SetLifetime(0);
			_characters.push_back(character);
		} else {
			if (character->IsWalkingSoundPlaying())
				character->StopWalkingSound();

			bool wasInScene = Common::find(oldCharacters.begin(), oldCharacters.end(), character) !=
			                  oldCharacters.end();

			bool unload = wasInScene;
			if (character->GetLifetime() > 0) {
				character->DecreaseLifetime();
				if (character->GetLifetime() <= 0) {
					unload = true;
				} else if (!isMenu) {
					TVisObjRef game = gameControl()->GetGameSystem()->GetGame();
					unload = game.GetBool(kGameKeepCharacterSpritesDuringMenus);
				} else {
					continue;
				}
			}
			if (unload) {
				character->RemoveSprites();
				character->UnloadAnimations();
			}
		}
	}

	for (TGCharacter *character : _characters)
		character->StartStandingAnim();
}

// Moves an already-known character to a scene position.
void TGScene::SetCharacter(const TVisObjRef &character, const TVisObjRef &scene, const wxPoint &pos,
                           int /*direction*/) {
	TVisObjRef characterScene = character.GetLink(kCharacterScene);

	if (scene.IsEmpty() || scene == characterScene) {
		gameControl()->GetCharacter(character)->GetRef().SetValue(kCharacterPosition, pos, TSendEventEnum::kSendEvent);
		return;
	}

	bool isThisScene = scene == _ref || characterScene == _ref;
	InitialiseCharacter(character, pos, -1, scene);
	if (isThisScene)
		SetCharacters();
	gameControl()->GetObjectManager()->ResetEventInfo();
}

// The same, taking the scene's own starting position (field 0x153 plus the scene-origin offset 0x30B).
void TGScene::SetCharacter(const TVisObjRef &character, const TVisObjRef &scene, int direction) {
	if (scene.IsEmpty())
		return;

	TVisObjRef sceneParent = scene.GetParent();
	TVisObjRef characterScene = character.GetLink(kCharacterScene);

	if (sceneParent == characterScene) {
		wxPoint pos = *scene.GetPoint(kObjectPosition);
		TVisObjRef &characterRef = gameControl()->GetCharacter(character)->GetRef();
		characterRef.SetValue(kCharacterPosition, pos, TSendEventEnum::kSendEvent);
		if (direction != -1)
			characterRef.SetValue(kCharacterDirection, direction, TSendEventEnum::kSendEvent);
		return;
	}

	bool isThisScene = sceneParent == _ref || characterScene == _ref;
	wxPoint pos = *scene.GetPoint(kObjectPosition) + *scene.GetPoint(kObjectOffset);
	InitialiseCharacter(character, pos, direction, sceneParent);
	if (isThisScene)
		SetCharacters();
	gameControl()->GetObjectManager()->ResetEventInfo();
}

// The selected slot's savegame - for a selected slot past the end of the savegames, either null, or (when
// `create` is set) a brand-new savegame numbered one past the last one, added to the scene.
TMSavegame *TGScene::GetSelectedSavegame(bool create) {
	if (_selectedSavegame < 0)
		return nullptr;
	if (_selectedSavegame < static_cast<int>(_savegames.size()))
		return _savegames[_selectedSavegame];
	if (!create)
		return nullptr;

	int slot = _savegames.empty() ? 0 : _savegames.back()->GetSavegameNr() + 1;
	TMSavegame *savegame = new TMSavegame(false, slot, _slotWidth, _slotHeight, gameControl()->GetVisionaire());
	_savegames.push_back(savegame);
	return savegame;
}

// Rebuilds the savegame list from the slots that exist on disk, scrolled to the last full page when there are
// more of them than click areas.
void TGScene::SetSavegames() {
	Std::vector<int> slots;
	if (!TMSavegame::GetExistingSaveGames(slots))
		return;

	_firstVisibleSavegame = 0;
	int step = abs(_ref.GetInt(kSceneSavegameScrollStep));
	int slotCount = static_cast<int>(slots.size());
	int areaCount = static_cast<int>(_savegameAreas.size());
	if (step != 0 && slotCount > areaCount) {
		int next = _firstVisibleSavegame + step;
		int first;
		do {
			slotCount -= step;
			first = next;
			next += step;
		} while (slotCount > areaCount);
		_firstVisibleSavegame = first;
	}

	for (int slot : slots) {
		_savegames.push_back(
		    new TMSavegame(false, slot, _slotWidth, _slotHeight, gameControl()->GetVisionaire()));
	}

	setSavegamesActive();
}

Common::String *TGScene::LuaLightmapCallback = nullptr;

// Colours a position by the scene's lightmap: with no lightmap, the plain brightness as a grey; otherwise the
// lightmap's pixel (clamped inside it) at the position scaled to the lightmap's size.
unsigned int TGScene::GetTint(const TVisObjRef &object, const wxPoint &pos) const {
	if (_lightmap.IsEmpty()) {
		unsigned int level = static_cast<unsigned char>(static_cast<int>(255.0f * _brightness));
		return 0xFF000000 | level | (level << 8) | (level << 16);
	}

	int x = static_cast<int>(static_cast<float>(pos.x) * _lightmapScaleX);
	int y = static_cast<int>(static_cast<float>(pos.y) * _lightmapScaleY);
	if (x < 0)
		x = 0;
	else if (x >= _lightmap.GetWidth())
		x = _lightmap.GetWidth() - 1;
	if (y < 0)
		y = 0;
	else if (y >= _lightmap.GetHeight())
		y = _lightmap.GetHeight() - 1;

	unsigned int color = _lightmap.GetPixel(wxPoint{x, y}, _brightness);

	if (LuaLightmapCallback->empty())
		return color;

	TArgument objectArgument;
	TArgument red;
	TArgument green;
	TArgument blue;
	TArgument resultRed;
	TArgument resultGreen;
	TArgument resultBlue;

	objectArgument.Set(object);
	red.Set((color & 0xFF) / 255.0);
	green.Set(((color >> 8) & 0xFF) / 255.0);
	blue.Set(((color >> 16) & 0xFF) / 255.0);
	resultRed.SetType(TArgType::kFloat);
	resultGreen.SetType(TArgType::kFloat);
	resultBlue.SetType(TArgType::kFloat);

	Std::vector<TArgument *> arguments = {&objectArgument, &red, &green, &blue};
	Std::vector<TArgument *> results = {&resultRed, &resultGreen, &resultBlue};

	if (LuaExecuteFunction(*LuaLightmapCallback, arguments, results)) {
		int r = static_cast<int>(resultRed.GetFloat() * 255.0f);
		int g = static_cast<int>(resultGreen.GetFloat() * 255.0f);
		int b = static_cast<int>(resultBlue.GetFloat() * 255.0f);

		color = (static_cast<unsigned char>(b) << 16) | (static_cast<unsigned char>(g) << 8) | static_cast<unsigned char>(r);
	}

	return color;
}

void TGScene::appendToDrawList(TManagedObject *object) {
	_drawList.push_back(object);
	_drawIndex[objectKey(object->GetRef())] = static_cast<int>(_drawList.size()) - 1;
}

// Rebuilds the draw order.
void TGScene::SortAllObjects() {
	Std::vector<TManagedObject *> moving;
	for (TGCharacter *character : _characters)
		moving.push_back(character);
	for (TManagedObject *object : _objects) {
		if (object->IsMovingObject())
			moving.push_back(object);
	}
	stableSort(moving.begin(), moving.end(), TManagedObject::CompObjectCenter);

	_drawList.clear();

	size_t next = 0;
	for (TManagedObject *object : _objects) {
		if (object->IsMovingObject())
			continue;

		while (next < moving.size() && moving[next]->GetCenter() <= object->GetCenter())
			appendToDrawList(moving[next++]);
		appendToDrawList(object);
	}
	while (next < moving.size())
		appendToDrawList(moving[next++]);
}

// Rebuilds the scene's contents from its game data.
void TGScene::SetScene() {
	TVList links;
	_ref.GetLinks(kSceneObjects, TypeOrder::kValue1, links);

	Clear();

	for (auto it = links.items.rbegin(); it != links.items.rend(); ++it)
		_objects.push_back(new THObject(TVisObjRef(*it)));

	for (TManagedObject *object : _objects)
		TGAnimation::ReattachAnimations(*object);

	_selectedSavegame = -1;
	_firstVisibleSavegame = 0;

	if (_ref.GetBool(kSceneIsMenu)) {
		Std::vector<wxRect> rects;
		_ref.GetRects(kSceneSavegameAreas, rects);

		if (!rects.empty()) {
			for (const wxRect &rect : rects)
				_savegameAreas.push_back(new TMSavegameArea(rect));

			_slotWidth = rects.front().GetWidth();
			_slotHeight = rects.front().GetHeight();
			SetSavegames();
		}
	}

	SetCharacters();
	SortAllObjects();
	gameControl()->ResetState();
}

// Starts the scene.
void TGScene::BeginScene() {
	InitialiseBackground();
	SetScene();
	gameControl()->ReattachSceneObjectTexts();

	TVisObjRef particleLink = _ref.GetLink(kSceneParticleSystem);
	_hasParticles = !particleLink.IsEmpty();
	if (_hasParticles) {
		if (particleLink.GetStrHolder(kParticleContainerSettings).size() != 0) {
			delete _particleContainer;
			_particleContainer = nullptr;

			Common::String code = "return particleSystem:new(";

			code += particleLink.GetStrHolder(kParticleContainerSettings).mb_str();
			code += ")";
			LuaDoString(code);
			_particleContainer = takeParticleContainer();
			_particlesFromLua = (_particleContainer != nullptr);
		} else {
			_particleSystem.Init(particleLink, wxString());
			int windowWidth, windowHeight;
			gameControl()->GetWindowSize(&windowWidth, &windowHeight);
			_particleSystem.SetWindowSize(windowWidth, windowHeight);
			_particleTimer.SetTime();
		}
	}

	_snoopState = 0;
	TGAnimation::ContinueAnimations();

	TVList links;
	_ref.GetLinks(kSceneActions, TypeOrder::kValue1, links);
	for (TVisionaireObject *link : links.items) {
		if (link->GetInt(kActionExecutionType) != 0x1F)
			continue;
		TGAction *action = TGAction::AddRunningAction(TVisObjRef(*link));
		if (action)
			action->Execute(false, nullptr);
	}
}

void TGScene::initStatics() {
	TGScene::LuaLightmapCallback = new Common::String();
	TGScene::s_sceneActionAreas = new Std::unordered_map<int, Std::list<TSceneActionArea *> *>();
}

void TGScene::deinitStatics() {
	ClearActionAreas();
	delete TGScene::s_sceneActionAreas;
	TGScene::s_sceneActionAreas = nullptr;
	delete TGScene::LuaLightmapCallback;
	TGScene::LuaLightmapCallback = nullptr;
}

} // End of namespace Visionnaire

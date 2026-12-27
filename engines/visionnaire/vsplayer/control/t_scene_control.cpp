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

#include "visionnaire/vsplayer/control/t_scene_control.h"

#include "visionnaire/vsplayer/tg_character.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include <algorithm>

#include "visionnaire/vsplayer/handlers/th_scene.h"
#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/vsplayer/control/master_control.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

TSceneControl::TSceneControl() {
	_currentScene = new THScene();
	_oldScene = new THScene();
}

TSceneControl::~TSceneControl() {
	delete _currentScene;
	delete _oldScene;
}

TGScene *TSceneControl::GetScene() const {
	return _drawingOldScene ? _oldScene : _currentScene;
}

TGScene *TSceneControl::GetScene() {
	return _currentScene;
}

// While the scene is faded over the old one, the old scene is drawn first (into the part of the frame that the
// backend keeps for it: BeforeDrawScene(false, 1), and (false, 2) when it is done) and then the new one;
// BeforeDrawScene(false, 0) puts the frame back.
void TSceneControl::Draw() {
	if (_hasOldScene) {
		graphics->BeforeDrawScene(false, 1);
		_drawingOldScene = true;
		_oldScene->Draw();
		_drawingOldScene = false;
		graphics->BeforeDrawScene(false, 2);
	}

	_currentScene->Draw();

	if (_hasOldScene)
		graphics->BeforeDrawScene(false, 0);
}

void TSceneControl::Set(const TVisObjRef &scene) {
	_currentScene->SetRef(scene);
}

void TSceneControl::ShowScene(TVisObjRef &scene, bool immediate, bool flag) {
	if (scene.IsEmpty())
		return;
	TVisObjRef empty;
	ToScene(immediate, scene, empty, wxPoint(), -1, flag);
	TVisObjRef game = gameControl()->GetVisionaire()->GetGame();
	TVisObjRef currentCharacter = game.GetLink(kGameScrollCharacter);
	gameControl()->ScrollToCharacterIfNeeded(currentCharacter);
}

void TSceneControl::ChangeScene(const TVisObjRef &character, const TVisObjRef &target, bool immediate,
                                int direction) {
	TVisObjRef sceneTarget = target.GetParent();
	if (sceneTarget.IsEmpty())
		return;
	wxPoint pos = *target.GetPoint(kObjectPosition);
	if (direction == -1)
		direction = TGCharacter::GetOppositeDirection(target.GetInt(kObjectDirection));
	TVisObjRef characterRef = character;
	if (characterRef.IsEmpty()) {
		TVisObjRef game = gameControl()->GetGameSystem()->GetGame();
		characterRef = game.GetLink(kGameCurrentCharacter);
	}
	ToScene(immediate, sceneTarget, characterRef, pos, direction, false);
	TVisObjRef game2 = gameControl()->GetVisionaire()->GetGame();
	TVisObjRef currentCharacter = game2.GetLink(kGameScrollCharacter);
	gameControl()->ScrollToCharacterIfNeeded(currentCharacter);
}

void TSceneControl::ChangeScene(const TVisObjRef &character, TVisObjRef &scene, bool immediate,
                                const wxPoint &pos, int direction) {
	if (scene.IsEmpty())
		return;
	TVisObjRef characterRef = character;
	if (characterRef.IsEmpty()) {
		TVisObjRef game = gameControl()->GetGameSystem()->GetGame();
		characterRef = game.GetLink(kGameCurrentCharacter);
	}
	ToScene(immediate, scene, characterRef, pos, direction, false);
	TVisObjRef game2 = gameControl()->GetVisionaire()->GetGame();
	TVisObjRef currentCharacter = game2.GetLink(kGameScrollCharacter);
	gameControl()->ScrollToCharacterIfNeeded(currentCharacter);
}

void TSceneControl::GetLastPlayableSceneParams(TVisObjRef &outScene, wxPoint &outPos) const {
	outScene = _ref;
	TGScene *scene = _drawingOldScene ? _oldScene : _currentScene;
	if (scene->IsMenu())
		outPos = _lastPlayableScrollPos;
	else
		outPos = scene->GetScrollPos();
}

bool TSceneControl::FadingToNewScene() const {
	return _fadingToNewScene;
}

bool TSceneControl::OldSceneIsMenu() const {
	return _oldScene->IsMenu();
}

void TSceneControl::SetNextStartScrollPos(const wxPoint &pos) {
	_nextStartScrollPos = pos;
}

// The change to the scene `scene`. `character` (if there is one) is put in it at `pos` looking `direction`.
void TSceneControl::ToScene(bool fade, TVisObjRef &scene, const TVisObjRef &character, const wxPoint &pos, int direction,
                            bool flag) {
	TGameControl *control = gameControl();
	TVisObjRef game = control->GetVisionaire()->GetGame();
	const int effect = game.GetInt(kGameFadeEffect);
	const int fadeTime = game.GetInt(kGameFadeDelay);
	TSoundManager *sounds = control->GetSoundManager();

	_fadingToNewScene = true;
	control->GetCursorControl()->SetActive(false);

	if (!flag && scene.GetBool(kSceneContinueMusic))
		scene.SetValue(kSceneBackgroundMusic, _currentScene->GetRef().GetPath(kSceneBackgroundMusic), TSendEventEnum::kNoEvent);

	sounds->KeepCurrentBackgroundMusicIfSameAs(scene.GetPath(kSceneBackgroundMusic));

	// a menu is entered: the picture the savegames show is made while the game is still on the screen
	if (!_currentScene->GetRef().GetBool(kSceneIsMenu) && scene.GetBool(kSceneIsMenu))
		graphics->MakeSnapshotForSavegame(false);

	if (effect != 0 && fade) {
		// (Night of the Rabbit: the sounds of the old scene fade out with FadeAll(); the music fades by itself when the new one plays)
		// (up to 5.0.1 the sounds fade together; later each has its own fade: the calls of the other engine do nothing)
		sounds->FinishSoundFade();

		if (effect == 2) {
			sounds->StartSoundFade(TFadeEnum::kOut, fadeTime, true);
			sounds->FadeAll(fadeTime, 0);
			graphics->FadeIn(2, fadeTime, nullptr, nullptr, sounds, control);
		} else {
			if (effect == 3 || effect == 7) {
				sounds->StartSoundFade(TFadeEnum::kOut, fadeTime / 2, true);
				sounds->FadeAll(fadeTime / 2, 0);
			}

			if (effect == 3)
				graphics->FadeIn(2, fadeTime / 2, nullptr, nullptr, sounds, control);
			else if (effect == 7)
				graphics->FadeIn(8, fadeTime / 2, nullptr, nullptr, sounds, control);
			else if (effect != 1)
				_hasOldScene = true;
		}
	}

	// the new scene is the one that was the old one; it is made the scene `scene`
	std::swap(_currentScene, _oldScene);
	_currentScene->SetRef(scene);
	static_cast<THScene *>(_currentScene)->RegisterEvents(scene);
	game = control->GetVisionaire()->GetGame();
	game.SetLink(kGameCurrentScene, scene, false);

	if (!character.IsEmpty())
		_currentScene->InitialiseCharacter(character, pos, direction, scene);

	if (_hasOldScene) {
		_currentScene->SetCharacters();
		_currentScene->SortAllObjects();
	} else {
		static_cast<THScene *>(_oldScene)->UnregisterEvents();
		_oldScene->EndScene();
	}

	_currentScene->BeginScene();
	_currentScene->BeforeFade();

	sounds->FinishSoundFade();

	TVList busses;

	scene.GetLinks(kSceneAudioBusses, TypeOrder::kValue0, busses);
	sounds->BusActivate(&busses);

	wxFileName music = scene.GetPath(kSceneBackgroundMusic);

	// the new music fades in over the time of the effect (half of it when the picture goes dark first)
	const int musicFade = (effect == 3 || effect == 7) ? fadeTime / 2 : fadeTime;

	if (music.GetName().IsEmpty())
		sounds->StopBackgroundMusic(effect != 2);
	else if (g_engineVersion >= EngineVersion::k503)
		sounds->Play(music, TVisObjRef(), scene.GetInt(kSceneMusicVolume), scene.GetInt(kSceneMusicBalance), true, TSoundTypeEnum::kMusic,
		             musicFade, 0);
	else
		sounds->Play(music, scene.GetInt(kSceneMusicVolume), scene.GetInt(kSceneMusicBalance), true, TSoundTypeEnum::kMusic,
		             effect != 2, 0);

	if (effect == 5 || effect == 6)
		sounds->StartSoundFade(TFadeEnum::kToNew, fadeTime, true);
	else if (effect == 3 || effect == 7)
		sounds->StartSoundFade(TFadeEnum::kIn, fadeTime / 2, true);
	else if (effect != 2)
		sounds->StartSoundFade(static_cast<TFadeEnum>(effect), fadeTime, true);

	if ((effect & ~2) != 0 && fade) {
		if (effect == 1)
			graphics->FadeIn(1, fadeTime, nullptr, nullptr, sounds, control);
		else if (effect == 3)
			graphics->FadeIn(1, fadeTime / 2, nullptr, nullptr, sounds, control);
		else if (effect == 7)
			graphics->FadeIn(9, fadeTime / 2, nullptr, nullptr, sounds, control);
		else
			graphics->FadeIn(effect, fadeTime, nullptr, nullptr, sounds, control);
	}

	// the old scene is over
	if (_hasOldScene) {
		_oldScene->EndScene();
		static_cast<THScene *>(_oldScene)->UnregisterEvents();
	}

	_hasOldScene = false;
	sounds->FinishSoundFade();
	control->GetCursorControl()->SetActive(!game.GetBool(kGameHideCursor));
	_fadingToNewScene = false;
	control->SetClearMessage();
}

} // End of namespace Visionnaire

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

#include "visionnaire/vsplayer/handlers/th_scene.h"

#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/vsplayer/tg_character.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

// TGameControl implements everything used from it here, but g_pGameControl is only
// declared as TMasterControl* (app_globals.h) - the same cast the other classes use.
static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

THScene::THScene() : TGScene() {
}

THScene::~THScene() {
	if (!_ref.IsEmpty())
		_ref.UnRegisterEventHandler(this);
}

// The scene gets the data object to listen to (the one it listened to before, if any, is let go).
void THScene::RegisterEvents(TVisObjRef &scene) {
	if (scene.IsEmpty())
		return;

	if (!_ref.IsEmpty())
		_ref.UnRegisterEventHandler(this);

	scene.RegisterEventHandler(this, TEventEnum::kChanged);
}

void THScene::UnregisterEvents() {
	if (!_ref.IsEmpty())
		_ref.UnRegisterEventHandler(this);
}

void THScene::OnEvent(TEventEnum /*event*/, int field, TVisionaireObject * /*object*/) {
	TVisObjRef &scene = _ref;

	switch (field) {
	case kSceneMusicVolume:
	case kSceneMusicBalance:
		// the music goes on with the new volume and balance
		g_pGameControl->GetSoundManager()->SetStats(scene.GetPath(kSceneBackgroundMusic), scene.GetInt(kSceneMusicVolume),
		        scene.GetInt(kSceneMusicBalance), TSoundTypeEnum::kMusic, false, 0);
		break;
	case kSceneBackgroundMusic:
		// New music plays (the music that plays fades out) with a fade of 3 seconds
		if (g_engineVersion >= EngineVersion::k503) {
			g_pGameControl->GetSoundManager()->Play(scene.GetPath(kSceneBackgroundMusic), TVisObjRef(), scene.GetInt(kSceneMusicVolume),
			                                        scene.GetInt(kSceneMusicBalance), false, TSoundTypeEnum::kMusic, 3000, 0);
		} else {
			g_pGameControl->GetSoundManager()->FinishSoundFade();
			g_pGameControl->GetSoundManager()->Play(scene.GetPath(kSceneBackgroundMusic), scene.GetInt(kSceneMusicVolume),
			                                        scene.GetInt(kSceneMusicBalance), true, TSoundTypeEnum::kMusic, true, 0);
			g_pGameControl->GetSoundManager()->StartSoundFade(TFadeEnum::kToNew, 3000, false);
		}
		break;
	case kSceneBrightness: {
		// kept between 0 and 100, also in the data
		int brightness = scene.GetInt(kSceneBrightness);

		if (brightness < 0) {
			brightness = 0;
			scene.SetValue(kSceneBrightness, 0, TSendEventEnum::kNoEvent);
		} else if (brightness > 100) {
			brightness = 100;
			scene.SetValue(kSceneBrightness, 100, TSendEventEnum::kNoEvent);
		}

		_brightness = (float)brightness / 100.0f;
		break;
	}
	case kSceneCurrentWaySystem: {
		// the characters in the scene walk on the new way system
		TVisObjRef waySystem = scene.GetLink(kSceneCurrentWaySystem);
		TVisObjRef waySystemScene = waySystem.GetParent();

		for (TGCharacter *character : gameControl()->GetAllCharacters()) {
			if (character->GetRef().GetLink(kCharacterScene) == waySystemScene)
				character->SetWaySystem(waySystem, true);
		}
		break;
	}
	case kSceneScrollOnEdges:
		SetIsScrollable(scene.GetBool(kSceneScrollOnEdges));
		break;
	case kSceneLightMap:
		SetCurrentLightmap();
		break;
	case kSceneScrollableArea:
		SetWorktopArea(*scene.GetRect(kSceneScrollableArea), GetWorktopWidth(), GetWorktopHeight());
		break;
	default:
		break;
	}
}

} // End of namespace Visionnaire

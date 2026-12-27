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

#include "visionnaire/vsplayer/control/th_game_control.h"

#include "visionnaire/vsplayer/control/cursor_control.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vstables/tt_text.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

THGameControl::THGameControl() {
}

// Unregisters from the game object (if there still is one), then the TGameControl destructor runs.
THGameControl::~THGameControl() {
	TVisObjRef game = _visionaire->GetGame();

	if (!game.IsEmpty())
		game.UnRegisterEventHandler(this);
}

void THGameControl::RegisterEventHandler() {
	TVisObjRef game = _visionaire->GetGame();

	if (!game.IsEmpty())
		game.RegisterEventHandler(this, TEventEnum::kChanged);
}

// A change of one of the game object's fields. The settings that something running has to be told about are
// handled here (the others are read when they are used).
void THGameControl::OnEvent(TEventEnum /*event*/, int field, TVisionaireObject * /*object*/) {
	TVisObjRef game = _visionaire->GetGame();

	switch (field) {
	case kGameScrollSpeed:
		_timingValueSeconds = (float)game.GetInt(kGameScrollSpeed) / 1000.0f;
		break;

	case kGameQuake:
	case kGameQuakeForce:
	case kGameQuakeSpeed:
		if (game.GetBool(kGameQuake))
			StartEarthquake(game.GetInt(kGameQuakeForce), game.GetInt(kGameQuakeSpeed));
		else
			StopEarthquake();
		break;

	case kGameCurrentCharacter:
		ChangeCharacter(game.GetLink(kGameCurrentCharacter), true, TVisObjRef());
		break;

	case kGameCurrentScene: {
		TVisObjRef scene = game.GetLink(kGameCurrentScene);

		_sceneControl->ShowScene(scene, true, false);
		break;
	}

	case kGameScrollPosition: {
		const wxPoint *position = game.GetPoint(kGameScrollPosition);

		_sceneControl->GetScene()->AdjustWindowHorizontal((float)position->x);
		_sceneControl->GetScene()->AdjustWindowVertical((float)position->y);
		break;
	}

	case kGameScrollToPoint:
		game.SetValue(kGameScrollTo, true, TSendEventEnum::kNoEvent);
		GetMainControl()->SetIsScrollable(false);
		break;

	case kGameCurrentText:
	case kGameHideCursor:
		// (the cursor is hidden while a text is shown, unless the settings hide it)
		if (!GetSceneControl()->FadingToNewScene()) {
			TVisObjRef text = game.GetLink(kGameCurrentText);

			if (text.IsEmpty())
				GetCursorControl()->SetActive(!game.GetBool(kGameHideCursor));
			else
				GetCursorControl()->SetActive(false);
		}
		break;

	case kGameSavedObject:
		GetObjectManager()->SavedObjectChanged();
		break;

	case kGameStandardLanguage:
		TTText::SetLanguage(game.GetLink(kGameStandardLanguage));
		break;

	case kGameSpeechLanguage:
		TTText::SetSpeechLanguage(game.GetLink(kGameSpeechLanguage));
		break;

	case kGameHoldTime:
		GameMinDownTime = game.GetInt(kGameHoldTime);
		break;

	case kGameHideInterfaces:
		AdjustInterfacesOnScreen(false, nullptr);
		break;

	case kGameScrollCharacter: {
		TVisObjRef character = game.GetLink(kGameScrollCharacter);

		_previousCharacter = GetCharacterPointer(character);
		ScrollToCharacterIfNeeded(character);
		break;
	}

	case kGameActiveCommand: {
		TVisObjRef command = game.GetLink(kGameActiveCommand);

		if (!command.IsEmpty()) {
			TVisObjRef parentInterface = command.GetParent();

			parentInterface.SetLink(kInterfaceActiveCommand, command, true);
			GetCursorControl()->SetCursor(command.GetObjectPointer()->GetId24(), false);
		}

		// a command that is held up (dragged) keeps the event info
		if (!game.GetBool(kGameUsedItemPicked) || !command.GetBool(kButtonDraggable))
			GetObjectManager()->ResetEventInfo();
		break;
	}

	case kGameUsedItem:
	case kGameUsedItemPicked:
		GetObjectManager()->SetItem(game.GetLink(kGameUsedItem), game.GetBool(kGameUsedItemPicked));
		break;

	default:
		break;
	}
}

} // End of namespace Visionnaire

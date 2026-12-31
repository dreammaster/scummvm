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

// The second half of the commands of TGAction::Execute() (see tg_action_commands.cpp).
#include "visionnaire/vsplayer/actions/tg_action_executor.h"

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/utils/easing.h"
#include "visionnaire/vsplayer/tg_character.h"
#include "visionnaire/vsplayer/tg_interface.h"
#include "visionnaire/vsplayer/tg_object_manager.h"
#include "visionnaire/vsplayer/tg_scene.h"
#include "visionnaire/vsplayer/control/t_scene_control.h"
#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/vstables/tt_action.h"
#include "visionnaire/vstables/tt_scene.h"
#include "visionnaire/vstables/tt_text.h"
#include "visionnaire/utils/tween.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vscommon/font_manager.h"
#include "visionnaire/vscommon/obj_access.h"
#include "visionnaire/vscommon/scripting/id.h"
#include "visionnaire/vscommon/scripting/lua.h"
#include "visionnaire/vscommon/scripting/vis_lua.h"
#include "visionnaire/vscommon/scripting/lua_api.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/control/cursor_control.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/control/master_control.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/records.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/vsplayer/actionGame.cpp";

// TGameControl implements everything used from it here, but g_pGameControl is only
// declared as TMasterControl* (app_globals.h) - the same cast the other classes use.
static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

static int dataId(const TVisObjRef &ref) {
	return PackVisId(ref.GetId());
}

// The id of a data object, as the TId the tables want.
static TId tableId(const TVisObjRef &ref) {
	return TId(PackVisId(ref.GetId()), ref.GetId()[3]);
}

// The volume of a sound the action part names is set; if it is the music of the scene it has the volume of the
// music, else the one of the sounds.
void TGActionPartExecutor::cmdSetMusicVolume() {
	TSoundManager *sounds = gameControl()->GetSoundManager();
	wxFileName path = _part.GetPath(kActionPartPath);
	wxFileName sceneMusic = gameControl()->GetScene()->GetRef().GetPath(kSceneBackgroundMusic);
	int volume = _part.GetInt(kActionPartInt);
	int balance = _part.GetInt(kActionPartAltInt);

	// (Night of the Rabbit: the volume is in decibels and is not scaled by the general volumes here: they are the factor of the bus)
	if (path.GetFullPath().Cmp(sceneMusic.GetFullPath()) == 0)
		// (up to 5.0.1 the volume of the kind is applied here; later the sound's bus does it)
		sounds->SetStats(path, g_engineVersion >= EngineVersion::k503 ? volume : volume * sounds->GetMusicVolume() / 100, balance,
		                 TSoundTypeEnum::kMusic, false, 0);
	else
		sounds->SetStats(path, g_engineVersion >= EngineVersion::k503 ? volume : volume * sounds->GetSoundVolume() / 100, balance,
		                 TSoundTypeEnum::kSound, false, 0);
}

// The action goes on at another part: the one with the number of the part (counted from 1) or the one that many
// parts on (or back); a part that does not exist ends the action.
void TGActionPartExecutor::cmdGoto() {
	int target;

	if (_part.GetInt(kActionPartInt) != 0)
		target = _part.GetInt(kActionPartAltInt) - 1;
	else
		target = active().GetInt(kActionActionPartIndex) + _part.GetInt(kActionPartAltInt);

	if (target < 0 || (size_t)target >= _parts.size()) {
		active().SetValue(kActionActionPartIndex, -1, TSendEventEnum::kSendEvent);
		_newPosition = (int)_parts.size();
		_wait = true;
		return;
	}

	active().SetValue(kActionActionPartIndex, target, TSendEventEnum::kSendEvent);
	active().SetValue(kActionContinueWaitForEndIfElse, 0, TSendEventEnum::kSendEvent);
	_newPosition = target;
	_stay = true;
}

void TGActionPartExecutor::cmdIfCurrentCharacter() {
	if (!(link() == currentCharacter()))
		ifFalse();
}

// The character (the current one when there is none) has no items; what is held with the mouse is let go.
void TGActionPartExecutor::cmdClearItems() {
	TVisObjRef character = link();

	if (character.IsEmpty())
		character = _game.GetLink(kGameCurrentCharacter);

	gameControl()->GetObjectManager()->RemoveItem(false);

	if (!character.IsEmpty())
		character.SetValue(kCharacterItems, TVList(), true);
}

void TGActionPartExecutor::cmdGiveAllItems() {
	TGCharacter *from = gameControl()->GetCharacter(link());
	TGCharacter *to = gameControl()->GetCharacter(altLink());

	from->GiveAllItemsTo(to->GetRef());
}

// How fast the current outfit of a character walks.
void TGActionPartExecutor::cmdSetOutfitSpeed() {
	TVisObjRef character = orCurrentCharacter(link());
	TVisObjRef outfit = character.GetLink(kCharacterCurrentOutfit);

	outfit.SetValue(kOutfitCharacterSpeed, _part.GetInt(kActionPartInt), TSendEventEnum::kSendEvent);
}

void TGActionPartExecutor::cmdRandomValue() {
	TTValue variable(link());

	variable.SetRandomValue(_part.GetInt(kActionPartInt), _part.GetInt(kActionPartAltInt));
}

// IF a character is in a scene (the scene of the second link, or the one that is shown).
void TGActionPartExecutor::cmdIfCharacterInScene() {
	TGCharacter *character = gameControl()->GetCharacter(link());
	TTScene scene(altLink());
	TVisObjRef characterScene = character->GetRef().GetLink(kCharacterScene);
	bool inScene;

	if (scene.IsEmpty())
		inScene = (characterScene == gameControl()->GetScene()->GetRef());
	else
		inScene = (characterScene == scene);

	if (!inScene)
		ifFalse();
}

// A character follows another (the current one follows the one of the link when the integer is 1, else the one
// of the link follows the current one) to within a distance, and does an action when it is there.
void TGActionPartExecutor::cmdFollowCharacter() {
	TVisObjRef other = orCurrentCharacter(link());
	TTAction action(altLink());
	int distance = _part.GetInt(kActionPartAltInt);

	if (_part.GetInt(kActionPartInt) == 1) {
		TVisObjRef follower = currentCharacter();

		follower.SetValue(kCharacterFollowReachDistance, distance, TSendEventEnum::kSendEvent);
		follower.SetLink(kCharacterFollowAction, action, true);
		follower.SetLink(kCharacterFollowCharacter, other, true);
	} else {
		other.SetValue(kCharacterFollowReachDistance, distance, TSendEventEnum::kSendEvent);
		other.SetLink(kCharacterFollowAction, action, true);
		other.SetLink(kCharacterFollowCharacter, currentCharacter(), true);
	}
}

void TGActionPartExecutor::cmdStopFollowing() {
	TVisObjRef character = gameControl()->GetCharacter(link())->GetRef();

	character.SetLink(kCharacterFollowCharacter, TVisObjRef(), true);
}

void TGActionPartExecutor::cmdStopWalking() {
	gameControl()->GetCharacter(link())->StopWalking(true);
}

void TGActionPartExecutor::cmdSetWalkingSound() {
	TVisObjRef character = orCurrentCharacter(link());

	character.SetValue(kCharacterWalkingSound, _part.GetPath(kActionPartPath), TSendEventEnum::kSendEvent);
}

void TGActionPartExecutor::cmdSetFont() {
	TVisObjRef character = orCurrentCharacter(altLink());

	character.SetLink(kCharacterFont, link(), true);
}

// The interface of the link is put among the interfaces of the current character instead of the ones of its
// class (it takes the place of the last, and the scroll position of the items that the old one had).
void TGActionPartExecutor::cmdSetInterface() {
	TVisObjRef interfaceRef = link();
	TVisObjRef interfaceClass;

	if (!interfaceRef.IsEmpty())
		interfaceClass = interfaceRef.GetLink(kInterfaceInterfaceClass);

	TGCharacter *character = gameControl()->GetCurrentCharacter();
	TVList kept;
	int scrollPosition = -1;

	for (TGInterface *candidate : character->GetInterfaces()) {
		if (candidate->GetRef().GetLink(kInterfaceInterfaceClass) == interfaceClass)
			scrollPosition = candidate->GetRef().GetInt(kInterfaceItemsScrollPosition);
		else
			kept.push_back(candidate->GetRef());
	}

	if (!interfaceRef.IsEmpty()) {
		if (scrollPosition >= 0)
			interfaceRef.SetValue(kInterfaceItemsScrollPosition, scrollPosition, TSendEventEnum::kSendEvent);

		kept.push_back(interfaceRef);
	}

	character->GetRef().SetValue(kCharacterInterfaces, kept, true);
}

void TGActionPartExecutor::cmdIfLanguage() {
	if (TTText::GetLanguageId() != dataId(link()))
		ifFalse();
}

// The cursor is set: the one of the link, or the one of a menu scene, or the one of the active command.
void TGActionPartExecutor::cmdSetCursor() {
	TVisObjRef cursor = link();
	TCursorControl *cursors = gameControl()->GetCursorControl();

	if (!cursor.IsEmpty()) {
		cursors->SetCursor(dataId(cursor), true);
		return;
	}

	if (gameControl()->GetScene()->IsMenu()) {
		TVisObjRef sceneCursor = gameControl()->GetScene()->GetRef().GetLink(kSceneCursor);

		cursors->SetCursor(dataId(sceneCursor), true);
		return;
	}

	TVisObjRef command = _game.GetLink(kGameActiveCommand);

	if (!command.IsEmpty())
		cursors->SetCursor(dataId(command), false);
}

void TGActionPartExecutor::cmdIfCommand() {
	if (!(link() == _game.GetLink(kGameActiveCommand)))
		ifFalse();
}

void TGActionPartExecutor::cmdCharacterActive() {
	TVisObjRef character = orCurrentCharacter(link());

	character.SetValue(kCharacterActive, _part.GetInt(kActionPartInt) != 1, TSendEventEnum::kSendEvent);
}

void TGActionPartExecutor::cmdSaveObject() {
	gameControl()->GetObjectManager()->SaveCurrentObject();
}

void TGActionPartExecutor::cmdExecuteSavedObject() {
	gameControl()->GetObjectManager()->ExecuteSavedObject();
}

// IF the object that the mouse is on (0 there is one, 1 there is none, 2 it is an object that is not an item, 3
// it is an item, 4 it is a character).
void TGActionPartExecutor::cmdIfCurrentObject() {
	TVisObjRef object = gameControl()->GetObjectManager()->GetCurrentObject();
	bool holds;

	switch (_part.GetInt(kActionPartInt)) {
	case 0:
		holds = !object.IsEmpty();
		break;
	case 1:
		holds = object.IsEmpty();
		break;
	case 2:
		holds = !object.IsEmpty() && object.GetId()[3] == 6 && !object.GetBool(kObjectIsItem);
		break;
	case 3:
		holds = !object.IsEmpty() && object.GetId()[3] == 6 && object.GetBool(kObjectIsItem);
		break;
	case 4:
		holds = !object.IsEmpty() && object.GetId()[3] == 0;
		break;
	default:
		return;
	}

	if (!holds)
		ifFalse();
}

// The picture of a button (the link) is the active one, or the inactive one (unless it is the active command of
// its interface).
void TGActionPartExecutor::cmdSetObjectActive() {
	TVisObjRef button = link();
	TManagedObject *object = gameControl()->GetObject(button);

	if (!object)
		return;

	bool active = (_part.GetInt(kActionPartInt) != 0);

	if (!active) {
		TVisObjRef interfaceRef = button.GetParent();

		if (button == interfaceRef.GetLink(kInterfaceActiveCommand))
			return;
	}

	object->SetActiveSprite(active);
}

void TGActionPartExecutor::cmdClearSavedObject() {
	_game.ClearLink(kGameSavedObject, true);
}

void TGActionPartExecutor::cmdSkipText() {
	gameControl()->SkipCurrentText();
}

void TGActionPartExecutor::cmdFade() {
	_game.SetValue(kGameFadeEffect, _part.GetInt(kActionPartInt), TSendEventEnum::kSendEvent);
	_game.SetValue(kGameFadeDelay, _part.GetInt(kActionPartAltInt), TSendEventEnum::kSendEvent);
}

// An object (or a character) goes to a visibility in the time of the second integer; the visibility is a
// variable's value or the part's first integer.
void TGActionPartExecutor::cmdSetVisibility(bool character) {
	TVisObjRef variable = altLink();
	int visibility = variable.IsEmpty() ? _part.GetInt(kActionPartInt) : variable.GetInt(kValueInt);
	TVisObjRef target = link();

	if (character) {
		target = orCurrentCharacter(target);
		target.SetValue(kCharacterTimeToDestVisibility, _part.GetInt(kActionPartAltInt), TSendEventEnum::kNoEvent);
		target.SetValue(kCharacterDestVisibility, visibility, TSendEventEnum::kSendEvent);
	} else {
		target.SetValue(kObjectTimeToDestVisibility, _part.GetInt(kActionPartAltInt), TSendEventEnum::kNoEvent);
		target.SetValue(kObjectDestVisibility, visibility, TSendEventEnum::kSendEvent);
	}
}

// The interfaces of the class of the link that are active fade to a visibility in the time of the second
// integer.
void TGActionPartExecutor::cmdFadeInterface() {
	TVisObjRef interfaceClass = link();

	for (TGInterface *candidate : gameControl()->GetActiveInterfaces()) {
		if (!(candidate->GetRef().GetLink(kInterfaceInterfaceClass) == interfaceClass))
			continue;

		TVisObjRef interfaceRef = candidate->GetRef();

		if (!interfaceRef.IsEmpty()) {
			interfaceRef.SetValue(kInterfaceTimeToDestVisibility, _part.GetInt(kActionPartAltInt), TSendEventEnum::kNoEvent);
			interfaceRef.SetValue(kInterfaceDestVisibility, _part.GetInt(kActionPartInt), TSendEventEnum::kSendEvent);
		} else if (wxLog::loglevel > 2) {
			TVisObjRef data = _action.GetDataObject();
			wxString className = interfaceClass.IsEmpty() ? wxString("Empty") : interfaceClass.GetName().c_str();

			wxLog::logexpanded("Could not find interface with class '%s' for action part FADE_INTERFACE in action '%s' (data id: %d). ",
			                   className.mb_str().c_str(), data.GetName().mb_str(), dataId(data));
		}
	}
}

void TGActionPartExecutor::cmdSetLightMap() {
	TVisObjRef scene = orCurrentScene(link());

	scene.SetValue(kSceneLightMap, _part.GetPath(kActionPartPath), TSendEventEnum::kSendEvent);
}

void TGActionPartExecutor::cmdSetBrightness() {
	TVisObjRef scene = orCurrentScene(link());

	scene.SetValue(kSceneBrightness, _part.GetInt(kActionPartInt), TSendEventEnum::kSendEvent);
}

void TGActionPartExecutor::cmdSetItem() {
	gameControl()->GetObjectManager()->SetItem(link(), _part.GetInt(kActionPartInt) == 1);
}

// The character walks (or, skipping, is put) to the position of an object; the part waits until it is there.
void TGActionPartExecutor::cmdCharacterGoToPoint() {
	TGCharacter *character = gameControl()->GetCharacter(link());

	if (!started()) {
		TVisObjRef object = altLink();

		character->GetRef().SetValue(_skip ? kCharacterPosition : kCharacterDestination,
		                             *object.GetPoint(kObjectPosition), TSendEventEnum::kSendEvent);
		setStarted(true);
	}

	if (!_skip && character->IsWalking())
		_wait = true;
	else
		setStarted(false);
}

// A savegame (the one of the second integer, or the one that is selected in the scene) is deleted.
void TGActionPartExecutor::cmdDeleteSavegame() {
	if (_part.GetInt(kActionPartInt) == 0)
		gameControl()->DeleteSavegame(-1);
	else
		gameControl()->DeleteSavegame(_part.GetInt(kActionPartAltInt));
}

// IF a savegame exists (0 the one that is selected in the scene, 1 the one at the place that was clicked on, 2
// any at all, 3 the one of the second integer).
void TGActionPartExecutor::cmdIfSavegame() {
	int slot;

	switch (_part.GetInt(kActionPartInt)) {
	case 0:
		slot = -1;
		break;
	case 1:
		slot = -2;
		break;
	case 2:
		slot = -3;
		break;
	case 3:
		slot = _part.GetInt(kActionPartAltInt);
		break;
	default:
		x_assert(false, "false", kSourceFile, 0x1FC);
		return;
	}

	if (!gameControl()->SavegameExists(slot))
		ifFalse();
}

void TGActionPartExecutor::cmdSetAnimationIndex() {
	TVisObjRef character = orCurrentCharacter(link());

	character.SetValue(kCharacterAnimIndex, _part.GetInt(kActionPartInt), TSendEventEnum::kSendEvent);
}

// Waits for a sound to end.
void TGActionPartExecutor::cmdWaitSound() {
	if (_skip)
		return;

	TSoundManager *sounds = gameControl()->GetSoundManager();

	if (!sounds)
		return;

	if (sounds->IsPlaying(_part.GetPath(kActionPartPath)))
		_wait = true;
}

// The area of the scene that can be scrolled to gets another left and right (`horizontal`) or top and bottom.
void TGActionPartExecutor::cmdSetScrollableArea(bool horizontal) {
	TVisObjRef scene = orCurrentScene(link());
	wxRect area = *scene.GetRect(kSceneScrollableArea);
	int first = _part.GetInt(kActionPartInt);
	int second = _part.GetInt(kActionPartAltInt);

	if (horizontal) {
		area.SetLeft(first);
		area.SetRight(second);
	} else {
		area.SetTop(first);
		area.SetBottom(second);
	}

	scene.SetValue(kSceneScrollableArea, area, TSendEventEnum::kSendEvent);
}

void TGActionPartExecutor::cmdSetTextOutput() {
	int output = _part.GetInt(kActionPartInt);

	if ((unsigned int)output > 2) {
		x_assert(false, "false", kSourceFile, 0x305);
		return;
	}

	_game.SetValue(kGameTextOutput, output, TSendEventEnum::kSendEvent);
}

// A character (the current one) is put at a point of a scene (the second link, or the one that is shown) with a
// direction.
void TGActionPartExecutor::cmdPlaceCharacterAt() {
	TVisObjRef character = orCurrentCharacter(link());
	TVisObjRef scene = orCurrentScene(altLink());
	wxPoint position;

	position.x = _part.GetInt(kActionPartInt);
	position.y = _part.GetInt(kActionPartAltInt);
	gameControl()->GetScene()->SetCharacter(character, scene, position, _part.GetInt(kActionPartAltInt2));
}

// The way system of a scene (the parent of the way).
void TGActionPartExecutor::cmdSetWaySystem() {
	TVisObjRef way = link();
	TVisObjRef scene = way.GetParent();

	scene.SetLink(kSceneCurrentWaySystem, way, true);
}

// The first and the last frame of a running animation.
void TGActionPartExecutor::cmdSetAnimationFrame(bool last) {
	TVisObjRef animation = link();
	TVisObjRef running = gameControl()->GetVisionaire()->GetActiveObject(26, tableId(animation));

	running.SetValue(last ? kAnimationLastFrame : kAnimationFirstFrame, _part.GetInt(kActionPartInt),
	                 TSendEventEnum::kSendEvent);
}

void TGActionPartExecutor::cmdSetTextSpeed() {
	TVisObjRef variable = link();
	int speed = variable.IsEmpty() ? _part.GetInt(kActionPartInt) : variable.GetInt(kValueInt);

	_game.SetValue(kGameTextSpeed, speed, TSendEventEnum::kSendEvent);
}

// A script of the game's own Lua is run: `currentAction` is the action while it runs. The
// scripts are the text with a <br/> for each new line.
static void runScript(const TVisObjRef &action, wxString code, const uint8 *id) {
	LuaSetCurrentAction(action);
	code.Replace(wxString("<br/>"), wxString("\n"), true);
	LuaDoString(Common::String(code.mb_str()), IdStrStd(id));
	LuaSetCurrentAction(TVisObjRef());
}

// The script of a script object (the link).
void TGActionPartExecutor::cmdRunScript() {
	TVisObjRef script = link();

	if (script.IsEmpty())
		return;

	runScript(active(), script.GetStr(kScriptScript), script.GetId());
}

// The script that is the action part's own string.
void TGActionPartExecutor::cmdRunPartScript() {
	runScript(active(), _part.GetStr(kActionPartString), _part.GetId());
}

// A variable (the link) is made true (0), false (1) or the other (2).
void TGActionPartExecutor::cmdSetCondition() {
	TTCondition condition(link());
	int mode = _part.GetInt(kActionPartInt);

	if (mode == 2)
		condition.SetTo(!condition.GetBool(kConditionValue));
	else
		condition.SetTo(mode == 0);
}

// IF a variable (the link) is true (the integer 0) or false.
void TGActionPartExecutor::cmdIfCondition() {
	TTCondition condition(link());
	bool expected = (_part.GetInt(kActionPartInt) == 0);

	if (condition.IsTrue() != expected)
		ifFalse();
}

void TGActionPartExecutor::cmdHideCursor() {
	_game.SetValue(kGameHideCursor, _part.GetInt(kActionPartInt) == 1, TSendEventEnum::kSendEvent);
}

void TGActionPartExecutor::cmdHideInterfaces() {
	_game.SetValue(kGameHideInterfaces, _part.GetInt(kActionPartInt) == 1, TSendEventEnum::kSendEvent);
}

// The screen shakes (with a force and a speed), or stops (with the integer).
void TGActionPartExecutor::cmdEarthquake() {
	if (_part.GetInt(kActionPartInt) != 0) {
		_game.SetValue(kGameQuake, false, TSendEventEnum::kForce);
		return;
	}

	int force = _part.GetInt(kActionPartAltInt);

	if (force <= 0)
		return;

	_game.SetValue(kGameQuakeForce, force, TSendEventEnum::kNoEvent);
	_game.SetValue(kGameQuakeSpeed, _part.GetInt(kActionPartAltInt2), TSendEventEnum::kNoEvent);
	_game.SetValue(kGameQuake, true, TSendEventEnum::kForce);
}

// A cutscene starts (the cursor and the interfaces go away, the action is the game's cutscene action) or ends
// (and when it is skipped the action is over with it).
void TGActionPartExecutor::cmdCutscene() {
	if (_part.GetInt(kActionPartInt) == 0) {
		_game.SetValue(kGameHideCursor, true, TSendEventEnum::kSendEvent);
		_game.SetValue(kGameHideInterfaces, true, TSendEventEnum::kSendEvent);
		_game.SetLink(kGameCutsceneAction, active(), false);
		return;
	}

	_game.SetValue(kGameHideCursor, false, TSendEventEnum::kSendEvent);
	_game.SetValue(kGameHideInterfaces, false, TSendEventEnum::kSendEvent);

	if (_skip) {
		int next = active().GetInt(kActionActionPartIndex) + 1;

		active().SetValue(kActionActionPartIndex, next, TSendEventEnum::kSendEvent);
		_wait = (next < (int)_parts.size());
	}

	_game.ClearLink(kGameCutsceneAction, false);
}

// The state of the action is saved with the game by the one that saves it: only the index of the
// part that is next is changed for the time of the save.
void TGActionPartExecutor::saveGame(int slot, bool saveAfter) {
	*TGAction::s_saveAction = active();

	if (!saveAfter) {
		_action._finished = true;
		gameControl()->SaveGame(slot);
		return;
	}

	int index = active().GetInt(kActionActionPartIndex);

	active().SetValue(kActionActionPartIndex, index + 1, TSendEventEnum::kSendEvent);

	if (index + 1 >= (int)_parts.size())
		_action._finished = true;

	gameControl()->SaveGame(slot);
	active().SetValue(kActionActionPartIndex, index, TSendEventEnum::kSendEvent);
}

// Loads (0) or saves one of the autosaves (the second integer is its number, up to 99).
void TGActionPartExecutor::cmdAutosave() {
	if (gameControl()->GetSceneControl()->FadingToNewScene()) {
		if (wxLog::loglevel > 0) {
			logPartNotDone("'Load/Save autosave' action part of action '%s' (data id: %d) was not executed because scene is currently faded.");
		}

		return;
	}

	int slot = _part.GetInt(kActionPartAltInt);

	if (_part.GetInt(kActionPartInt) == 0) {
		_action._finished = true;

		if ((unsigned int)slot <= 99)
			gameControl()->LoadGame(slot);

		_wait = true;
		return;
	}

	*TGAction::s_saveAction = active();

	if ((unsigned int)slot > 99)
		return;

	saveGame(slot, _part.GetInt(kActionPartAltInt2) != 0);
	_action._finished = false;
}

// The same for the game that is saved over (the slot -1).
void TGActionPartExecutor::cmdGameSave() {
	if (gameControl()->GetSceneControl()->FadingToNewScene()) {
		if (wxLog::loglevel > 0) {
			logPartNotDone("'Load/Save game' action part of action '%s' (data id: %d) was not executed because scene is currently faded.");
		}

		return;
	}

	if (_part.GetInt(kActionPartInt) == 0) {
		_action._finished = true;
		gameControl()->LoadGame(-1);
		_wait = true;
		return;
	}

	saveGame(-1, _part.GetInt(kActionPartAltInt) != 0);
}

// Sets a volume (0 the sounds, 1 the music, 2 the speech, 3 the movies, 4 all) to a number (the third integer),
// or by a number more or less than it is now (the second integer 1, 2).
void TGActionPartExecutor::cmdSetVolume() {
	int kind = _part.GetInt(kActionPartInt);
	TSoundManager *sounds = gameControl()->GetSoundManager();
	int volume = 0;

	switch (kind) {
	case 0:
		volume = sounds->GetSoundVolume();
		break;
	case 1:
		volume = sounds->GetMusicVolume();
		break;
	case 2:
		volume = sounds->GetSpeechVolume();
		break;
	case 3:
		volume = sounds->GetMovieVolume();
		break;
	case 4:
		volume = sounds->GetGlobalVolume();
		break;
	default:
		x_assert(false, "false", kSourceFile, 0x260);
		break;
	}

	switch (_part.GetInt(kActionPartAltInt)) {
	case 0:
		volume = _part.GetInt(kActionPartAltInt2);
		break;
	case 1:
		volume += _part.GetInt(kActionPartAltInt2);
		break;
	case 2:
		volume -= _part.GetInt(kActionPartAltInt2);
		break;
	default:
		break;
	}

	if (volume > 100)
		volume = 100;

	if (volume < 0)
		volume = 0;

	// (a volume that is -1 is not changed)
	switch (kind) {
	case 0:
		sounds->SetVolume(-1, volume, -1, -1, -1);
		break;
	case 1:
		sounds->SetVolume(volume, -1, -1, -1, -1);
		break;
	case 2:
		sounds->SetVolume(-1, -1, volume, -1, -1);
		break;
	case 3:
		sounds->SetVolume(-1, -1, -1, volume, -1);
		break;
	case 4:
		sounds->SetVolume(-1, -1, -1, -1, volume);
		break;
	default:
		break;
	}
}

// Another action (the link) is started - and does its first parts at once when that is how the game is set
// (kGameExecuteCalledActionImmediately) or the cutscene is skipped - or (the integer) is ended.
void TGActionPartExecutor::cmdStartAction() {
	TVisObjRef called = link();

	if (_part.GetInt(kActionPartInt) != 0) {
		TGAction::DeleteRunningAction(called, true);
		return;
	}

	if (!_skip && !_game.GetBool(kGameExecuteCalledActionImmediately)) {
		TGAction::AddRunningAction(called);
		return;
	}

	TGAction *action = TGAction::AddRunningAction(called);

	if (action)
		action->Execute(_skip, _skipInfo);
}

// An animation is kept loaded (the integer 0, not while skipping) or let go.
void TGActionPartExecutor::cmdPreloadAnimation() {
	TVisObjRef animation = link();

	if (_part.GetInt(kActionPartInt) != 0)
		TGAnimation::UnloadAnimation(animation);
	else if (!_skip)
		TGAnimation::PreloadAnimation(animation);
}

// An item (the link) is given to a character (the second link, the current one when there is none), or (the
// integer) taken from it.
void TGActionPartExecutor::cmdCharacterItem() {
	TVisObjRef item = link();
	TTCharacter character(altLink());

	if (character.IsEmpty())
		character = TTCharacter(_game.GetLink(kGameCurrentCharacter));

	if (_part.GetInt(kActionPartInt) != 0) {
		gameControl()->GetObjectManager()->RemoveItem(item);

		if (!character.IsEmpty())
			character.RemoveItem(item);
	} else if (!character.IsEmpty()) {
		character.AddItem(item, _part.GetInt(kActionPartAltInt) != 0);
	}
}

void TGActionPartExecutor::cmdScrollSavegames() {
	gameControl()->GetScene()->ScrollSavegames(_part.GetInt(kActionPartInt) != 0);
}

// A running animation (the one of the link, or the one this action is a frame action of) goes to another
// position: the one in the part's two integers (the third integer 0), or moved by them (1: more, 2: less).
void TGActionPartExecutor::cmdMoveAnimation() {
	TVisObjRef running;
	TVisObjRef animation = link();

	if (!animation.IsEmpty()) {
		running = gameControl()->GetVisionaire()->GetActiveObject(26, tableId(animation));
	} else if (_part.GetParent().GetParent().GetId()[3] == 0x1C) {
		TVisObjRef owner = _part.GetParent().GetParent().GetParent();

		running = gameControl()->GetVisionaire()->GetActiveObject(26, tableId(owner));
	}

	if (running.IsEmpty())
		return;

	wxPoint position = *running.GetPoint(kAnimationCurrentPosition);
	int x = _part.GetInt(kActionPartInt);
	int y = _part.GetInt(kActionPartAltInt);

	switch (_part.GetInt(kActionPartAltInt2)) {
	case 0:
		position.x = x;
		position.y = y;
		break;
	case 1:
		position.x += x;
		position.y += y;
		break;
	case 2:
		position.x -= x;
		position.y -= y;
		break;
	default:
		x_assert(false, "false", kSourceFile, 0x444);
		break;
	}

	running.SetValue(kAnimationCurrentPosition, position, TSendEventEnum::kSendEvent);
}

// The snoop animations of the scene (the ones that show when the mouse is over an object) fade in (the first
// integer 0, not while skipping) or out in the time of the second integer.
void TGActionPartExecutor::cmdSnoopAnimations() {
	TGScene *scene = gameControl()->GetScene();
	int time = _part.GetInt(kActionPartAltInt);

	if (_part.GetInt(kActionPartInt) != 0)
		scene->ShowSnoopAnimations(false, time);
	else if (!_skip)
		scene->ShowSnoopAnimations(true, time);

	scene->UpdateSnoopAnimAlpha();
}

// The animations of a character are loaded or let go (the integer): not those of a character that is in the
// scene.
void TGActionPartExecutor::cmdPreloadCharacter() {
	TGCharacter *character = gameControl()->GetCharacter(link());
	bool unload = (_part.GetInt(kActionPartInt) != 0);

	if (character->GetRef().GetLink(kCharacterScene) == gameControl()->GetScene()->GetRef()) {
		if ((g_traceFlags & 2) && wxLog::loglevel > 1) {
			TVisObjRef data = _action.GetDataObject();
			TVisObjRef characterRef = character->GetRef();

			wxLog::logexpanded("'Preload/Unload character' action part of action '%s' (data id: %d) was not executed because character '%s' (id: %d) is on current scene.",
			                   data.GetName().mb_str(), dataId(data), characterRef.GetName().mb_str(),
			                   dataId(characterRef));
		}

		return;
	}

	if (unload)
		character->UnloadAnimations();
	else if (!_skip)
		character->PreloadAnimations();
}

// A text is shown at an object (the second link), with the game's object font, at a point (the integers), left
// (0), centered (1) or right (2) as the editor lists them - when the alignment is none of these it is left and a
// message is logged.
void TGActionPartExecutor::cmdShowObjectText() {
	TTText text(link());
	TVisObjRef object = altLink();
	TVisObjRef font;
	wxPoint position;
	TextAlignmentEnum alignment = TextAlignmentEnum::kLeft;

	// The font is the one the part's string names ("(3,19)": table and id, or a name); without one that is
	// found, the game's object font
	if (g_engineVersion < EngineVersion::k53 || !FindObjectByNameOrId(_part.GetStr(kActionPartString), font, false) || font.IsEmpty())
		font = _game.GetLink(kGameObjectFont);

	position.x = _part.GetInt(kActionPartInt);
	position.y = _part.GetInt(kActionPartAltInt);

	switch (_part.GetInt(kActionPartAltInt2)) {
	case 0:
		break;
	case 1:
		alignment = TextAlignmentEnum::kCenter;
		break;
	case 2:
		alignment = TextAlignmentEnum::kRight;
		break;
	default:
		if (wxLog::loglevel > 0) {
			TVisObjRef data = _action.GetDataObject();

			wxLog::logexpanded("Invalid alignment for text in 'Display object text' action part of action '%s' (data id: %d).",
			                   data.GetNameWithParents(3).mb_str().c_str(), dataId(data));
		}

		break;
	}

	if (font.IsEmpty() && wxLog::loglevel > 0) {
		TVisObjRef data = _action.GetDataObject();

		wxLog::logexpanded("No object font set. The text in 'Display object text' action part of action '%s' (data id: %d) will not be visible.",
		                   data.GetNameWithParents(3).mb_str().c_str(), dataId(data));
	}

	gameControl()->StartObjectText(text, object, alignment, font, position);
}

void TGActionPartExecutor::cmdClearObjectText() {
	gameControl()->ClearObjectText(link());
}

// Waits for a character to be done talking.
void TGActionPartExecutor::cmdWaitTalking() {
	TGCharacter *character = gameControl()->GetCharacter(link());

	if (!_skip && gameControl()->IsTalking(character->GetRef()))
		_wait = true;
}

// An object's offset moves by the two integers in the time of the third (`by`), or goes to the point where the
// object is shown at the two integers (a position of the scene).
void TGActionPartExecutor::cmdMoveObject(bool by) {
	TVisObjRef object = link();
	int first = _part.GetInt(kActionPartInt);
	int second = _part.GetInt(kActionPartAltInt);
	double duration = _part.GetInt(kActionPartAltInt2);
	const wxPoint offset = *object.GetPoint(kObjectOffset);
	double endX;
	double endY;

	if (by) {
		endX = offset.x + first;
		endY = offset.y + second;
	} else {
		const wxPoint position = *object.GetPoint(kObjectPosition);

		endX = first - position.x;
		endY = second - position.y;
	}

	Tween x(offset.x, endX, duration, Easing::LinearIn, false, false);
	Tween y(offset.y, endY, duration, Easing::LinearIn, false, false);

	gameControl()->StartTween(TVisObjTween(x, object, kObjectOffset, y));
}

// ---- Night of the Rabbit's commands 161-167 (TGAction::Execute, the cases 161-167 of its switch; the names are invented)

// What a wait does when the thing waited for has not happened: the part is looked at again on the next frame.
void TGActionPartExecutor::waitWhile(bool waiting) {
	if (waiting)
		_wait = true;
}

// IF a character (the link) has an item (the second link): TTCharacter::HasItem. One of the ifs that
// IsIFActionPart() counts (0xA1).
void TGActionPartExecutor::cmdIfCharacterHasItem() {
	TTCharacter owner(gameControl()->GetCharacter(link())->GetRef());

	if (!owner.HasItem(altLink()))
		ifFalse();
}

// The picture of the game gets a layer of a color over it (TMasterControl::Draw draws it with the visibility as
// the alpha).
void TGActionPartExecutor::cmdFadeOverlay() {
	const double duration = _part.GetInt(kActionPartInt);
	const double target = _part.GetInt(kActionPartAltInt);
	const int color = _part.GetInt(kActionPartAltInt2);

	Tween none(0.0, 0.0, 0.0, Easing::LinearIn, false, false);
	Tween fade(_game.GetInt(kGameOverlayVisibility), target, duration, Easing::LinearInOut, false, false);

	gameControl()->StartTween(TVisObjTween(fade, _game, kGameOverlayVisibility, none));
	_game.SetValue(kGameOverlayColor, color, TSendEventEnum::kSendEvent);
}

// IF the part's own text, run as a script, returns true (the same text as kCommandRunPartScript, with
// `currentAction` set while it runs).
void TGActionPartExecutor::cmdIfScript() {
	LuaSetCurrentAction(active());

	const int top = lua_gettop(L);
	wxString code = _part.GetStr(kActionPartString);

	code.Replace(wxString("<br/>"), wxString("\n"), true);
	LuaDoStringWithReturn(Common::String(code.mb_str()), IdStrStd(_part.GetId()));

	if (lua_gettop(L) > top && lua_type(L, -1) == LUA_TBOOLEAN) {
		if (!lua_toboolean(L, -1))
			ifFalse();
	} else if (wxLog::loglevel >= 0) {
		wxLog::logexpanded("Action part '%s' must return a boolean", code.mb_str().c_str());
	}

	lua_settop(L, top);
	LuaSetCurrentAction(TVisObjRef());
}

// Waits for a variable (the link) against a number (a variable of the second link, or the part's second integer)
// as the first integer says.
void TGActionPartExecutor::cmdWaitValue() {
	TTValue variable(link());
	const int left = variable.GetInt(kValueInt);
	TTValue other(altLink());
	const int right = other.IsEmpty() ? _part.GetInt(kActionPartAltInt) : other.GetInt(kValueInt);
	const int mode = _part.GetInt(kActionPartInt);

	if (!started() && mode == 0) {
		active().SetValue(kActionSavedValue, left, TSendEventEnum::kSendEvent);
		setStarted(true);
	}

	if (_skip) {
		setStarted(false);
		return;
	}

	bool waiting;

	switch (mode) {
	case 0:
		if (left != active().GetInt(kActionSavedValue)) {
			setStarted(false);
			return;
		}

		waiting = true;
		break;
	case 1:
		waiting = (right != left);
		break;
	case 2:
		waiting = (right == left);
		break;
	case 3:
		waiting = (right < left);
		break;
	case 4:
		waiting = (right <= left);
		break;
	case 5:
		waiting = (right > left);
		break;
	case 6:
		waiting = (right >= left);
		break;
	default:
		waiting = false;
		break;
	}

	waitWhile(waiting);
}

// Waits for a condition (the link): 0 until it changes (its value at the start is kept in `ActionSavedValue`), 1
// until it is true, 2 until it is not; another number does not wait.
void TGActionPartExecutor::cmdWaitCondition() {
	TTCondition condition(link());
	const int mode = _part.GetInt(kActionPartInt);

	if (!started() && mode == 0) {
		active().SetValue(kActionSavedValue, condition.IsTrue() ? 1 : 0, TSendEventEnum::kSendEvent);
		setStarted(true);
	}

	if (_skip) {
		setStarted(false);
		return;
	}

	switch (mode) {
	case 0:
		if ((condition.IsTrue() ? 1 : 0) != active().GetInt(kActionSavedValue))
			setStarted(false);
		else
			_wait = true;

		break;
	case 1:
		waitWhile(!condition.IsTrue());
		break;
	case 2:
		waitWhile(condition.IsTrue());
		break;
	default:
		break;
	}
}

// Waits for the action (the link, a data object) to be over: while it is in the running actions (a finished one
// that is not deleted yet counts). There is no skip mode.
void TGActionPartExecutor::cmdWaitAction() {
	waitWhile(TGAction::GetRunningAction(link()) != nullptr);
}

// Fades the audio bus of the link in (the first integer 0) or out, over the second integer's milliseconds, on the
// curve of the third.
void TGActionPartExecutor::cmdFadeBus() {
	TSoundManager *sounds = gameControl()->GetSoundManager();
	const int curve = _part.GetInt(kActionPartAltInt2);
	const int milliseconds = _part.GetInt(kActionPartAltInt);

	if (_part.GetInt(kActionPartInt) == 0)
		sounds->FadeInBus(link(), curve, milliseconds);
	else
		sounds->FadeOutBus(link(), curve, milliseconds);
}

// The sound of the part's path fades (the volume it has then is its volume): FadeSound(id, the second integer =
// the time in ms, the first integer = the target volume in decibels, keep) on the sound manager; a sound that is
// not loaded does nothing.
void TGActionPartExecutor::cmdFadeSound() {
	TSoundManager *sounds = gameControl()->GetSoundManager();
	wxFileName path = _part.GetPath(kActionPartPath);
	const int id = sounds->GetExistingSoundID(path);

	if (id == -1)
		return;

	if (_skip) {
		wxFileName sceneMusic = gameControl()->GetScene()->GetRef().GetPath(kSceneBackgroundMusic);
		const bool isMusic = path.GetFullPath().Cmp(sceneMusic.GetFullPath()) == 0;

		sounds->SetStats(id, _part.GetInt(kActionPartInt), sounds->GetBalance(id),
		                 isMusic ? TSoundTypeEnum::kMusic : TSoundTypeEnum::kSound, false, 0);
		return;
	}

	sounds->FadeSound(id, _part.GetInt(kActionPartAltInt), _part.GetInt(kActionPartInt), true);
}

} // End of namespace Visionnaire

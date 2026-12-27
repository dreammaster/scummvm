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

#include "visionnaire/vsplayer/actions/tg_action_executor.h"

#include <string>

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vsplayer/tg_character.h"
#include "visionnaire/vsplayer/tg_interface.h"
#include "visionnaire/vsplayer/tg_scene.h"
#include "visionnaire/vsplayer/control/t_scene_control.h"
#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/vstables/tt_text.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vscommon/scripting/argument.h"
#include "visionnaire/vscommon/scripting/vis_lua.h"
#include "visionnaire/vscommon/font_manager.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/control/master_control.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/records.h"

namespace Visionnaire {

// TGameControl implements everything used from it here, but g_pGameControl is only
// declared as TMasterControl* (app_globals.h) - the same cast the other classes use.
static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

static int dataId(const TVisObjRef &ref) {
	return PackVisId(ref.GetId());
}

TGActionPartExecutor::TGActionPartExecutor(TGAction &action, const TVisObjRef &part, const TVisObjRef &game,
        const TVList &parts, bool skip, t_SkipCutsceneInfo *skipInfo,
        bool &dialogEnded)
	: _wait(false), _stay(false), _quit(false), _branchFound(false), _newPosition(-1), _action(action), _part(part), _game(game), _parts(parts),
	  _skip(skip), _skipInfo(skipInfo), _dialogEnded(dialogEnded) {
}

TVisObjRef TGActionPartExecutor::link() const {
	return _part.GetLink(kActionPartLink);
}

TVisObjRef TGActionPartExecutor::altLink() const {
	return _part.GetLink(kActionPartAltLink);
}

TVisObjRef TGActionPartExecutor::currentCharacter() const {
	return gameControl()->GetCurrentCharacter()->GetRef();
}

TVisObjRef TGActionPartExecutor::orCurrentCharacter(const TVisObjRef &ref) const {
	return ref.IsEmpty() ? currentCharacter() : ref;
}

TVisObjRef TGActionPartExecutor::orCurrentScene(const TVisObjRef &ref) const {
	return ref.IsEmpty() ? gameControl()->GetScene()->GetRef() : ref;
}

bool TGActionPartExecutor::started() const {
	return _action._active.GetBool(kActionActionPartStarted);
}

void TGActionPartExecutor::setStarted(bool started) {
	_action._active.SetValue(kActionActionPartStarted, started, TSendEventEnum::kSendEvent);
}

// The message of a part that is not done: the action's name and id are in it.
void TGActionPartExecutor::logPartNotDone(const wchar_t *format) {
	TVisObjRef data = _action.GetDataObject();

	wxLog::logexpanded(format, data.GetName().c_str().wc_str(), dataId(data));
}

// (5.3) the branch is skipped at once: the loop goes on at the else, the else if or the end if (kActionActionPartIndex is moved by
// skipToNextExecutable() as it passes the parts).
void TGActionPartExecutor::ifFalse() {
	if (g_engineVersion < EngineVersion::k53) {
		// (5.0.x) the branch is skipped part by part: TGAction::Execute() counts the ifs and their ends
		_action._active.SetValue(kActionContinueWaitForEndIfElse,
		                         _action._active.GetInt(kActionContinueWaitForEndIfElse) + 1, TSendEventEnum::kSendEvent);
		return;
	}

	size_t position = (size_t)_action._active.GetInt(kActionActionPartIndex);

	_newPosition = (int)_action.skipToNextExecutable(_parts, position, false, _branchFound);
	_stay = true;
}

// What each case of the switch does.
void TGActionPartExecutor::run(int command) {
	// (not in the original: DEPONIA_TRACE bit 4 says each part that is done)
	if ((g_traceFlags & 4) && wxLog::loglevel > 1 && _action._data.GetName() != TCharHolder(L"loop") &&
	        _action._data.GetName() != TCharHolder(L"run_checks") && _action._data.GetName() != TCharHolder(L"sys_setLightmap")) {
		wxLog::logexpanded(L"Action part: command %d of \"%s\" (data id: %d)", command, _action._data.GetName().c_str().wc_str(),
		                   dataId(_action._data));
	}

	switch (command) {
	case kCommandElse:
		cmdElse();
		break;
	case kCommandEndIf:
		break;
	case kCommandChangeScene:
		cmdChangeScene();
		break;
	case kCommandChangeCharacter:
		cmdChangeCharacter();
		break;
	case kCommandStartDialog:
		cmdStartDialog();
		break;
	case kCommandEndDialog:
		cmdEndDialog();
		break;
	case kCommandEndAction:
		cmdEndAction();
		break;
	case kCommandShowAnimation:
		cmdShowAnimation();
		break;
	case kCommandWaitAnimation:
		cmdWaitAnimation();
		break;
	case kCommandShowText:
		cmdShowText();
		break;
	case kCommandPlaySound:
		cmdPlaySound(false);
		break;
	case kCommandWait:
		cmdWait();
		break;
	case kCommandCharacterGoToObject:
	case kCommandCharacterGoToObject2:
		cmdCharacterGoToObject();
		break;
	case kCommandWaitCharacter:
		cmdWaitCharacter();
		break;
	case kCommandSetCommand:
		cmdSetCommand();
		break;
	case kCommandShowScene:
		cmdShowScene();
		break;
	case kCommandCharacterGoTo:
	case kCommandCharacterGoTo2:
		cmdCharacterGoTo();
		break;
	case kCommandScrollToObject:
		cmdScrollToObject();
		break;
	case kCommandScrollToPoint:
		cmdScrollToPoint();
		break;
	case kCommandPlaceCharacter:
		cmdPlaceCharacter();
		break;
	case kCommandChangeOutfit:
		cmdChangeOutfit();
		break;
	case kCommandSetCommentSet:
		cmdSetCommentSet();
		break;
	case kCommandSetLanguage:
		cmdSetLanguage();
		break;
	case kCommandShowCharacter:
		cmdShowCharacter();
		break;
	case kCommandQuit:
		gameControl()->QuitGame();
		_quit = true;
		break;
	case kCommandShowHideInterface:
		cmdShowHideInterface();
		break;
	case kCommandTurnCharacter:
		cmdTurnCharacter();
		break;
	case kCommandSceneMusic:
		cmdSceneMusic();
		break;
	case kCommandScrollToCharacter:
		cmdScrollToCharacter();
		break;
	case kCommandPlayVideo:
		cmdPlayVideo();
		break;
	case kCommandIfValue:
		cmdIfValue();
		break;
	case kCommandSetValue:
		cmdSetValue();
		break;
	case kCommandShowTextAt:
		cmdShowTextAt();
		break;
	case kCommandLoopSound:
		cmdPlaySound(true);
		break;
	case kCommandStopSound:
		cmdStopSound();
		break;
	case kCommandIfCharacterDirection:
		cmdIfCharacterDirection();
		break;
	case kCommandSetMusicVolume:
		cmdSetMusicVolume();
		break;
	case kCommandGoto:
		cmdGoto();
		break;
	case kCommandIfCurrentCharacter:
		cmdIfCurrentCharacter();
		break;
	case kCommandClearItems:
		cmdClearItems();
		break;
	case kCommandGiveAllItems:
		cmdGiveAllItems();
		break;
	case kCommandSetOutfitSpeed:
		cmdSetOutfitSpeed();
		break;
	case kCommandRandomValue:
		cmdRandomValue();
		break;
	case kCommandIfCharacterInScene:
		cmdIfCharacterInScene();
		break;
	case kCommandFollowCharacter:
		cmdFollowCharacter();
		break;
	case kCommandStopFollowing:
		cmdStopFollowing();
		break;
	case kCommandStopWalking:
		cmdStopWalking();
		break;
	case kCommandSetWalkingSound:
		cmdSetWalkingSound();
		break;
	case kCommandSetFont:
		cmdSetFont();
		break;
	case kCommandSetInterface:
		cmdSetInterface();
		break;
	case kCommandIfLanguage:
		cmdIfLanguage();
		break;
	case kCommandSetCursor:
		cmdSetCursor();
		break;
	case kCommandIfCommand:
		cmdIfCommand();
		break;
	case kCommandCharacterActive:
		cmdCharacterActive();
		break;
	case kCommandSaveObject:
		cmdSaveObject();
		break;
	case kCommandExecuteSavedObject:
		cmdExecuteSavedObject();
		break;
	case kCommandIfCurrentObject:
		cmdIfCurrentObject();
		break;
	case kCommandSetObjectActive:
		cmdSetObjectActive();
		break;
	case kCommandClearSavedObject:
		cmdClearSavedObject();
		break;
	case kCommandSkipText:
		cmdSkipText();
		break;
	case kCommandFade:
		cmdFade();
		break;
	case kCommandSetObjectVisibility:
		cmdSetVisibility(false);
		break;
	case kCommandSetCharacterVisibility:
		cmdSetVisibility(true);
		break;
	case kCommandFadeInterface:
		cmdFadeInterface();
		break;
	case kCommandSetLightMap:
		cmdSetLightMap();
		break;
	case kCommandSetBrightness:
		cmdSetBrightness();
		break;
	case kCommandSetItem:
		cmdSetItem();
		break;
	case kCommandCharacterGoToPoint:
		cmdCharacterGoToPoint();
		break;
	case kCommandDeleteSavegame:
		cmdDeleteSavegame();
		break;
	case kCommandIfSavegame:
		cmdIfSavegame();
		break;
	case kCommandSetAnimationIndex:
		cmdSetAnimationIndex();
		break;
	case kCommandWaitSound:
		cmdWaitSound();
		break;
	case kCommandSetScrollableAreaX:
		cmdSetScrollableArea(true);
		break;
	case kCommandSetScrollableAreaY:
		cmdSetScrollableArea(false);
		break;
	case kCommandSetTextOutput:
		cmdSetTextOutput();
		break;
	case kCommandPlaceCharacterAt:
		cmdPlaceCharacterAt();
		break;
	case kCommandSetWaySystem:
		cmdSetWaySystem();
		break;
	case kCommandSetFirstFrame:
		cmdSetAnimationFrame(false);
		break;
	case kCommandSetLastFrame:
		cmdSetAnimationFrame(true);
		break;
	case kCommandSetTextSpeed:
		cmdSetTextSpeed();
		break;
	case kCommandRunScript:
		cmdRunScript();
		break;
	case kCommandRunPartScript:
		cmdRunPartScript();
		break;
	case kCommandSetCondition:
		cmdSetCondition();
		break;
	case kCommandIfCondition:
		cmdIfCondition();
		break;
	case kCommandHideCursor:
		cmdHideCursor();
		break;
	case kCommandHideInterfaces:
		cmdHideInterfaces();
		break;
	case kCommandEarthquake:
		cmdEarthquake();
		break;
	case kCommandCutscene:
		cmdCutscene();
		break;
	case kCommandAutosave:
		cmdAutosave();
		break;
	case kCommandGameSave:
		cmdGameSave();
		break;
	case kCommandSetVolume:
		cmdSetVolume();
		break;
	case kCommandStartAction:
		cmdStartAction();
		break;
	case kCommandPreloadAnimation:
		cmdPreloadAnimation();
		break;
	case kCommandCharacterItem:
		cmdCharacterItem();
		break;
	case kCommandScrollSavegames:
		cmdScrollSavegames();
		break;
	case kCommandMoveAnimation:
		cmdMoveAnimation();
		break;
	case kCommandSnoopAnimations:
		cmdSnoopAnimations();
		break;
	case kCommandPreloadCharacter:
		cmdPreloadCharacter();
		break;
	case kCommandShowObjectText:
		cmdShowObjectText();
		break;
	case kCommandClearObjectText:
		cmdClearObjectText();
		break;
	case kCommandWaitTalking:
		cmdWaitTalking();
		break;
	case kCommandMoveObjectBy:
		cmdMoveObject(true);
		break;
	case kCommandMoveObjectTo:
		cmdMoveObject(false);
		break;
	case kCommandIfCharacterHasItem:
		cmdIfCharacterHasItem();
		break;
	case kCommandFadeOverlay:
		cmdFadeOverlay();
		break;
	case kCommandIfScript:
		cmdIfScript();
		break;
	case kCommandWaitValue:
		cmdWaitValue();
		break;
	case kCommandWaitCondition:
		cmdWaitCondition();
		break;
	case kCommandFadeSound:
		cmdFadeSound();
		break;
	case kCommandWaitAction:
		cmdWaitAction();
		break;
	case kCommandFadeBus:
		cmdFadeBus();
		break;
	case kCommandComment:
		break;
	default:
		cmdPluginPart(command);
		break;
	}
}

// The function that a plugin registered for the command (ActionPartToLuaRef) is called with the action and the
// part; what it answers (a boolean) is not used.
void TGActionPartExecutor::cmdPluginPart(int command) {
	auto registered = TGAction::ActionPartToLuaRef.find(command);

	if (registered == TGAction::ActionPartToLuaRef.end()) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded(L"no plugin registered action part %d", command);
		return;
	}

	TArgument action;
	TArgument part;
	TArgument result;

	action.Set(_action._active);
	part.Set(_part);
	result.SetType(TArgType::kBool);

	std::vector<TArgument *> arguments = {&action, &part};
	std::vector<TArgument *> results = {&result};

	LuaExecuteFunction(registered->second, "action part", arguments, results);
}

// (5.3) an else that is done as a part is one that a skipped branch went on to: the branch that follows is taken. (An else that is come to
// from a branch that was done is dealt with by TGAction::Execute(), which skips the rest of the if: 5.0.x did it here, by ifFalse().)
void TGActionPartExecutor::cmdElse() {
	if (g_engineVersion < EngineVersion::k53)
		ifFalse();
}

void TGActionPartExecutor::cmdChangeScene() {
	if (gameControl()->GetSceneControl()->FadingToNewScene()) {
		if (wxLog::loglevel >= 0) {
			logPartNotDone(L"'Change scene' action part of action '%s' (data id: %d) was not executed because scene is currently faded.");
		}

		return;
	}

	TVisObjRef target = link();
	int direction = _part.GetInt(kActionPartAltInt);

	if (_skip) {
		// the scene the cutscene ends in
		_skipInfo->scene = target.GetParent();
		gameControl()->GetScene()->SetCharacter(altLink(), target, direction);
	} else {
		gameControl()->GetSceneControl()->ChangeScene(altLink(), target, _part.GetInt(kActionPartInt) != 0, direction);
	}

	_action._stopped = false;
}

void TGActionPartExecutor::cmdChangeCharacter() {
	if (gameControl()->GetSceneControl()->FadingToNewScene()) {
		if (wxLog::loglevel > 0) {
			logPartNotDone(L"'Change character' action part of action '%s' (data id: %d) was not executed because scene is currently faded.");
		}

		return;
	}

	if (_skip) {
		// the character the cutscene ends with, in the scene that character is in
		_skipInfo->character = link();
		_skipInfo->scene = gameControl()->GetCharacter(_skipInfo->character)->GetRef().GetLink(kCharacterScene);
		return;
	}

	// (a part that comes while a text is shown is not done)
	if (!gameControl()->IsNoTextDisplayed())
		return;

	gameControl()->ChangeCharacter(link(), _part.GetInt(kActionPartInt) != 0, TVisObjRef());
}

void TGActionPartExecutor::cmdStartDialog() {
	if (_dialogEnded)
		return;

	gameControl()->StartDialog(link());
}

void TGActionPartExecutor::cmdEndDialog() {
	gameControl()->EndDialog();
	_dialogEnded = true;
}

// The action is over; the loop is left.
void TGActionPartExecutor::cmdEndAction() {
	_action._finished = true;

	if ((g_traceFlags & 2) && wxLog::loglevel > 1) {
		wxLog::logexpanded(L"Current action stopped: \"%s\" (active id: %d, data id: %d)",
		                   _action._active.GetName().c_str().wc_str(), dataId(_action._active), dataId(_action._data));
	}

	_wait = true;
}

// Shows an animation (and waits for it to end, when the part says so), or hides it.
void TGActionPartExecutor::cmdShowAnimation() {
	TVisObjRef animation = link();

	if (_part.GetInt(kActionPartInt) != 0) {
		// the flag: hide it (an animation of an object is table 9, one of a character table 0)
		int table = animation.GetId()[3];

		if (table == 9) {
			TGAction::HideAnimation(animation);
		} else if (table == 0 && !animation.IsEmpty()) {
			TGCharacter *character = gameControl()->GetCharacter(animation);

			if (character->IsCharacterAnimRunning())
				character->StopCharacterAnim(TCharacterAnimEnum::kNone, true);
		}

		return;
	}

	if (_skip)
		return;

	bool waitForEnd = (_part.GetInt(kActionPartAltInt2) != 0);

	if (!waitForEnd || !started()) {
		TGAction::ShowAnimation(animation, _part.GetInt(kActionPartAltInt) == 1);

		if (!waitForEnd)
			return;

		setStarted(true);
	}

	if (TGAction::WaitOnAnimation(animation))
		_wait = true;
	else
		setStarted(false);
}

void TGActionPartExecutor::cmdWaitAnimation() {
	if (_skip)
		return;

	TVisObjRef animation = link();

	_wait = TGAction::WaitOnAnimation(animation);
}

// A character says the text, the player reads it (the part waits for it to end) - or, with the flag, it is shown
// without waiting.
void TGActionPartExecutor::cmdShowText() {
	TextAlignmentEnum alignment = (TextAlignmentEnum)_game.GetInt(kGameTextAlignment);
	TGameControl *control = gameControl();

	if (_part.GetInt(kActionPartInt) != 0) {
		if (_skip)
			return;

		TTText text(link());
		TGCharacter *character = control->GetCharacterPointer(altLink());

		control->StartBackgroundText(text, character, alignment, TVisObjRef(), wxPoint());
		return;
	}

	if (_skip) {
		if (started()) {
			control->ClearText(link());
			setStarted(false);
		}

		return;
	}

	TTText text(link());

	if (!started()) {
		TGCharacter *character = control->GetCharacterPointer(altLink());

		control->StartText(text, character, alignment, TVisObjRef(), wxPoint());
		setStarted(true);
	}

	if (started() && control->IsTextActive(text))
		_wait = true;
	else
		setStarted(false);
}

// Plays a sound of the part's path on the audio bus of the part's link (none: the one of its kind) with the
// volume (decibels) and the balance of the part's integers; `loop` is the command that plays it again and again.
void TGActionPartExecutor::cmdPlaySound(bool loop) {
	if (_skip)
		return;

	TSoundManager *sounds = gameControl()->GetSoundManager();

	if (!sounds)
		return;

	wxFileName path = _part.GetPath(kActionPartPath);

	if (g_engineVersion < EngineVersion::k503) {
		// up to 5.0.1 the third integer says whether the sound is kept loaded, and the action does not wait for it
		const int sound = sounds->Play(path, _part.GetInt(kActionPartInt), _part.GetInt(kActionPartAltInt), loop,
		                               TSoundTypeEnum::kSound, true, 0);

		if (sound != -1 && _part.GetInt(kActionPartAltInt2) == 0)
			sounds->Keep(path);

		return;
	}

	const bool waitForEnd = !loop && _part.GetInt(kActionPartAltInt2) == 1;

	if (waitForEnd && started()) {
		if (sounds->IsPlaying(path))
			_wait = true;
		else
			setStarted(false);

		return;
	}

	int sound = sounds->Play(path, link(), _part.GetInt(kActionPartInt), _part.GetInt(kActionPartAltInt), loop, TSoundTypeEnum::kSound, 0,
	                         0);

	if (sound == -1 || !waitForEnd)
		return;

	active().SetValue(kActionSavedValue, sound, TSendEventEnum::kSendEvent);
	setStarted(true);
	_wait = true;
}

// Waits for a time (seconds, minutes or milliseconds by kActionPartAltInt; the time is a variable's value, or
// the part's own number).
void TGActionPartExecutor::cmdWait() {
	if (_skip)
		return;

	TSAction &record = _action._active;

	if (!record.GetBool(kActionTimerStarted)) {
		record.SetValue(kActionTimerStarted, true, TSendEventEnum::kSendEvent);
		_action._timer.SetTime();
		_wait = true;
		return;
	}

	TVisObjRef variable = link();
	long time = variable.IsEmpty() ? _part.GetInt(kActionPartInt) : variable.GetInt(kValueInt);
	int unit = _part.GetInt(kActionPartAltInt);

	if (unit == 1)
		time *= 1000;
	else if (unit == 2)
		time *= 60000;

	if (_action._timer.GetTime() > time)
		record.SetValue(kActionTimerStarted, false, TSendEventEnum::kSendEvent);
	else
		_wait = true;
}

// The character walks to an object (the position of the object and its offset); with the flag the part waits
// until it is there.
void TGActionPartExecutor::cmdCharacterGoToObject() {
	TGCharacter *character = gameControl()->GetCharacter(link());
	bool waitForEnd = (_part.GetInt(kActionPartInt) != 0);

	if (!waitForEnd || !started()) {
		TVisObjRef object = altLink();
		wxPoint target = *object.GetPoint(kObjectPosition) + *object.GetPoint(kObjectOffset);

		// (skipping: it is there already)
		character->GetRef().SetValue(_skip ? kCharacterPosition : kCharacterDestination, target, TSendEventEnum::kSendEvent);

		if (waitForEnd)
			setStarted(true);

		if (!waitForEnd)
			return;
	}

	if ((g_traceFlags & 4) && wxLog::loglevel > 1 && waitForEnd) {
		wxLog::logexpanded(L"GoToObject: walking %d, destination %d,%d, position %d,%d", (int)character->IsWalking(),
		                   character->GetRef().GetPoint(kCharacterDestination)->x, character->GetRef().GetPoint(kCharacterDestination)->y,
		                   character->GetRef().GetPoint(kCharacterPosition)->x, character->GetRef().GetPoint(kCharacterPosition)->y);
	}

	if (!_skip && character->IsWalking())
		_wait = true;
	else
		setStarted(false);
}

void TGActionPartExecutor::cmdWaitCharacter() {
	TGCharacter *character = gameControl()->GetCharacter(link());

	if (!_skip && character->IsWalking())
		_wait = true;
}

// The active command of the interface is set (0), or put back to the standard one (1), or is the next of its
// interface (2).
void TGActionPartExecutor::cmdSetCommand() {
	switch (_part.GetInt(kActionPartInt)) {
	case 0:
		_game.SetLink(kGameActiveCommand, link(), true);
		break;
	case 1: {
		TVisObjRef interfaceRef = _game.GetLink(kGameActiveCommand).GetParent();

		interfaceRef.SetLink(kInterfaceActiveCommand, interfaceRef.GetLink(kInterfaceStandardCommand), true);
		break;
	}
	case 2:
		TTInterface(_game.GetLink(kGameActiveCommand).GetParent()).SetNextCommand();
		break;
	default:
		break;
	}
}

void TGActionPartExecutor::cmdShowScene() {
	if (gameControl()->GetSceneControl()->FadingToNewScene()) {
		if (wxLog::loglevel >= 0) {
			logPartNotDone(L"'Show scene' action part of action '%s' (data id: %d) was not executed because scene is currently faded.");
		}

		return;
	}

	TVisObjRef scene = link();

	if (_skip)
		_skipInfo->scene = scene;
	else
		gameControl()->GetSceneControl()->ShowScene(scene, _part.GetInt(kActionPartInt) != 0, false);

	_action._stopped = false;
}

// The character walks (or, skipping, is put) to a point; with the flag the part waits until it is there.
void TGActionPartExecutor::cmdCharacterGoTo() {
	TGCharacter *character = gameControl()->GetCharacter(link());
	bool waitForEnd = (_part.GetInt(kActionPartAltInt2) != 0);

	if (!waitForEnd || !started()) {
		wxPoint target;

		target.x = _part.GetInt(kActionPartInt);
		target.y = _part.GetInt(kActionPartAltInt);
		character->GetRef().SetValue(_skip ? kCharacterPosition : kCharacterDestination, target, TSendEventEnum::kSendEvent);

		if (!waitForEnd)
			return;

		setStarted(true);
	}

	if (!_skip && character->IsWalking())
		_wait = true;
	else
		setStarted(false);
}

// The view scrolls to have an object in its middle.
void TGActionPartExecutor::cmdScrollToObject() {
	TVisObjRef object = link();
	const wxSize &size = gameControl()->GetScene()->GetVisibleSize();
	const wxPoint *position = object.GetPoint(kObjectPosition);
	wxPoint target;

	target.x = position->x - (size.width >> 1);
	target.y = position->y - (size.height >> 1);
	_game.SetValue(kGameScrollToPoint, target, TSendEventEnum::kForce);
}

void TGActionPartExecutor::cmdScrollToPoint() {
	wxPoint target;

	target.x = _part.GetInt(kActionPartInt);
	target.y = _part.GetInt(kActionPartAltInt);
	_game.SetValue(kGameScrollToPoint, target, TSendEventEnum::kForce);
}

// A character is put in a scene (at an object, facing the direction of the part - the object's own direction
// when it is -1).
void TGActionPartExecutor::cmdPlaceCharacter() {
	TVisObjRef character = orCurrentCharacter(link());
	TVisObjRef target = altLink();
	int direction = _part.GetInt(kActionPartInt);

	if (direction == -1)
		direction = target.GetInt(kObjectDirection);

	gameControl()->GetScene()->SetCharacter(character, target, direction);
}

// The outfit of the character (the parent of the outfit link) changes; the flag keeps the animations of the old
// one from being unloaded meanwhile.
void TGActionPartExecutor::cmdChangeOutfit() {
	TVisObjRef outfit = link();
	TVisObjRef owner = outfit.GetParent();
	TGCharacter *character = gameControl()->GetCharacter(owner);

	if (_part.GetInt(kActionPartInt) != 0)
		character->AllowUnloadingOutfitAnimations(false);

	owner.SetLink(kCharacterCurrentOutfit, outfit, true);
	character->AllowUnloadingOutfitAnimations(true);
}

void TGActionPartExecutor::cmdSetCommentSet() {
	TVisObjRef character = orCurrentCharacter(altLink());
	TVisObjRef commentSet = link();

	if (!commentSet.IsEmpty())
		character.SetLink(kCharacterCurrentCommentSet, commentSet, true);
}

void TGActionPartExecutor::cmdSetLanguage() {
	_game.SetLink(kGameStandardLanguage, link(), true);
}

void TGActionPartExecutor::cmdShowCharacter() {
	if (gameControl()->GetSceneControl()->FadingToNewScene()) {
		if (wxLog::loglevel >= 0) {
			logPartNotDone(L"'Show character' action part of action '%s' (data id: %d) was not executed because scene is currently faded.");
		}

		return;
	}

	TVisObjRef scene = gameControl()->GetCharacter(link())->GetRef().GetLink(kCharacterScene);

	if (_skip)
		_skipInfo->scene = scene;
	else
		gameControl()->GetSceneControl()->ShowScene(scene, _part.GetInt(kActionPartInt) != 0, false);
}

// The part shows, hides or toggles (0, 1, 2) the interface of the class in the link, of the current character.
void TGActionPartExecutor::cmdShowHideInterface() {
	TVisObjRef interfaceClass = link();
	TGCharacter *current = gameControl()->GetCurrentCharacter();
	bool found = false;

	for (TGInterface *candidate : current->GetInterfaces()) {
		if (!(candidate->GetRef().GetLink(kInterfaceInterfaceClass) == interfaceClass))
			continue;

		TVisObjRef interfaceRef = candidate->GetRef();

		found = true;

		if (interfaceRef.IsEmpty())
			continue;

		switch (_part.GetInt(kActionPartInt)) {
		case 0:
			interfaceRef.SetValue(kInterfaceVisible, true, TSendEventEnum::kSendEvent);
			break;
		case 1:
			interfaceRef.SetValue(kInterfaceVisible, false, TSendEventEnum::kSendEvent);
			break;
		case 2:
			interfaceRef.SetValue(kInterfaceVisible, !interfaceRef.GetBool(kInterfaceVisible), TSendEventEnum::kSendEvent);
			break;
		default:
			break;
		}
	}

	if (!found && wxLog::loglevel > 2) {
		TVisObjRef data = _action.GetDataObject();
		TVisObjRef characterRef = current->GetRef();
		wxString className = interfaceClass.IsEmpty() ? wxString(L"Empty") : interfaceClass.GetName().c_str();

		wxLog::logexpanded(L"Could not find interface with class '%s' for action part SHOW_HIDE_INTERFACE in action '%s' (data id: %d). Current character is '%s' (id: %d).",
		                   className.wc_str(), data.GetName().c_str().wc_str(), dataId(data),
		                   characterRef.GetName().c_str().wc_str(), dataId(characterRef));
	}
}

// A character that stands turns to an object, or to the direction of the part.
void TGActionPartExecutor::cmdTurnCharacter() {
	TVisObjRef character = orCurrentCharacter(link());

	if (character.GetInt(kCharacterState) != 2)
		return;

	TVisObjRef object = altLink();
	int direction;

	if (object.IsEmpty()) {
		direction = _part.GetInt(kActionPartInt);
	} else {
		wxPoint target = *object.GetPoint(kObjectPosition) + *object.GetPoint(kObjectOffset);
		const wxPoint *position = character.GetPoint(kCharacterPosition);

		direction = GetAngle((float)(target.x - position->x), (float)(target.y - position->y));
	}

	character.SetValue(kCharacterDirection, direction, TSendEventEnum::kSendEvent);
}

// The music of a scene (the current one when there is none in the link) changes; when the cutscene is skipped
// the scene is also told to `t_SkipCutsceneInfo` (the music is changed without a fade).
void TGActionPartExecutor::cmdSceneMusic() {
	TVisObjRef scene = link();

	if (scene.IsEmpty())
		scene = gameControl()->GetScene()->GetRef();

	scene.SetValue(kSceneMusicVolume, _part.GetInt(kActionPartInt), TSendEventEnum::kNoEvent);
	scene.SetValue(kSceneMusicBalance, _part.GetInt(kActionPartAltInt), TSendEventEnum::kNoEvent);

	if (!_skip) {
		if (g_engineVersion < EngineVersion::k503) {
			// (the scene is told, and THScene::OnEvent changes the music)
			scene.SetValue(kSceneBackgroundMusic, _part.GetPath(kActionPartPath), TSendEventEnum::kSendEvent);
			return;
		}

		// The music is set without telling the scene (no event), and when the scene is the one that is shown it
		// plays at once, fading in over the third integer
		scene.SetValue(kSceneBackgroundMusic, _part.GetPath(kActionPartPath), TSendEventEnum::kNoEvent);

		if (gameControl()->GetScene()->GetRef() == scene) {
			gameControl()->GetSoundManager()->Play(scene.GetPath(kSceneBackgroundMusic), TVisObjRef(), scene.GetInt(kSceneMusicVolume),
			                                       scene.GetInt(kSceneMusicBalance), false, TSoundTypeEnum::kMusic,
			                                       _part.GetInt(kActionPartAltInt2), 0);
		}

		return;
	}

	if (_part.GetPath(kActionPartPath).SameAs(scene.GetPath(kSceneBackgroundMusic)))
		return;

	bool listed = false;

	for (TVisionaireObject *object : _skipInfo->objects) {
		if (scene == *object) {
			listed = true;
			break;
		}
	}

	if (!listed)
		_skipInfo->objects.push_back(scene);

	scene.SetValue(kSceneBackgroundMusic, _part.GetPath(kActionPartPath), TSendEventEnum::kNoEvent);
}

void TGActionPartExecutor::cmdScrollToCharacter() {
	TVisObjRef character = orCurrentCharacter(link());

	_game.SetValue(kGameScrollCenterCharacter, _part.GetInt(kActionPartInt) == 0, TSendEventEnum::kSendEvent);
	_game.SetLink(kGameScrollCharacter, character, true);
}

// Plays a video; what happens to the sounds meanwhile is the part's (0: by what comes next - a part that changes
// the scene or the character after it makes it 3, anything else 1).
void TGActionPartExecutor::cmdPlayVideo() {
	if (_skip)
		return;

	int handleSounds = _part.GetInt(kActionPartAltInt);

	if (handleSounds == 0) {
		handleSounds = 1;

		int next = _action._active.GetInt(kActionActionPartIndex) + 1;

		if (next >= 0 && (size_t)next < _parts.size()) {
			int command = TVisObjRef(_parts.at(next)).GetInt(kActionPartCommand);

			if (command == kCommandChangeScene || command == kCommandShowScene || command == kCommandChangeCharacter ||
			        command == kCommandShowCharacter)
				handleSounds = 3;
		}
	}

	gameControl()->PlayAVI(_part.GetPath(kActionPartPath), _part.GetInt(kActionPartInt) != 0,
	                       static_cast<HandleSoundsEnum>(handleSounds));
	_action._active.SetValue(kActionActionPartIndex, _action._active.GetInt(kActionActionPartIndex) + 1,
	                         TSendEventEnum::kSendEvent);
	_wait = true;
}

// IF a variable (the link) and a number (a variable of the second link, or the part's own) are in the relation
// of the part (0 equal, 1 not equal, 2 less or equal, 3 less, 4 greater or equal, 5 greater).
void TGActionPartExecutor::cmdIfValue() {
	TTValue variable(link());
	int left = variable.GetInt(kValueInt);
	TTValue other(altLink());
	int right = other.IsEmpty() ? _part.GetInt(kActionPartAltInt) : other.GetInt(kValueInt);
	bool holds;

	switch (_part.GetInt(kActionPartInt)) {
	case 0:
		holds = (left == right);
		break;
	case 1:
		holds = (left != right);
		break;
	case 2:
		holds = (right >= left);
		break;
	case 3:
		holds = (right > left);
		break;
	case 4:
		holds = (right <= left);
		break;
	case 5:
		holds = (right < left);
		break;
	default:
		return;
	}

	if (!holds)
		ifFalse();
}

// A variable (the link) is set (0), added to (1), subtracted from (2), multiplied by (3) or divided by (4) a
// number (a variable of the second link, or the part's own).
void TGActionPartExecutor::cmdSetValue() {
	TTValue variable(link());
	int left = variable.GetInt(kValueInt);
	TTValue other(altLink());
	int right = other.IsEmpty() ? _part.GetInt(kActionPartAltInt) : other.GetInt(kValueInt);

	if (variable.IsEmpty()) {
		if (wxLog::loglevel > 0) {
			TVisObjRef data = _action.GetDataObject();

			wxLog::logexpanded(L"Value '%s' in 'Set value' action part of action '%s' (data id: %d) cannot be set because it is empty",
			                   variable.GetName().c_str().wc_str(), data.GetName().c_str().wc_str(), dataId(data));
		}

		return;
	}

	switch (_part.GetInt(kActionPartInt)) {
	case 0:
		variable.SetValue(kValueInt, right, TSendEventEnum::kSendEvent);
		break;
	case 1:
		variable.SetValue(kValueInt, right + left, TSendEventEnum::kSendEvent);
		break;
	case 2:
		variable.SetValue(kValueInt, left - right, TSendEventEnum::kSendEvent);
		break;
	case 3:
		variable.SetValue(kValueInt, right * left, TSendEventEnum::kSendEvent);
		break;
	case 4:
		// (a division by zero stops the original; here the variable stays as it is)
		if (right != 0)
			variable.SetValue(kValueInt, left / right, TSendEventEnum::kSendEvent);
		break;
	default:
		break;
	}
}

// A text is shown at a point of the scene; the same as kCommandShowText, but without a speaker.
void TGActionPartExecutor::cmdShowTextAt() {
	TextAlignmentEnum alignment = (TextAlignmentEnum)_game.GetInt(kGameSpeakerTextAlignment);
	TGameControl *control = gameControl();
	wxPoint position;

	position.x = _part.GetInt(kActionPartInt);
	position.y = _part.GetInt(kActionPartAltInt);

	if (_part.GetInt(kActionPartAltInt2) != 0) {
		if (_skip)
			return;

		TTText text(link());

		control->StartBackgroundText(text, nullptr, alignment, altLink(), position);
		return;
	}

	if (_skip) {
		if (started()) {
			control->ClearText(link());
			setStarted(false);
		}

		return;
	}

	TTText text(link());

	if (!started()) {
		control->StartText(text, nullptr, alignment, altLink(), position);
		setStarted(true);
	}

	if (started() && control->IsTextActive(text))
		_wait = true;
	else
		setStarted(false);
}

void TGActionPartExecutor::cmdStopSound() {
	TSoundManager *sounds = gameControl()->GetSoundManager();

	sounds->Stop(_part.GetPath(kActionPartPath));
}

// IF a character's direction (the link, or the current character) is within the part's numbers:
// kActionPartAltInt 0 within kActionPartAltInt2 of kActionPartInt, 1 from kActionPartInt up to
// kActionPartAltInt2 above it, and any other is always true.
void TGActionPartExecutor::cmdIfCharacterDirection() {
	TVisObjRef character = link();

	if (character.IsEmpty())
		character = _game.GetLink(kGameCurrentCharacter);

	int direction = character.GetInt(kCharacterDirection);
	int center = _part.GetInt(kActionPartInt);
	int mode = _part.GetInt(kActionPartAltInt);
	int range = _part.GetInt(kActionPartAltInt2);
	bool holds;

	if (mode == 0)
		holds = (direction >= center - range && direction <= center + range);
	else if (mode == 1)
		holds = (direction >= center && direction <= center + range);
	else
		holds = true;

	if (!holds)
		ifFalse();
}

} // End of namespace Visionnaire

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

#ifndef VISIONNAIRE_VSPLAYER_ACTIONS_TG_ACTION_EXECUTOR_H
#define VISIONNAIRE_VSPLAYER_ACTIONS_TG_ACTION_EXECUTOR_H

// Not an original class: the commands of TGAction::Execute().

#include "visionnaire/vsplayer/actions/tg_action.h"
#include "visionnaire/vstables/e_command.h"

namespace Visionnaire {

class TGCharacter;
class TGameControl;

class TGActionPartExecutor {
public:
	/** `skip`: the player is skipping the cutscene - the commands then do the end result of what
	 *  they do at once and tell `skipInfo` where the cutscene ends. */
	TGActionPartExecutor(TGAction &action, const TVisObjRef &part, const TVisObjRef &game, const TVList &parts,
	                     bool skip, t_SkipCutsceneInfo *skipInfo, bool &dialogEnded);

	/** Does the command of the part (a command that is not known is one that a plugin may have registered a function for). */
	void run(int command);

	bool _wait;
	bool _stay;
	bool _quit;
	/** An if that was not true went on to an else or an else if: that part is done without being looked at as a branch that was done. */
	bool _branchFound;
	/** The part the loop goes on at (a command that jumps sets it; -1: not changed). */
	int _newPosition;

private:
	/** A command that is not known: the function that a plugin registered for it is called with the action and the part. */
	void cmdPluginPart(int command);

	TGAction &_action;
	TVisObjRef _part;
	TVisObjRef _game;
	const TVList &_parts;
	bool _skip;
	t_SkipCutsceneInfo *_skipInfo;
	bool &_dialogEnded;

	TSAction &active() {
		return _action._active;
	}
	/** The part's values: the link (0xB4), the second link (0x122) and the integers (0xF2, 0x123,
	 *  0x24F). */
	TVisObjRef link() const;
	TVisObjRef altLink() const;
	/** The current character's record. */
	TVisObjRef currentCharacter() const;
	/** `ref`, or the current character's record when it is empty. */
	TVisObjRef orCurrentCharacter(const TVisObjRef &ref) const;
	/** `ref`, or the record of the scene that is shown when it is empty. */
	TVisObjRef orCurrentScene(const TVisObjRef &ref) const;
	/** The action part is not done until the thing that was started has ended: `started` is kept in
	 *  the record (kActionActionPartStarted). */
	bool started() const;
	void setStarted(bool started);
	/** The action's data object and its id, for the messages. */
	void logPartNotDone(const wchar_t *format);
	/** The if of the part is false: skip to its else or its end. */
	void ifFalse();

	void cmdElse();
	void cmdChangeScene();
	void cmdChangeCharacter();
	void cmdStartDialog();
	void cmdEndDialog();
	void cmdEndAction();
	void cmdShowAnimation();
	void cmdWaitAnimation();
	void cmdShowText();
	void cmdPlaySound(bool loop);
	void cmdWait();
	void cmdCharacterGoToObject();
	void cmdWaitCharacter();
	void cmdSetCommand();
	void cmdShowScene();
	void cmdCharacterGoTo();
	void cmdScrollToObject();
	void cmdScrollToPoint();
	void cmdPlaceCharacter();
	void cmdChangeOutfit();
	void cmdSetCommentSet();
	void cmdSetLanguage();
	void cmdShowCharacter();
	void cmdShowHideInterface();
	void cmdTurnCharacter();
	void cmdSceneMusic();
	void cmdScrollToCharacter();
	void cmdPlayVideo();
	void cmdIfValue();
	void cmdSetValue();
	void cmdShowTextAt();
	void cmdStopSound();
	void cmdIfCharacterDirection();
	void cmdSetMusicVolume();
	void cmdGoto();
	void cmdIfCurrentCharacter();
	void cmdClearItems();
	void cmdGiveAllItems();
	void cmdSetOutfitSpeed();
	void cmdRandomValue();
	void cmdIfCharacterInScene();
	void cmdFollowCharacter();
	void cmdStopFollowing();
	void cmdStopWalking();
	void cmdSetWalkingSound();
	void cmdSetFont();
	void cmdSetInterface();
	void cmdIfLanguage();
	void cmdSetCursor();
	void cmdIfCommand();
	void cmdCharacterActive();
	void cmdSaveObject();
	void cmdExecuteSavedObject();
	void cmdIfCurrentObject();
	void cmdSetObjectActive();
	void cmdClearSavedObject();
	void cmdSkipText();
	void cmdFade();
	void cmdSetVisibility(bool character);
	void cmdFadeInterface();
	void cmdSetLightMap();
	void cmdSetBrightness();
	void cmdSetItem();
	void cmdCharacterGoToPoint();
	void cmdDeleteSavegame();
	void cmdIfSavegame();
	void cmdSetAnimationIndex();
	void cmdWaitSound();
	void cmdSetScrollableArea(bool horizontal);
	void cmdSetTextOutput();
	void cmdPlaceCharacterAt();
	void cmdSetWaySystem();
	void cmdSetAnimationFrame(bool last);
	void cmdSetTextSpeed();
	void cmdRunScript();
	void cmdRunPartScript();
	void cmdSetCondition();
	void cmdIfCondition();
	void cmdHideCursor();
	void cmdHideInterfaces();
	void cmdEarthquake();
	void cmdCutscene();
	void saveGame(int slot, bool saveAfter);
	void cmdAutosave();
	void cmdGameSave();
	void cmdSetVolume();
	void cmdStartAction();
	void cmdPreloadAnimation();
	void cmdCharacterItem();
	void cmdScrollSavegames();
	void cmdMoveAnimation();
	void cmdSnoopAnimations();
	void cmdPreloadCharacter();
	void cmdShowObjectText();
	void cmdClearObjectText();
	void cmdWaitTalking();
	void cmdMoveObject(bool by);
	// Night of the Rabbit's commands 161-167
	void cmdIfCharacterHasItem();
	void cmdFadeOverlay();
	void cmdIfScript();
	void cmdWaitValue();
	void cmdWaitCondition();
	void cmdFadeSound();
	void cmdWaitAction();
	void cmdFadeBus();
	/** What a wait that is not done leaves: the part is looked at again on the next frame. `waiting`: the thing waited for has not
	 *  happened yet. */
	void waitWhile(bool waiting);
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_ACTIONS_TG_ACTION_EXECUTOR_H

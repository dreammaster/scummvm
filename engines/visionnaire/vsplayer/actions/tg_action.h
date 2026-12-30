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

#ifndef VISIONNAIRE_VSPLAYER_ACTIONS_TG_ACTION_H
#define VISIONNAIRE_VSPLAYER_ACTIONS_TG_ACTION_H

// The running scripted actions of the game - the cutscenes, the answers of the dialogs, what the commands of the
// interface do.

#include "common/std/list.h"
#include "common/std/map.h"
#include "common/std/vector.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vstables/records.h"

namespace Visionnaire {

enum class TMouseMessageEnum;
class TGameControl;

/** What the commands tell about the end of a cutscene that is skipped: the character that is the
 *  current one, the scene that is shown, and the objects (scenes) whose music was changed on the
 *  way. */
struct t_SkipCutsceneInfo {
	TVisObjRef character;
	TVisObjRef scene;
	TVList objects;
};

enum class TMouseEventEnum {
	kValue0 = 0,
	kValue1 = 1,
	kValue2 = 2,
	kValue3 = 3,
	kValue4 = 4,
	kValue7 = 7,
	kValue8 = 8,
	kValue9 = 9
};

class TGAction {
	friend class TGActionPartExecutor;

public:
	TGAction();
	/** `active` is the record of the state, `data` the action that runs. */
	TGAction(const TVisObjRef &active, const TVisObjRef &data);
	virtual ~TGAction();

	/** (not allowed: an action's record is made with the action) */
	TGAction &operator=(TVisObjRef &ref);
	bool operator==(const TGAction &other) const;
	bool operator==(const TVisObjRef &ref) const;

	/** The action that is run (its data object). */
	TVisObjRef GetDataObject() const;
	/** Whether the action is over (it is deleted by DeleteFinishedActions()). */
	bool IsFinished() const {
		return _finished;
	}
	/** The record of the running state (the "active action" that the scripts get). */
	const TVisObjRef &GetActive() const {
		return _active;
	}
	/** The scripts pause and resume an action. */
	void SetPaused(bool paused);
	/** A stopped action goes on: the time that the game was stopped does not count. */
	void ContinueStoppedAction();
	/** Does the action's parts: see the top of this file. */
	void Execute(bool skip, t_SkipCutsceneInfo *skipInfo);
	/** Saves the state: how long the action has been paused, and whether the record is saved at
	 *  all (a finished action is only kept in the saved game while a cutscene it ended is still
	 *  to be skipped). */
	void Save();
	/** Restores the state from the record of a saved game. */
	void Load(const TVisObjRef &active);

	/** Starts an animation (an object's or a character's) for an action part; the animation that
	 *  was started (null: none). */
	static class TGAnimation *ShowAnimation(TVisObjRef &animation, bool reverse);
	/** Hides an animation again. */
	static void HideAnimation(const TVisObjRef &animation);
	/** Whether the animation is still running. */
	static bool WaitOnAnimation(TVisObjRef &animation);

	// The running actions.
	static Std::vector<TGAction *> &GetRunningActions();
	/** (Night of the Rabbit) The running action whose data object is `data` (null: it is not running, or `data` is empty). */
	static TGAction *GetRunningAction(const TVisObjRef &data);
	/** Starts the action `action`, once: the one that is running already is returned when it is
	 *  (null: the action is empty). */
	static TGAction *AddRunningAction(const TVisObjRef &action);
	/** Stops the action that has the id of `id` (of the active record or, with `byData`, of the
	 *  data object); it is deleted by DeleteFinishedActions(). */
	static void DeleteRunningAction(const TVisObjRef &id, bool byData);
	/** Deletes the actions that are over (and not being executed). */
	static void DeleteFinishedActions();
	/** Deletes all actions. */
	static void ClearActions();
	/** Lets go of the actions and of what the scripts and plugins registered, for the next game. */
	static void CleanUp();
	/** Ends all actions. */
	static void FinishAllActions();
	/** The game stops (a menu): all actions that are running are stopped with it. */
	static void StopRunningActions();
	/** The game goes on: the stopped actions go on. */
	static void ContinueStoppedActions();
	/** Executes all running actions (each frame, not while a video is playing). */
	static void ContinueRunningActions(bool skip);
	static TVisObjRef GetActionByName(const wxString &name);
	static TVisObjRef GetActionById(int id);
	static void GetActions(TVList &outActions);
	/** For the console: the running actions, and the action part each is at. */
	static void PrintRunningActions(Std::list<wxString> &outLines);
	/** The player skips the cutscene that is running. */
	static void SkipCutscene();
	/** All running actions save their state (the saved game), and are made again (a loaded game). */
	static void SaveActions();
	static void LoadActions();
	static TMouseEventEnum ConvertToEvent(TMouseMessageEnum msg);
	/** The action that is saving the game (set by its save command for the save: the saved game
	 *  is then of the action as it is after the save). */
	static const TVisObjRef &GetSaveAction() {
		return *s_saveAction;
	}

protected:
	TSAction _active;
	bool _paused;
	bool _stopped;
	bool _finished;
	bool _executing;
	TTimer _timer;
	TVisObjRef _data;

public:
	/** (Night of the Rabbit, the global ActionPartToLuaRef) The Lua function (a reference in the registry) that a plugin registered for a
	 *  command that the engine does not know, by the number of the command. */
	static Std::unordered_map<int, int> *ActionPartToLuaRef;

	/** (Night of the Rabbit, TGAction::actionPartHook) The Lua function that is asked before an action part of a command is
	 *  executed, by the number of the command: a true answer means that the script has done the part. Set with
	 *  system.registerActionPartHook(command, "functionName"); an empty name takes it away. */
	static Std::unordered_map<int, Common::String> *actionPartHook;

private:
	/** (5.3, TGAction::SkipToNextExecutable) The part that follows the one at `position` (an if that is not true, or an else that was
	 *  come to from the branch that was done) in the if: the else or the else if (an if with the second integer 1, which shares the end
	 *  if of the if it follows) of the same level when `toEnd` is false (`branchFound` is then true: it is done without asking
	 *  again), else the end if of it. A disabled part is passed. The part index of the record goes up with every part passed.
	 *  @return the position that Execute() goes on at (the parts' end when the if has no end) */
	size_t skipToNextExecutable(const TVList &parts, size_t position, bool toEnd, bool &branchFound);

	static Std::vector<TGAction *> *s_runningActions;
	static Std::unordered_map<int, int> *s_actionIdToRunningAction;
	static bool s_deletedActions;
	static TVisObjRef *s_saveAction;

	/** Puts the action into the list and the table (the place at the end). */
	static void registerAction(TGAction *action);

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_ACTIONS_TG_ACTION_H

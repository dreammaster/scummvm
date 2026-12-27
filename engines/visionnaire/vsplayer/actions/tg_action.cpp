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

#include "visionnaire/vsplayer/actions/tg_action.h"

#include <cstdarg>
#include <cwchar>

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vsplayer/handlers/th_action.h"
#include "visionnaire/vsplayer/tg_character.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/control/master_control.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/vsplayer/actionGame.cpp";

// The scale (percent) an animation of a part is started with.
static const float kAnimationScale = 100.0f;

// TGameControl implements everything used from it here, but g_pGameControl is only
// declared as TMasterControl* (app_globals.h) - the same cast the other classes use.
static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

std::vector<TGAction *> TGAction::s_runningActions;
std::map<int, std::string> TGAction::actionPartHook;
std::map<int, int> TGAction::ActionPartToLuaRef;
std::unordered_map<int, int> TGAction::s_actionIdToRunningAction;
bool TGAction::s_deletedActions = false;
TVisObjRef TGAction::s_saveAction;

// The actions' trace messages: bit 1 of g_traceFlags and the log level above 1.
static bool traceActions() {
	return (g_traceFlags & 2) && wxLog::loglevel > 1;
}

// (the formats are the original's, where %s is a wide string: see wxLog::logexpanded)
static wxString format(const wchar_t *fmt, ...) {
	std::wstring portableFmt;

	for (const wchar_t *p = fmt; *p; ++p) {
		portableFmt += *p;

		if (*p == L'%' && p[1] == L's')
			portableFmt += L'l';
	}

	wchar_t buffer[1024];
	va_list args;

	va_start(args, fmt);
	vswprintf(buffer, 1024, portableFmt.c_str(), args);
	va_end(args);
	return wxString(buffer);
}

static int dataId(const TVisObjRef &ref) {
	return PackVisId(ref.GetId());
}

TGAction::TGAction() : _paused(false), _stopped(false), _finished(false), _executing(false) {
}

// The record is named like the action it runs.
TGAction::TGAction(const TVisObjRef &active, const TVisObjRef &data)
	: _active(active), _paused(false), _stopped(false), _finished(false), _executing(false), _data(data) {
	_active.SetName(_data.GetName());
}

// The record is removed with the action.
TGAction::~TGAction() {
	_active.Remove();
}

// The assignment is not valid.
TGAction &TGAction::operator=(TVisObjRef &ref) {
	x_assert(false, "false", kSourceFile, 0x4C);
	_active = TSAction(ref);
	return *this;
}

// The same action is the one with the same part index and record.
bool TGAction::operator==(const TGAction &other) const {
	if (_active.GetInt(kActionActionPartIndex) != other._active.GetInt(kActionActionPartIndex))
		return false;

	return _active == other._active;
}

bool TGAction::operator==(const TVisObjRef &ref) const {
	return _active == ref;
}

TVisObjRef TGAction::GetDataObject() const {
	return _data;
}

void TGAction::SetPaused(bool paused) {
	_paused = paused;
}

// An action that was stopped for a menu goes on, and the time it was stopped is taken from its timer (a timer
// started before it never runs backwards).
void TGAction::ContinueStoppedAction() {
	if (!_stopped || _finished)
		return;

	_stopped = false;

	if (traceActions()) {
		wxLog::logexpanded(L"\"%s\" (active id: %d, data id: %d)", _data.GetName().c_str().wc_str(), dataId(_active), dataId(_data));
	}

	if (_active.GetBool(kActionTimerStarted)) {
		_timer.AdjustTimer(TGameControl::GetStopTime().GetTime());

		if (_timer.GetTime() < 0)
			_timer.SetTime();
	}
}

// An animation of an object is started for the object, an animation of a character is the character's own
// animation (4).
TGAnimation *TGAction::ShowAnimation(TVisObjRef &animation, bool reverse) {
	TVisObjRef owner = animation.GetParent();

	if (owner.GetId()[3] == 0x11) {
		// The animation of a character's outfit
		TGCharacter *character = gameControl()->GetCharacter(owner.GetParent());

		if (character->IsCharacterAnimRunning())
			return nullptr;

		TGAnimation *started = character->StartCharacterAnim(animation, TCharacterAnimEnum::kCharacterAnim, reverse);

		if (started)
			started->SetStartedByUser(true);

		return started;
	}

	TVisObjRef parent = animation.GetParent();

	if (TGAnimation::AnimationIsRunning(animation))
		return nullptr;

	TManagedObject *object = gameControl()->GetObject(parent);
	TGAnimation *started = TGAnimation::StartAnimation(animation, object, reverse, kAnimationScale, -1);

	if (!started)
		return nullptr;

	started->SetStartedByUser(true);

	if (object)
		object->SetAnimation(started);

	return started;
}

void TGAction::HideAnimation(const TVisObjRef &animation) {
	if (animation.IsEmpty())
		return;

	if (animation.GetParent().GetId()[3] != 0x11) {
		TGAnimation::HideAnimation(animation);
		return;
	}

	TVisObjRef character = animation.GetParent().GetParent();

	if (character.IsEmpty())
		return;

	TGCharacter *tgCharacter = gameControl()->GetCharacter(character);

	if (tgCharacter->IsCharacterAnimRunning() && tgCharacter->GetCharacterAnim() == animation)
		tgCharacter->StopCharacterAnim(TCharacterAnimEnum::kNone, true);
}

// An animation of an object (table 9) is running when the animation system says so, one of a character (0) when
// the character's animation is.
bool TGAction::WaitOnAnimation(TVisObjRef &animation) {
	if (animation.IsEmpty())
		return false;

	if (animation.GetId()[3] == 9)
		return TGAnimation::AnimationIsRunning(animation);

	if (animation.GetId()[3] != 0)
		return false;

	return gameControl()->GetCharacter(animation)->IsCharacterAnimRunning();
}

std::vector<TGAction *> &TGAction::GetRunningActions() {
	return s_runningActions;
}

// The table from the id of the data object to the place in the running actions (a finished action stays in it
// until DeleteFinishedActions()).
TGAction *TGAction::GetRunningAction(const TVisObjRef &data) {
	if (data.IsEmpty())
		return nullptr;

	auto found = s_actionIdToRunningAction.find(dataId(data));

	if (found == s_actionIdToRunningAction.end())
		return nullptr;

	return s_runningActions[found->second];
}

void TGAction::DeleteRunningAction(const TVisObjRef &id, bool byData) {
	for (TGAction *action : s_runningActions) {
		if (action->_finished)
			continue;

		bool found = byData ? (dataId(action->_data) == dataId(id)) : (dataId(action->_active) == dataId(id));

		if (!found)
			continue;

		action->_stopped = true;
		action->_finished = true;

		if (traceActions()) {
			wxLog::logexpanded(L"Action stopped: \"%s\" (active id: %d, data id: %d)", action->_data.GetName().c_str().wc_str(),
			                   dataId(action->_active), dataId(action->_data));
		}

		return;
	}

	if (traceActions()) {
		wxLog::logexpanded(L"Action was not stopped because it is not running: \"%s\" (data id: %d)",
		                   id.GetName().c_str().wc_str(), dataId(id));
	}
}

// The table of the actions is made again when one was deleted.
void TGAction::DeleteFinishedActions() {
	x_assert(s_runningActions.size() == s_actionIdToRunningAction.size(),
	         "RunningActions.size() == ActionIdToRunningAction.size()", kSourceFile, 0x960);

	s_deletedActions = true;

	bool deleted = false;

	for (size_t i = 0; i < s_runningActions.size();) {
		TGAction *action = s_runningActions[i];

		if (action->_finished && !action->_executing) {
			s_runningActions.erase(s_runningActions.begin() + i);
			delete action;
			deleted = true;
		} else {
			i++;
		}
	}

	if (!deleted && s_actionIdToRunningAction.size() == s_runningActions.size())
		return;

	s_actionIdToRunningAction.clear();

	for (size_t i = 0; i < s_runningActions.size(); i++)
		s_actionIdToRunningAction[dataId(s_runningActions[i]->_data)] = (int)i;

	x_assert(s_runningActions.size() == s_actionIdToRunningAction.size(),
	         "RunningActions.size() == ActionIdToRunningAction.size()", kSourceFile, 0x976);
}

void TGAction::ClearActions() {
	for (TGAction *action : s_runningActions)
		delete action;

	s_actionIdToRunningAction.clear();
	s_runningActions.clear();
}

void TGAction::FinishAllActions() {
	for (TGAction *action : s_runningActions)
		action->_finished = true;
}

void TGAction::StopRunningActions() {
	if (traceActions())
		wxLog::logexpanded(L"The following actions are stopped because changing from scene to a menu:");

	for (TGAction *action : s_runningActions) {
		if (action->_finished)
			continue;

		action->_stopped = true;

		if (traceActions()) {
			wxLog::logexpanded(L"\"%s\" (active id: %d, data id: %d)", action->_data.GetName().c_str().wc_str(),
			                   dataId(action->_active), dataId(action->_data));
		}
	}

	if (traceActions())
		wxLog::logexpanded(L"---end of stopped actions---");
}

void TGAction::ContinueStoppedActions() {
	if (traceActions())
		wxLog::logexpanded(L"The following actions are continued because changing from menu to a scene:");

	for (size_t i = 0; i < s_runningActions.size(); i++)
		s_runningActions[i]->ContinueStoppedAction();

	if (traceActions())
		wxLog::logexpanded(L"---end of continued actions---");
}

TVisObjRef TGAction::GetActionByName(const wxString &name) {
	for (TGAction *action : s_runningActions) {
		if (action->_active.GetName() == name)
			return action->_active;
	}

	return TVisObjRef();
}

TVisObjRef TGAction::GetActionById(int id) {
	for (TGAction *action : s_runningActions) {
		if (dataId(action->_active) == id)
			return action->_active;
	}

	return TVisObjRef();
}

void TGAction::GetActions(TVList &outActions) {
	outActions.clear();

	for (TGAction *action : s_runningActions)
		outActions.push_back(action->_active);
}

// What the console shows of the running actions.
void TGAction::PrintRunningActions(std::list<wxString> &outLines) {
	outLines.push_back(wxString(L"Running Actions:"));

	if (s_runningActions.empty()) {
		outLines.push_back(wxString(L"No actions running"));
		return;
	}

	for (TGAction *action : s_runningActions) {
		TVList parts;

		action->_data.GetList(kActionActionParts, parts);

		int index = action->_active.GetInt(kActionActionPartIndex);

		outLines.push_back(format(L"Action \"%s\" (active id: %d, data id: %d)", action->_data.GetName().c_str().wc_str(),
		                          dataId(action->_active), dataId(action->_data)));

		if (index >= 0 && (size_t)index < parts.size()) {
			TVisObjRef part(parts.at(index));

			outLines.push_back(format(L"Current action part: \"%s\" (id: %d)", part.GetName().c_str().wc_str(),
			                          dataId(part)));
		}

		outLines.push_back(wxString(L""));
	}
}

// The actions of a mouse message are the event numbers of the table (message 2 ... 13), none for the others.
TMouseEventEnum TGAction::ConvertToEvent(TMouseMessageEnum msg) {
	static const TMouseEventEnum kEvents[12] = {
		TMouseEventEnum::kValue3, TMouseEventEnum::kValue1, TMouseEventEnum::kValue1, TMouseEventEnum::kValue4,
		TMouseEventEnum::kValue0, TMouseEventEnum::kValue0, TMouseEventEnum::kValue2, TMouseEventEnum::kValue2,
		TMouseEventEnum::kValue7, TMouseEventEnum::kValue7, TMouseEventEnum::kValue8, TMouseEventEnum::kValue9
	};
	unsigned int index = (unsigned int)msg - 2;

	return (index > 0xB) ? TMouseEventEnum::kValue0 : kEvents[index];
}

// The paused time that was saved is taken off the timer.
void TGAction::Load(const TVisObjRef &active) {
	_stopped = false;
	_timer.SetTime();
	_timer.AdjustTimer(-(long)active.GetInt(kActionPauseTime));
	_finished = false;
}

// A finished action is kept in the saved game only when it is not empty; the time it has been running is what is
// saved of an action that has its timer going.
void TGAction::Save() {
	if (_finished && !_active.IsEmpty()) {
		_active.SetTemporary(true);
		return;
	}

	if (_stopped && _active.GetBool(kActionTimerStarted)) {
		TTimer elapsed = _timer;

		elapsed.AdjustTimer(TGameControl::GetStopTime().GetTime());
		_active.SetValue(kActionPauseTime, (int)elapsed.GetTime(), TSendEventEnum::kSendEvent);
	}

	_active.SetTemporary(false);
}

void TGAction::SaveActions() {
	for (TGAction *action : s_runningActions)
		action->Save();
}

// An action is started once; its record is made new.
TGAction *TGAction::AddRunningAction(const TVisObjRef &action) {
	if (action.IsEmpty()) {
		if ((g_traceFlags & 2) && wxLog::loglevel > 0) {
			wxLog::logexpanded(L"Action not added because it is empty: \"%s\" (data id: %d)", action.GetName().c_str().wc_str(),
			                   dataId(action));
		}

		return nullptr;
	}

	auto found = s_actionIdToRunningAction.find(dataId(action));

	if (found != s_actionIdToRunningAction.end()) {
		if (traceActions()) {
			wxLog::logexpanded(L"Action not added because it is already running: \"%s\" (data id: %d)",
			                   action.GetName().c_str().wc_str(), dataId(action));
		}

		return s_runningActions[found->second];
	}

	TVisObjRef active = gameControl()->GetVisionaire()->CreateActiveObject(0x19, action);

	if (traceActions()) {
		wxLog::logexpanded(L"Action added: \"%s\" (active id: %d, data id: %d)", action.GetName().c_str().wc_str(), dataId(active),
		                   dataId(action));
	}

	TGAction *added = new THAction(active, action);

	registerAction(added);
	return added;
}

void TGAction::registerAction(TGAction *action) {
	s_runningActions.push_back(action);
	s_actionIdToRunningAction[dataId(action->_data)] = (int)s_runningActions.size() - 1;
}

// The records of the saved game are made into actions again; the ones that were running before are ended.
void TGAction::LoadActions() {
	for (TGAction *action : s_runningActions)
		action->_finished = true;

	TVList records;

	gameControl()->GetVisionaire()->GetList(0x19, records, false);

	for (TVisionaireObject *record : records) {
		TVisObjRef data(record->GetLink(kActionSavedObject));

		if (data.IsEmpty()) {
			if (traceActions()) {
				wxLog::logexpanded(L"Failed to load action: \"%s\" (active id: %d). Could not find original action.",
				                   record->GetName().c_str(), PackVisId(record->GetId()));
			}

			continue;
		}

		TGAction *action = new THAction(TVisObjRef(*record), data);

		registerAction(action);
		action->Load(TVisObjRef(*record));

		if (traceActions()) {
			wxLog::logexpanded(L"Action loaded: \"%s\" (active id: %d, data id: %d)", action->_data.GetName().c_str().wc_str(),
			                   dataId(action->_active), dataId(action->_data));
		}
	}
}

} // End of namespace Visionnaire

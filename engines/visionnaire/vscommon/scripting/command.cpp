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

#include "visionnaire/vscommon/scripting/command.h"

#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vscommon/scripting/lua_api.h"
#include "visionnaire/vscommon/obj_access.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/vscommon/scripting/command.cpp";

TVisionaireGame *Game = nullptr;
TCommandQueue *CommandQueue = nullptr;
void (*CommandCallback)() = nullptr;
TArgument *TCommand::Result = nullptr;

/** The syntaxes of the commands, by name. */
static Std::unordered_map<Common::String, TArgSyntax *> *RegisteredCommands = nullptr;

TCommand::~TCommand() {
}

TCommandQueue::~TCommandQueue() {
	Clear();
}

void TCommandQueue::AddCommand(TCommand *command) {
	DeleteUndone();
	_commands.push_back(command);
	_lastDone++;
	x_assert(_lastDone == static_cast<int>(_commands.size()) - 1, "LastDone == Queue.size()-1", kSourceFile, 0x98);
}

// The command is cleaned up and deleted.
bool TCommandQueue::DeleteCommand(size_t position) {
	if (position >= _commands.size())
		return false;

	TCommand *command = _commands[position];

	command->CleanUp();
	delete command;
	_commands.erase(_commands.begin() + position);

	if (static_cast<int>(position) <= _lastDone)
		_lastDone--;

	return true;
}

// From the last to the first of those after the one done last.
void TCommandQueue::DeleteUndone() {
	while (_lastDone + 1 < static_cast<int>(_commands.size()))
		DeleteCommand(_commands.size() - 1);
}

// Going back from the last command, the first command that has a group marker and is not the end of one (null if
// the last is a plain command).
TCommand *TCommandQueue::GetFirstCmdOfGroup() const {
	for (int i = static_cast<int>(_commands.size()) - 1; i >= 0; i--) {
		TCommand *command = _commands[i];

		if (command->_groupMarker != TCommand::grpNone)
			return command->_groupMarker == TCommand::grpBegin ? command : nullptr;
	}

	return nullptr;
}

void TCommandQueue::Clear() {
	for (size_t i = _commands.size(); i > 0; i--) {
		TCommand *command = _commands[i - 1];

		command->CleanUp();
		delete command;
	}

	_commands.clear();
	_lastDone = -1;
}

bool TCommandQueue::Undo() {
	if (_lastDone < 0) {
		if (wxLog::loglevel > 1)
			wxLog::logexpanded("No command to undo in queue.");

		return false;
	}

	bool done;
	TCommand *command = _commands[_lastDone];

	if (command->_groupMarker == TCommand::grpEnd) {
		// a group is undone from its end to its beginning
		done = true;

		for (;;) {
			command = _commands[_lastDone];

			if (!command->Undo())
				done = false;

			_lastDone--;

			if (command->_groupMarker == TCommand::grpBegin)
				break;
		}
	} else {
		_lastDone--;
		done = command->Undo();
	}

	if (CommandCallback)
		CommandCallback();

	return done;
}

bool TCommandQueue::Redo() {
	int next = _lastDone + 1;

	if (next >= static_cast<int>(_commands.size())) {
		if (wxLog::loglevel > 1)
			wxLog::logexpanded("No command to redo in queue.");

		return false;
	}

	bool done;
	TCommand *command = _commands[next];

	if (command->_groupMarker == TCommand::grpBegin) {
		// a group is redone from its beginning to its end
		done = true;

		for (;;) {
			command = _commands[_lastDone + 1];

			if (!command->Redo())
				done = false;

			_lastDone++;

			if (command->_groupMarker == TCommand::grpEnd)
				break;
		}
	} else {
		_lastDone = next;
		done = command->Redo();
	}

	if (CommandCallback)
		CommandCallback();

	return done;
}

// What the command was for.
wxString TCommandQueue::GetAsString(size_t position) const {
	if (position >= _commands.size()) {
		if (wxLog::loglevel > 0)
			wxLog::logexpanded("Command-queue index out of bounds");

		return wxString("NA?????");
	}

	return _commands[position]->_commandText;
}

bool ExecuteCommand(const wxString &commandText, const TArgument **result, TCommand::GroupMarkerType marker,
                    const wxString &description) {
	int before = CommandQueue->_lastDone;
	bool done = false;

	if (luaL_loadstring(L, commandText.mb_str()) == 0 && lua_pcall(L, 0, LUA_MULTRET, 0) == 0) {
		if (result)
			*result = TCommand::Result;

		// a command that went into the queue gets the text and the group marker
		if (CommandQueue->_lastDone + 1 > before + 1) {
			TCommand *command = CommandQueue->_commands.at(CommandQueue->_commands.size() - 1);

			command->_groupMarker = marker;
			command->_commandText = commandText;
			command->_description = description;
		}

		done = true;
	} else {
		const char *message = lua_tolstring(L, -1, nullptr);
		wxString text;

		toUTF(&text, message ? message : "");

		if (wxLog::loglevel >= 0) {
			wxLog::logexpanded("%s", text.mb_str().c_str());
			wxLog::logexpanded("Command string: %s", commandText.mb_str().c_str());
		}

		lua_settop(L, -2);
	}

	if (CommandCallback)
		CommandCallback();

	return done;
}

// The last command of the queue ends the group that began at the nearest command before it that is marked as a
// beginning (a begin alone is no group).
void CloseOpenedCmdGroup() {
	int last = CommandQueue->_lastDone;

	if (last < 0) {
		x_assert(false, "false", kSourceFile, 0x170);
		return;
	}

	TCommand *end = CommandQueue->_commands.at(last);

	if (end->_groupMarker == TCommand::grpBegin) {
		end->_groupMarker = TCommand::grpNone;
		return;
	}

	int i = last - 1;

	for (; i >= 0; i--) {
		TCommand *command = CommandQueue->_commands.at(i);

		if (command->_groupMarker == TCommand::grpBegin) {
			end->_groupMarker = TCommand::grpEnd;
			break;
		}

		x_assert(command->_groupMarker != TCommand::grpEnd, "cmd->GroupMarker != TCommand::grpEnd", kSourceFile, 0x16A);
	}

	x_assert(i >= 0, "i >= 0", kSourceFile, 0x16C);
}

bool RegisterCommand(const wxString &name, TArgSyntax *syntax) {
	if (!syntax)
		return false;

	Common::String key(name.mb_str());

	if (RegisteredCommands->contains(key)) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("Command \"%s\" already defined.", name.mb_str().c_str());

		return false;
	}

	(*RegisteredCommands)[key] = syntax;
	return true;
}

const TArgSyntax *FindCommandSyntax(const char *name) {
	auto found = RegisteredCommands->find(name);

	return found == RegisteredCommands->end() ? nullptr : found->_value;
}

void UnregisterCommands() {
	for (auto &command : *RegisteredCommands)
		delete command._value;

	RegisteredCommands->clear();
}

void RegisterCommandFunction(const char *name, lua_CFunction function, void (*getSyntax)(TArgSyntax &)) {
	lua_pushcclosure(L, function, 0);
	lua_setglobal(L, name);

	TArgSyntax *syntax = new TArgSyntax();

	getSyntax(*syntax);

	if (!RegisterCommand(wxString(name), syntax))
		delete syntax;
}

void CloseCommands() {
	TCommand::Result->Clear();
	delete CommandQueue;
	CommandQueue = nullptr;
	UnregisterCommands();
	CloseLua();
	Game = nullptr;
}

void ClosePlayerCommands() {
	CloseCommands();
}

void InitCommands(TVisionaireGame *game, const wxString &appDir, const wxString &resourcesDir, const wxString &unused) {
	x_assert(Game == nullptr, "Game == NULL", kSourceFile, 0x2F);
	Game = game;
	InitLua(game, appDir, resourcesDir, unused);
	InitObjectAccess(game);
	CommandQueue = new TCommandQueue();
}

void initCommandStatics() {
	RegisteredCommands = new Std::unordered_map<Common::String, TArgSyntax *>();
}

void deinitCommandStatics() {
	UnregisterCommands();
	delete RegisteredCommands;
	RegisteredCommands = nullptr;
}

void TCommand::initStatics() {
	TCommand::Result = new TArgument();
}

void TCommand::deinitStatics() {
	delete TCommand::Result;
	TCommand::Result = nullptr;
}

} // End of namespace Visionnaire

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

#ifndef VISIONNAIRE_VSCOMMON_SCRIPTING_COMMAND_H
#define VISIONNAIRE_VSCOMMON_SCRIPTING_COMMAND_H

// The functions that the scripts call (getObject, startAction, startSound ...) are commands. A command is an
// object of a class derived from TCommand that has its own Lua function

#include "common/std/vector.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vscommon/scripting/argument.h"
#include "visionnaire/vscommon/scripting/argument_parser.h"
#include "visionnaire/vscommon/scripting/argument_syntax.h"
#include "visionnaire/vscommon/scripting/vis_lua.h"
#include "visionnaire/vscommon/scripting/lua_api.h"

namespace Visionnaire {

class TVisionaireGame;

class TCommand {
public:
	/** Commands can be grouped to be undone together: the first of a group is marked grpBegin and the last
	 *  grpEnd. */
	enum GroupMarkerType { grpNone = 0, grpBegin = 1, grpEnd = 2 };

	virtual ~TCommand();

	virtual bool CanUndo() const {
		return false;
	}
	/** Reads the arguments from the parser and does the command. */
	virtual bool Do() = 0;
	/** Does the command (again). */
	virtual bool Redo() = 0;
	virtual bool Undo() {
		return false;
	}
	virtual void CleanUp() {
	}

	/** The arguments of the call. */
	TArgParser _parser;
	/** The text the command was given in (by ExecuteCommand()) and what it was for. */
	wxString _commandText;
	wxString _description;
	GroupMarkerType _groupMarker = grpNone;

	/** The result of the last command that was called. */
	static TArgument *Result;

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

/** The commands that can be undone and redone (for the editor). */
class TCommandQueue {
public:
	TCommandQueue() = default;
	~TCommandQueue();

	/** Puts the command at the end, after the one that was undone last (those are dropped). */
	void AddCommand(TCommand *command);
	bool DeleteCommand(size_t position);
	/** Drops the commands that were undone. */
	void DeleteUndone();
	/** The first command of the group that the last one is in. */
	TCommand *GetFirstCmdOfGroup() const;
	void Clear();
	/** Undoes the last command done (the whole group when it ends one). */
	bool Undo();
	bool Redo();
	wxString GetAsString(size_t position) const;

	/** The number of the last command done (-1 if none). */
	int _lastDone = -1;
	Std::vector<TCommand *> _commands;
};

/** The game whose commands run (InitCommands()) - a global of the original. */
extern TVisionaireGame *Game;
/** The commands done that can be undone. */
extern TCommandQueue *CommandQueue;
/** Called by the queue after an undo or redo. */
extern void (*CommandCallback)();

/** Makes the Lua state and the object access for `game` (once), and the command queue. */
void InitCommands(TVisionaireGame *game, const wxString &appDir, const wxString &resourcesDir, const wxString &unused);
/** InitCommands() and then all the commands of the player (command list in player_commands.cpp). */
void InitPlayerCommands(TVisionaireGame *game, const wxString &appDir, const wxString &resourcesDir, const wxString &unused);
/** Registers the commands both the editor and the player have (getObject and getTime). */
void InitCommonCommands();
void ClosePlayerCommands();
void CloseCommands();

/** Registers the syntax of a command (the command is then known by that name); false if there is one. The
 *  syntax is the registry's from then on. */
bool RegisterCommand(const wxString &name, TArgSyntax *syntax);
/** The syntax of the command of that name, or null. */
const TArgSyntax *FindCommandSyntax(const char *name);
void UnregisterCommands();

/** Registers a command: its function in Lua and its syntax, which `getSyntax` fills in. */
void RegisterCommandFunction(const char *name, lua_CFunction function, void (*getSyntax)(TArgSyntax &));

/** The Lua function of a command. */
template<class Cmd>
int RunCommand(lua_State *state, const char *name) {
	Cmd *command = new Cmd();
	const TArgSyntax *syntax = FindCommandSyntax(name);

	if (!syntax) {
		delete command;

		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("No syntax defined for command %s", name);

		return 0;
	}

	TCommand::Result->Clear();

	if (!command->_parser.ParseArguments(*syntax)) {
		delete command;
		return luaL_error(state, "Invalid syntax for command %s", name);
	}

	if (!command->Do()) {
		delete command;
		return luaL_error(state, "Failed to execute command %s", name);
	}

	int results = TCommand::Result->GetType() != TArgType::kNone ? 1 : 0;

	if (CommandQueue && command->CanUndo())
		CommandQueue->AddCommand(command);
	else
		delete command;

	return results;
}

/** Runs a piece of Lua that calls a command (the editor's console); its result is put into `result`, and
 *  the command it made (if it can be undone) is marked with the group marker and the description. */
bool ExecuteCommand(const wxString &commandText, const TArgument **result, TCommand::GroupMarkerType marker,
                    const wxString &description);
/** Ends the group of commands that was begun. */
void CloseOpenedCmdGroup();

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_SCRIPTING_COMMAND_H

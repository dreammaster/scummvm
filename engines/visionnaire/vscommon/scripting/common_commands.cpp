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

// The two commands that both the editor and the player have, getObject and getTime.
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/vscommon/obj_access.h"
#include "visionnaire/vscommon/scripting/command.h"
#include "visionnaire/vscommon/scripting/lua_conversion.h"
#include "visionnaire/vscommon/scripting/vis_lua_objects.h"

namespace Visionnaire {

// getObject(path [, logWarning]): the Visionaire object of the path (see obj_access.h): `Conditions[door_open?]`
// finds the condition of that name in the whole table; `Scenes[office].SceneConditions[door_open?]` the one
// linked to the scene.
class CmdGetObject : public TCommand {
public:
	bool Do() override;
	bool Redo() override;

	wxString _path;
	bool _warn = false;
};

static void CmdGetObject_GetSyntax(TArgSyntax &syntax) {
	syntax.AddArg(TArgType::kString, true);
	syntax.AddArg(TArgType::kBool, false);
}

bool CmdGetObject::Do() {
	const TArgument *argument = nullptr;

	if (_parser.GetArgument(0, &argument))
		_path = argument->GetString();

	if (_parser.GetArgument(1, &argument))
		_warn = argument->GetBool();
	else
		_warn = true;

	return Redo();
}

bool CmdGetObject::Redo() {
	TVisObjRef object;

	FindObjectByNameOrId(_path, object, _warn);
	Result->Set(object);
	Result->ToLua();
	return true;
}

// getTime([{reset = true}]): the milliseconds since the command was called the first time (or the timer was reset).
// Call it twice to measure a time.
class CmdGetTime : public TCommand {
public:
	bool Do() override;
	bool Redo() override;

	bool _reset = false;
};

static void CmdGetTime_GetSyntax(TArgSyntax &syntax) {
	syntax.AddFlag(wxString("r"), wxString("reset"), TArgType::kBool, false);
}

bool CmdGetTime::Do() {
	const TArgument *argument = nullptr;

	if (_parser.GetFlagArgument(wxString("reset"), &argument))
		_reset = argument->GetBool();
	else
		_reset = false;

	return Redo();
}

bool CmdGetTime::Redo() {
	static TTimer timer;
	long time = timer.GetTime();

	if (_reset)
		timer.SetTime();

	Result->Set(static_cast<int>(time));
	Result->ToLua();
	return true;
}

static int lua_CmdGetObject(lua_State *state) {
	return RunCommand<CmdGetObject>(state, "getObject");
}

static int lua_CmdGetTime(lua_State *state) {
	return RunCommand<CmdGetTime>(state, "getTime");
}

void Register_CmdGetObject() {
	RegisterCommandFunction("getObject", lua_CmdGetObject, CmdGetObject_GetSyntax);
}

void Register_CmdGetTime() {
	RegisterCommandFunction("getTime", lua_CmdGetTime, CmdGetTime_GetSyntax);
}

void InitCommonCommands() {
	Register_CmdGetObject();
	Register_CmdGetTime();
}

} // End of namespace Visionnaire

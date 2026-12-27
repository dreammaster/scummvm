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

#ifndef VISIONNAIRE_VSCOMMON_SCRIPTING_VIS_LUA_H
#define VISIONNAIRE_VSCOMMON_SCRIPTING_VIS_LUA_H

// The game's Lua.

#include <string>
#include <vector>

#include "visionnaire/stubs/wx_stub.h"
// (ScummVM keeps the engines from using the C library's functions; this code uses the C++ library)
#ifndef FORBIDDEN_SYMBOL_ALLOW_ALL
	#define FORBIDDEN_SYMBOL_ALLOW_ALL
#endif
#include "visionnaire/vscommon/scripting/lua_api.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/vscommon/scripting/argument.h"

namespace Visionnaire {

class TVisionaireGame;

/** The Lua state of the game. */
extern lua_State *L;
/** The game whose data the scripts work on. */
extern TVisionaireGame *luaGame;

/** Makes the Lua state for `game`; `appDir` and `resourcesDir` (when they are not empty) are the
 *  scripts' `localAppDir` and `localResourcesDir`. */
void InitLua(TVisionaireGame *game, const wxString &appDir, const wxString &resourcesDir, const wxString &unused);
/** The exports of the game's objects to Lua (also done again when the game is replaced). */
void ExportEmptyObject();
void ExportGameObject();
void ExportDividingPoint();
void ExportDirs(const wxString &appDir, const wxString &resourcesDir, const wxString &unused);
void StoreNamesOfInternalGlobalVars();
/** The script function `print`. */
int LuaPrint(lua_State *state);
/** Whether `name` is a global variable that InitLua() made (the others are the scripts' own: only
 *  those are saved with the game). */
bool IsInternalGlobalVar(const wxString &name);

/** Closes the Lua state (lua.cpp). */
void CloseLua();
/** Runs a Lua file; what goes wrong is logged. */
void LuaDoFile(const wxFileName &file);
void LuaDoFile(const char *path);
/** Runs the function that the registry holds under `ref` (see LuaDoString()). */
void LuaDoRef(int ref);

/** Runs a piece of Lua. `chunkName` is how errors name it. What the code returns stays on the stack (except for a
 *  chunk with a name in the player's mode). */
void LuaDoString(const std::string &code);
void LuaDoString(const std::string &code, const std::string &chunkName);

/** (Night of the Rabbit) Runs a piece of text like LuaDoString() and keeps what it returns (one value) on the stack: the caller
 *  finds it with lua_gettop() above where it was; an error is logged and leaves nothing. */
void LuaDoStringWithReturn(const std::string &code, const std::string &chunkName);
/** Calls the function `name` of the scripts with `arguments`; its return values go to `results`
 *  (they have their types already). False if the call fails or a result is not of its type. */
bool LuaExecuteFunction(const std::string &name, std::vector<TArgument *> &arguments,
                        std::vector<TArgument *> &results);

/** The same for a function in the Lua registry (a reference from luaL_ref); `name` is for the messages. */
bool LuaExecuteFunction(int reference, const std::string &name, std::vector<TArgument *> &arguments,
                        std::vector<TArgument *> &results);
/** Calls the function `handler` of the scripts with a data object. */
bool LuaExecuteEventHandler(const std::string &handler, const TVisObjRef &object);

/** Adds the time since the last call to the profile of the Lua function that ran. */
void profileClean();

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_SCRIPTING_VIS_LUA_H

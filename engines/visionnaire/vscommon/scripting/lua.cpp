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

// The odds and ends of the Lua state - closing it, running a file or a reference of the registry, the conversion
// of a data object and of a list of them from and to Lua - and, in lua_globals.cpp, the constants the scripts
// get.
#include "visionnaire/vscommon/scripting/lua.h"

#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vscommon/scripting/lua_api.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/vscommon/scripting/lua_conversion.h"
#include "visionnaire/vscommon/scripting/vis_lua_objects.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

static const char *s_currentCaller = nullptr;

static wxString utf(const char *text) {
	wxString result;

	toUTF(&result, text ? text : "");
	return result;
}

// The name of the Lua function that runs, for the profiler.
void LuaDebugName(const char *name) {
	s_currentCaller = name;
}

void CloseLua() {
	if (L) {
		lua_close(L);
		L = nullptr;
	}

	L = nullptr;
	ClearLuaObjectCaches();
}

TVisionaire *GetLuaGame() {
	return luaGame;
}

// The results of a file that ran well are left on the stack.
void LuaDoFile(const wxFileName &file) {
	std::string path(file.GetFullPath().mb_str());
	bool failed = true;

	if (luaL_loadfile(L, path.c_str()) == 0)
		failed = lua_pcall(L, 0, LUA_MULTRET, 0) != 0;

	if (!failed)
		return;

	const char *message = lua_tolstring(L, -1, nullptr);

	if (wxLog::loglevel >= 0)
		wxLog::logexpanded(L"Failed to load and run file '%s' in Lua: %s", file.GetFullPath().wc_str(),
		                   utf(message).wc_str());

	lua_settop(L, -2);
}

void LuaDoFile(const char *path) {
	if (luaL_loadfile(L, path) == 0 && lua_pcall(L, 0, LUA_MULTRET, 0) == 0)
		return;

	const char *message = lua_tolstring(L, -1, nullptr);

	if (wxLog::loglevel >= 0)
		wxLog::logexpanded(L"Failed to load and run file '%s' in Lua: %s", utf(path).wc_str(), utf(message).wc_str());

	lua_settop(L, -2);
}

// Runs the function that the registry holds under `ref` (the delayed calls of the game), under the error handler
// in the player.
void LuaDoRef(int ref) {
	if (TVisionaire::IsVisPlayerMode)
		lua_getglobal(L, "debugfunc");

	int top = lua_gettop(L);

	debugger.BeginArea(ProfileArea::kValue2, std::string(), -1);
	lua_rawgeti(L, LUA_REGISTRYINDEX, ref);

	if (lua_pcall(L, 0, LUA_MULTRET, TVisionaire::IsVisPlayerMode ? lua_gettop(L) - 1 : 0) != 0) {
		const char *message = lua_tolstring(L, -1, nullptr);

		if (wxLog::loglevel >= 0)
			wxLog::logexpanded(L"Failed to run reference in Lua: %s", utf(message).wc_str());

		lua_settop(L, -2);
	}

	if (TVisionaire::IsVisPlayerMode)
		lua_remove(L, top);

	profileClean();
	debugger.EndArea(ProfileArea::kValue2, -1);
}

void LuaSetCurrentAction(const TVisObjRef &action) {
	ConvertToLua(action);
	lua_setglobal(L, "currentAction");
}

void LuaSetNumber(const std::string &name, double value) {
	lua_pushnumber(L, value);
	lua_setglobal(L, name.c_str());
}

bool ConvertFromLua(TVisObjRef &object, int index) {
	return GetObjectFromLua(object, index);
}

void ConvertToLua(const TVisObjRef &object) {
	CreateVisionaireObject(L, object);
}

// The objects are in the table from 1 up to the first nil; an object is a data object, or a string that names
// one (or gives its id).
bool ConvertFromLua(TVList &objects, int index) {
	for (int i = 1;; i++) {
		lua_pushinteger(L, i);
		lua_gettable(L, index);

		int type = lua_type(L, -1);

		if (type == LUA_TNIL) {
			lua_settop(L, -2);
			return true;
		}

		TVisObjRef object;

		if (type == LUA_TUSERDATA) {
			if (!GetObjectFromLua(object, -1)) {
				lua_settop(L, -2);
				return false;
			}
		} else if (type == LUA_TSTRING) {
			if (!FindObjectByNameOrId(utf(lua_tolstring(L, -1, nullptr)), object, true)) {
				lua_settop(L, -2);
				return false;
			}
		} else {
			lua_settop(L, -2);
			return false;
		}

		objects.push_back(object);
		lua_settop(L, -2);
	}
}

// A table of the objects, numbered from 1, that has the metatable of the tables of the game (which is what finds
// an object of it by its name).
void ConvertToLua(const TVList &objects) {
	lua_createtable(L, static_cast<int>(objects.size()), 0);
	lua_getfield(L, LUA_REGISTRYINDEX, "Visionaire.TVisionaireTable");
	lua_setmetatable(L, -2);

	int number = 1;

	for (TVisionaireObject *object : objects) {
		lua_pushinteger(L, number++);
		CreateVisionaireObject(L, object);
		lua_settable(L, -3);
	}
}

} // End of namespace Visionnaire

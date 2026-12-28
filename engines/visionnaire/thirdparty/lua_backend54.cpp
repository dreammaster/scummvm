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

// The Lua 5.4 backend of vscommon/scripting/lua_api.h.
#define FORBIDDEN_SYMBOL_ALLOW_ALL

#include "common/scummsys.h"
#include "common/textconsole.h"

#include "visionnaire/vscommon/scripting/lua_api.h"

// The headers of the library have their own macros of these names.
#undef LUA_REGISTRYINDEX
#undef LUA_GLOBALSINDEX

namespace Visionnaire {
namespace Lua54 {

// (declared before the headers: their `typedef struct lua_State lua_State` would else take the one of lua_api.h)
struct lua_State;
struct lua_Debug;
struct luaL_Buffer;

#include "visionnaire/thirdparty/lua54/lua.h"
#include "visionnaire/thirdparty/lua54/lauxlib.h"
#include "visionnaire/thirdparty/lua54/lualib.h"

static int panic(lua_State *state) {
	error("Unprotected Lua error: %s", lua_tostring(state, -1));
	return 0;
}

static lua_State *newState() {
	lua_State *state = luaL_newstate();

	if (state)
		lua_atpanic(state, panic);

	return state;
}

} // End of namespace Lua54
} // End of namespace Visionnaire

#define LUA_LIBRARY Lua54
#define BACKEND_GLOBALSINDEX 0
#define BACKEND_RAWLEN lua_rawlen(S(s), index)
#define BACKEND_PUSHGLOBALTABLE lua_pushglobaltable(S(s))
#define BACKEND_SETFENV (static_cast<void>(s), static_cast<void>(index), 0)
#define BACKEND_DUMP lua_dump(S(s), W(writer), userData, strip)
#define BACKEND_SETFUNCS luaL_setfuncs(S(s), R(functions), upvalues)
#define BACKEND_REGISTER (static_cast<void>(s), static_cast<void>(name), static_cast<void>(functions))
#define BACKEND_FINDTABLE (static_cast<void>(s), static_cast<void>(index), static_cast<void>(name), static_cast<void>(size), nullptr)
#define BACKEND_REQUIREF luaL_requiref(S(s), name, F(open), global)

#include "visionnaire/thirdparty/lua_backend.inc"

namespace Visionnaire {

LuaBackend &lua54Backend() {
	static Backend backend;

	return backend;
}

} // End of namespace Visionnaire

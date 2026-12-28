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

// The Lua 5.1 backend of vscommon/scripting/lua_api.h.
#define FORBIDDEN_SYMBOL_ALLOW_ALL

#include "common/scummsys.h"
#include "common/textconsole.h"

#include "visionnaire/vscommon/scripting/lua_api.h"

// The headers of the library have their own macros of these names.
#undef LUA_REGISTRYINDEX
#undef LUA_GLOBALSINDEX

namespace Visionnaire {
namespace Lua51 {

// (declared before the headers: their `typedef struct lua_State lua_State` would else take the one of lua_api.h)
struct lua_State;
struct lua_Debug;
struct luaL_Buffer;

#include "visionnaire/thirdparty/lua51/lua.h"
#include "visionnaire/thirdparty/lua51/lauxlib.h"
#include "visionnaire/thirdparty/lua51/lualib.h"

// Everything newer than The Whispered World came with LuaJIT
static lua_State *newState() {
	lua_State *state = luaL_newstate();

	if (state)
		lua_setjit(state, g_engineVersion != EngineVersion::k2009);

	return state;
}

} // End of namespace Lua51
} // End of namespace Visionnaire

#define LUA_LIBRARY Lua51
#define BACKEND_GLOBALSINDEX LUA_GLOBALSINDEX
#define BACKEND_RAWLEN lua_objlen(S(s), index)
#define BACKEND_PUSHGLOBALTABLE lua_pushvalue(S(s), LUA_GLOBALSINDEX)
#define BACKEND_SETFENV lua_setfenv(S(s), index)
#define BACKEND_DUMP lua_dump(S(s), W(writer), userData, strip)
#define BACKEND_SETFUNCS luaL_openlib(S(s), nullptr, R(functions), upvalues)
#define BACKEND_REGISTER luaL_register(S(s), name, R(functions))
#define BACKEND_FINDTABLE luaL_findtable(S(s), index, name, size)
#define BACKEND_REQUIREF (static_cast<void>(s), static_cast<void>(name), static_cast<void>(open), static_cast<void>(global))

#include "visionnaire/thirdparty/lua_backend.inc"

namespace Visionnaire {

LuaBackend &lua51Backend() {
	static Backend backend;

	return backend;
}

} // End of namespace Visionnaire

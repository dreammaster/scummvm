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

#ifndef VISIONNAIRE_VSCOMMON_SCRIPTING_LUA_API_H
#define VISIONNAIRE_VSCOMMON_SCRIPTING_LUA_API_H

/**
 * The part of the Lua C API that the engine uses, for both of the Lua versions of the games: ScummVM's Lua 5.1
 * (up to the engine of 5.0.1) and Lua 5.4 (from 5.0.3 on).
 */

#include <cstddef>
#include <cstdarg>
#include <cstdio>
#include <string>

#include "visionnaire/vsplayer/main/app_globals.h"

#define LUA_REGISTRYINDEX (::Visionnaire::luaBackend().registryIndex())
#define LUA_GLOBALSINDEX (::Visionnaire::luaBackend().globalsIndex())   // only Lua 5.1 has it

namespace Visionnaire {

struct lua_State;

typedef double lua_Number;
typedef long long lua_Integer;
typedef int (*lua_CFunction)(lua_State *state);
typedef int (*lua_Writer)(lua_State *state, const void *data, size_t size, void *userData);

struct luaL_Reg {
	const char *name;
	lua_CFunction func;
};

/** The fields of lua_Debug that are used; `activation` keeps the structure of the library. */
struct lua_Debug {
	const char *name;
	const char *namewhat;
	const char *what;
	const char *source;
	int currentline;
	int linedefined;
	char short_src[60];
	alignas(16) unsigned char activation[256];
};

/** A string buffer (only what the engine uses of luaL_Buffer: to collect the bytes of lua_dump). */
struct luaL_Buffer {
	lua_State *state;
	std::string data;
};

constexpr int LUA_MULTRET = -1;
constexpr int LUA_ERRFILE = 6;
constexpr int LUA_TNONE = -1;
constexpr int LUA_TNIL = 0;
constexpr int LUA_TBOOLEAN = 1;
constexpr int LUA_TLIGHTUSERDATA = 2;
constexpr int LUA_TNUMBER = 3;
constexpr int LUA_TSTRING = 4;
constexpr int LUA_TTABLE = 5;
constexpr int LUA_TFUNCTION = 6;
constexpr int LUA_TUSERDATA = 7;
constexpr int LUA_TTHREAD = 8;

class LuaBackend {
public:
	virtual ~LuaBackend() {}

#define LUA_BACKEND_FUNCTION(result, name, parameters, call) virtual result name parameters = 0;
#include "visionnaire/vscommon/scripting/lua_functions.inc"
#undef LUA_BACKEND_FUNCTION

	virtual int registryIndex() const = 0;
	virtual int globalsIndex() const = 0;
	virtual int upvalueIndex(int index) const = 0;
	virtual int getstack(lua_State *state, int level, lua_Debug *debug) = 0;
	virtual int getinfo(lua_State *state, const char *what, lua_Debug *debug) = 0;
};

LuaBackend &lua51Backend();
LuaBackend &lua54Backend();

/** Is the Lua of the running game 5.4? */
inline bool isLua54() {
	return g_engineVersion >= EngineVersion::k503;
}

inline LuaBackend &luaBackend() {
	return isLua54() ? lua54Backend() : lua51Backend();
}

// lua.h
inline int lua_gettop(lua_State *s) { return luaBackend().gettop(s); }
inline void lua_settop(lua_State *s, int index) { luaBackend().settop(s, index); }
inline void lua_pop(lua_State *s, int count) { lua_settop(s, -count - 1); }
inline void lua_pushvalue(lua_State *s, int index) { luaBackend().pushvalue(s, index); }
inline void lua_remove(lua_State *s, int index) { luaBackend().remove(s, index); }
inline void lua_insert(lua_State *s, int index) { luaBackend().insert(s, index); }
inline void lua_replace(lua_State *s, int index) { luaBackend().replace(s, index); }
inline int lua_upvalueindex(int index) { return luaBackend().upvalueIndex(index); }

inline int lua_type(lua_State *s, int index) { return luaBackend().type(s, index); }
inline const char *lua_typename(lua_State *s, int type) { return luaBackend().typeName(s, type); }
inline int lua_isnumber(lua_State *s, int index) { return luaBackend().isnumber(s, index); }
inline int lua_isstring(lua_State *s, int index) { return luaBackend().isstring(s, index); }
inline int lua_iscfunction(lua_State *s, int index) { return luaBackend().iscfunction(s, index); }
inline bool lua_isnil(lua_State *s, int index) { return lua_type(s, index) == LUA_TNIL; }
inline bool lua_istable(lua_State *s, int index) { return lua_type(s, index) == LUA_TTABLE; }
inline bool lua_isfunction(lua_State *s, int index) { return lua_type(s, index) == LUA_TFUNCTION; }
inline bool lua_isboolean(lua_State *s, int index) { return lua_type(s, index) == LUA_TBOOLEAN; }
inline bool lua_isnone(lua_State *s, int index) { return lua_type(s, index) == LUA_TNONE; }
inline bool lua_isnoneornil(lua_State *s, int index) { return lua_type(s, index) <= 0; }
inline int lua_rawequal(lua_State *s, int first, int second) { return luaBackend().rawequal(s, first, second); }

inline lua_Number lua_tonumber(lua_State *s, int index) { return luaBackend().tonumber(s, index); }
inline lua_Integer lua_tointeger(lua_State *s, int index) { return luaBackend().tointeger(s, index); }
inline int lua_toboolean(lua_State *s, int index) { return luaBackend().toboolean(s, index); }
inline const char *lua_tolstring(lua_State *s, int index, size_t *length) { return luaBackend().tolstring(s, index, length); }
inline const char *lua_tostring(lua_State *s, int index) { return lua_tolstring(s, index, nullptr); }
inline size_t lua_rawlen(lua_State *s, int index) { return luaBackend().rawlen(s, index); }
inline size_t lua_objlen(lua_State *s, int index) { return lua_rawlen(s, index); }
inline void *lua_touserdata(lua_State *s, int index) { return luaBackend().touserdata(s, index); }
inline lua_State *lua_tothread(lua_State *s, int index) { return luaBackend().tothread(s, index); }
inline const void *lua_topointer(lua_State *s, int index) { return luaBackend().topointer(s, index); }

inline void lua_pushnil(lua_State *s) { luaBackend().pushnil(s); }
inline void lua_pushnumber(lua_State *s, lua_Number value) { luaBackend().pushnumber(s, value); }
inline void lua_pushinteger(lua_State *s, lua_Integer value) { luaBackend().pushinteger(s, value); }
inline void lua_pushboolean(lua_State *s, int value) { luaBackend().pushboolean(s, value); }
inline void lua_pushstring(lua_State *s, const char *text) { luaBackend().pushstring(s, text); }
inline void lua_pushlstring(lua_State *s, const char *text, size_t length) { luaBackend().pushlstring(s, text, length); }
inline void lua_pushliteral(lua_State *s, const char *text) { lua_pushstring(s, text); }
inline void lua_pushcclosure(lua_State *s, lua_CFunction function, int upvalues) { luaBackend().pushcclosure(s, function, upvalues); }
inline void lua_pushcfunction(lua_State *s, lua_CFunction function) { lua_pushcclosure(s, function, 0); }
const char *lua_pushfstring(lua_State *s, const char *format, ...);

inline void lua_gettable(lua_State *s, int index) { luaBackend().gettable(s, index); }
inline void lua_getfield(lua_State *s, int index, const char *key) { luaBackend().getfield(s, index, key); }
inline void lua_getglobal(lua_State *s, const char *name) { luaBackend().getglobal(s, name); }
inline void lua_rawget(lua_State *s, int index) { luaBackend().rawget(s, index); }
inline void lua_rawgeti(lua_State *s, int index, int n) { luaBackend().rawgeti(s, index, n); }
inline void lua_createtable(lua_State *s, int arraySize, int recordSize) { luaBackend().createtable(s, arraySize, recordSize); }
inline void lua_newtable(lua_State *s) { lua_createtable(s, 0, 0); }
inline void *lua_newuserdata(lua_State *s, size_t size) { return luaBackend().newuserdata(s, size); }
inline int lua_getmetatable(lua_State *s, int index) { return luaBackend().getmetatable(s, index); }
inline void lua_pushglobaltable(lua_State *s) { luaBackend().pushglobaltable(s); }

inline void lua_settable(lua_State *s, int index) { luaBackend().settable(s, index); }
inline void lua_setfield(lua_State *s, int index, const char *key) { luaBackend().setfield(s, index, key); }
inline void lua_setglobal(lua_State *s, const char *name) { luaBackend().setglobal(s, name); }
inline void lua_rawset(lua_State *s, int index) { luaBackend().rawset(s, index); }
inline void lua_rawseti(lua_State *s, int index, int n) { luaBackend().rawseti(s, index, n); }
inline int lua_setmetatable(lua_State *s, int index) { return luaBackend().setmetatable(s, index); }
inline int lua_setfenv(lua_State *s, int index) { return luaBackend().setfenv(s, index); }   // only Lua 5.1 has it

inline void lua_call(lua_State *s, int arguments, int results) { luaBackend().call(s, arguments, results); }
inline int lua_pcall(lua_State *s, int arguments, int results, int errorFunction) {
	return luaBackend().pcall(s, arguments, results, errorFunction);
}
inline int lua_dump(lua_State *s, lua_Writer writer, void *userData, int strip = 0) {
	return luaBackend().dump(s, writer, userData, strip);
}
inline int lua_error(lua_State *s) { return luaBackend().error(s); }
inline int lua_next(lua_State *s, int index) { return luaBackend().next(s, index); }
inline void lua_concat(lua_State *s, int count) { luaBackend().concat(s, count); }
inline void lua_close(lua_State *s) { luaBackend().close(s); }
inline int lua_getstack(lua_State *s, int level, lua_Debug *debug) { return luaBackend().getstack(s, level, debug); }
inline int lua_getinfo(lua_State *s, const char *what, lua_Debug *debug) { return luaBackend().getinfo(s, what, debug); }

// lauxlib.h
inline void luaL_getmetatable(lua_State *s, const char *name) { lua_getfield(s, LUA_REGISTRYINDEX, name); }
inline void luaL_checkany(lua_State *s, int argument) { luaBackend().checkany(s, argument); }
inline int luaL_checkoption(lua_State *s, int argument, const char *fallback, const char *const options[]) {
	return luaBackend().checkoption(s, argument, fallback, options);
}
inline lua_State *luaL_newstate() { return luaBackend().newstate(); }
inline void luaL_openlibs(lua_State *s) { luaBackend().openlibs(s); }
int luaL_error(lua_State *s, const char *format, ...);
inline int luaL_argerror(lua_State *s, int argument, const char *message) { return luaBackend().argerror(s, argument, message); }
inline const char *luaL_checklstring(lua_State *s, int argument, size_t *length) {
	return luaBackend().checklstring(s, argument, length);
}
inline const char *luaL_checkstring(lua_State *s, int argument) { return luaL_checklstring(s, argument, nullptr); }
inline const char *luaL_optlstring(lua_State *s, int argument, const char *fallback, size_t *length) {
	return luaBackend().optlstring(s, argument, fallback, length);
}
inline const char *luaL_optstring(lua_State *s, int argument, const char *fallback) {
	return luaL_optlstring(s, argument, fallback, nullptr);
}
inline lua_Number luaL_checknumber(lua_State *s, int argument) { return luaBackend().checknumber(s, argument); }
inline lua_Number luaL_optnumber(lua_State *s, int argument, lua_Number fallback) {
	return luaBackend().optnumber(s, argument, fallback);
}
inline lua_Integer luaL_checkinteger(lua_State *s, int argument) { return luaBackend().checkinteger(s, argument); }
inline int luaL_checkint(lua_State *s, int argument) { return static_cast<int>(luaL_checkinteger(s, argument)); }
inline lua_Integer luaL_optinteger(lua_State *s, int argument, lua_Integer fallback) {
	return luaBackend().optinteger(s, argument, fallback);
}
inline void luaL_checktype(lua_State *s, int argument, int type) { luaBackend().checktype(s, argument, type); }
inline void *luaL_checkudata(lua_State *s, int argument, const char *name) { return luaBackend().checkudata(s, argument, name); }
inline int luaL_newmetatable(lua_State *s, const char *name) { return luaBackend().newmetatable(s, name); }
inline int luaL_loadbuffer(lua_State *s, const char *data, size_t size, const char *name) {
	return luaBackend().loadbuffer(s, data, size, name);
}
inline int luaL_loadstring(lua_State *s, const char *text) { return luaBackend().loadstring(s, text); }
inline int luaL_loadfile(lua_State *s, const char *fileName) { return luaBackend().loadfile(s, fileName); }
inline int luaL_dostring(lua_State *s, const char *text) {
	const int status = luaL_loadstring(s, text);

	return status != 0 ? status : lua_pcall(s, 0, LUA_MULTRET, 0);
}
inline int luaL_ref(lua_State *s, int table) { return luaBackend().ref(s, table); }
inline void luaL_unref(lua_State *s, int table, int reference) { luaBackend().unref(s, table, reference); }
inline void luaL_setfuncs(lua_State *s, const luaL_Reg *functions, int upvalues) { luaBackend().setfuncs(s, functions, upvalues); }
inline void luaL_newlib(lua_State *s, const luaL_Reg *functions) {
	lua_newtable(s);
	luaL_setfuncs(s, functions, 0);
}
inline void luaL_register(lua_State *s, const char *name, const luaL_Reg *functions) {   // only Lua 5.1 has it
	luaBackend().registerLibrary(s, name, functions);
}
inline const char *luaL_findtable(lua_State *s, int index, const char *name, int size) {   // only Lua 5.1 has it
	return luaBackend().findtable(s, index, name, size);
}
inline void luaL_requiref(lua_State *s, const char *name, lua_CFunction open, int global) {   // only Lua 5.4 has it
	luaBackend().requiref(s, name, open, global);
}

inline void luaL_buffinit(lua_State *s, luaL_Buffer *buffer) {
	buffer->state = s;
	buffer->data.clear();
}
inline void luaL_addlstring(luaL_Buffer *buffer, const char *data, size_t size) { buffer->data.append(data, size); }
inline void luaL_pushresult(luaL_Buffer *buffer) {
	lua_pushlstring(buffer->state, buffer->data.data(), buffer->data.size());
}

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_SCRIPTING_LUA_API_H

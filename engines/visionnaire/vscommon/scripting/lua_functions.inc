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

// The functions of the Lua API that are the same call in Lua 5.1 and 5.4: LUA_BACKEND_FUNCTION(result, method, parameters, call).
// lua_api.h declares the methods of LuaBackend with this list and thirdparty/lua_backend.inc defines them for each version: in `call`,
// S() is the state as the library knows it and F() and R() the function and the list of functions.

LUA_BACKEND_FUNCTION(int, gettop, (lua_State *s), lua_gettop(S(s)))
LUA_BACKEND_FUNCTION(void, settop, (lua_State *s, int index), lua_settop(S(s), index))
LUA_BACKEND_FUNCTION(void, pushvalue, (lua_State *s, int index), lua_pushvalue(S(s), index))
LUA_BACKEND_FUNCTION(void, remove, (lua_State *s, int index), lua_remove(S(s), index))
LUA_BACKEND_FUNCTION(void, insert, (lua_State *s, int index), lua_insert(S(s), index))
LUA_BACKEND_FUNCTION(void, replace, (lua_State *s, int index), lua_replace(S(s), index))
LUA_BACKEND_FUNCTION(int, type, (lua_State *s, int index), lua_type(S(s), index))
LUA_BACKEND_FUNCTION(const char *, typeName, (lua_State *s, int type), lua_typename(S(s), type))
LUA_BACKEND_FUNCTION(int, isNumber, (lua_State *s, int index), lua_isnumber(S(s), index))
LUA_BACKEND_FUNCTION(int, isstring, (lua_State *s, int index), lua_isstring(S(s), index))
LUA_BACKEND_FUNCTION(int, iscfunction, (lua_State *s, int index), lua_iscfunction(S(s), index))
LUA_BACKEND_FUNCTION(int, rawequal, (lua_State *s, int first, int second), lua_rawequal(S(s), first, second))
LUA_BACKEND_FUNCTION(lua_Number, tonumber, (lua_State *s, int index), lua_tonumber(S(s), index))
LUA_BACKEND_FUNCTION(lua_Integer, tointeger, (lua_State *s, int index), lua_tointeger(S(s), index))
LUA_BACKEND_FUNCTION(int, toboolean, (lua_State *s, int index), lua_toboolean(S(s), index))
LUA_BACKEND_FUNCTION(const char *, tolstring, (lua_State *s, int index, size_t *length), lua_tolstring(S(s), index, length))
LUA_BACKEND_FUNCTION(void *, touserdata, (lua_State *s, int index), lua_touserdata(S(s), index))
LUA_BACKEND_FUNCTION(lua_State *, tothread, (lua_State *s, int index), reinterpret_cast<lua_State *>(LUA_LIBRARY::lua_tothread(S(s), index)))
LUA_BACKEND_FUNCTION(const void *, topointer, (lua_State *s, int index), lua_topointer(S(s), index))
LUA_BACKEND_FUNCTION(void, pushnil, (lua_State *s), lua_pushnil(S(s)))
LUA_BACKEND_FUNCTION(void, pushnumber, (lua_State *s, lua_Number value), lua_pushnumber(S(s), value))
LUA_BACKEND_FUNCTION(void, pushinteger, (lua_State *s, lua_Integer value), lua_pushinteger(S(s), value))
LUA_BACKEND_FUNCTION(void, pushboolean, (lua_State *s, int value), lua_pushboolean(S(s), value))
LUA_BACKEND_FUNCTION(void, pushstring, (lua_State *s, const char *text), lua_pushstring(S(s), text))
LUA_BACKEND_FUNCTION(void, pushlstring, (lua_State *s, const char *text, size_t length), lua_pushlstring(S(s), text, length))
LUA_BACKEND_FUNCTION(void, pushcclosure, (lua_State *s, lua_CFunction function, int upvalues), lua_pushcclosure(S(s), F(function), upvalues))
LUA_BACKEND_FUNCTION(void, gettable, (lua_State *s, int index), lua_gettable(S(s), index))
LUA_BACKEND_FUNCTION(void, getfield, (lua_State *s, int index, const char *key), lua_getfield(S(s), index, key))
LUA_BACKEND_FUNCTION(void, getglobal, (lua_State *s, const char *name), lua_getglobal(S(s), name))
LUA_BACKEND_FUNCTION(void, rawget, (lua_State *s, int index), lua_rawget(S(s), index))
LUA_BACKEND_FUNCTION(void, rawgeti, (lua_State *s, int index, int n), lua_rawgeti(S(s), index, n))
LUA_BACKEND_FUNCTION(void, createtable, (lua_State *s, int arraySize, int recordSize), lua_createtable(S(s), arraySize, recordSize))
LUA_BACKEND_FUNCTION(void *, newuserdata, (lua_State *s, size_t size), lua_newuserdata(S(s), size))
LUA_BACKEND_FUNCTION(int, getmetatable, (lua_State *s, int index), lua_getmetatable(S(s), index))
LUA_BACKEND_FUNCTION(void, settable, (lua_State *s, int index), lua_settable(S(s), index))
LUA_BACKEND_FUNCTION(void, setfield, (lua_State *s, int index, const char *key), lua_setfield(S(s), index, key))
LUA_BACKEND_FUNCTION(void, setglobal, (lua_State *s, const char *name), lua_setglobal(S(s), name))
LUA_BACKEND_FUNCTION(void, rawset, (lua_State *s, int index), lua_rawset(S(s), index))
LUA_BACKEND_FUNCTION(void, rawseti, (lua_State *s, int index, int n), lua_rawseti(S(s), index, n))
LUA_BACKEND_FUNCTION(int, setmetatable, (lua_State *s, int index), lua_setmetatable(S(s), index))
LUA_BACKEND_FUNCTION(void, call, (lua_State *s, int arguments, int results), lua_call(S(s), arguments, results))
LUA_BACKEND_FUNCTION(int, pcall, (lua_State *s, int arguments, int results, int errorFunction), lua_pcall(S(s), arguments, results, errorFunction))
LUA_BACKEND_FUNCTION(int, error, (lua_State *s), lua_error(S(s)))
LUA_BACKEND_FUNCTION(int, raise, (lua_State *s, const char *message), luaL_error(S(s), "%s", message))
LUA_BACKEND_FUNCTION(int, next, (lua_State *s, int index), lua_next(S(s), index))
LUA_BACKEND_FUNCTION(void, concat, (lua_State *s, int count), lua_concat(S(s), count))
LUA_BACKEND_FUNCTION(void, close, (lua_State *s), lua_close(S(s)))

LUA_BACKEND_FUNCTION(lua_State *, newstate, (), reinterpret_cast<lua_State *>(LUA_LIBRARY::luaL_newstate()))
LUA_BACKEND_FUNCTION(void, openlibs, (lua_State *s), luaL_openlibs(S(s)))
LUA_BACKEND_FUNCTION(int, argerror, (lua_State *s, int argument, const char *message), luaL_argerror(S(s), argument, message))
LUA_BACKEND_FUNCTION(const char *, checklstring, (lua_State *s, int argument, size_t *length), luaL_checklstring(S(s), argument, length))
LUA_BACKEND_FUNCTION(const char *, optlstring, (lua_State *s, int argument, const char *fallback, size_t *length), luaL_optlstring(S(s), argument, fallback, length))
LUA_BACKEND_FUNCTION(lua_Number, checknumber, (lua_State *s, int argument), luaL_checknumber(S(s), argument))
LUA_BACKEND_FUNCTION(lua_Number, optnumber, (lua_State *s, int argument, lua_Number fallback), luaL_optnumber(S(s), argument, fallback))
LUA_BACKEND_FUNCTION(lua_Integer, checkinteger, (lua_State *s, int argument), luaL_checkinteger(S(s), argument))
LUA_BACKEND_FUNCTION(lua_Integer, optinteger, (lua_State *s, int argument, lua_Integer fallback), luaL_optinteger(S(s), argument, fallback))
LUA_BACKEND_FUNCTION(void, checkany, (lua_State *s, int argument), luaL_checkany(S(s), argument))
LUA_BACKEND_FUNCTION(int, checkoption, (lua_State *s, int argument, const char *fallback, const char *const options[]), luaL_checkoption(S(s), argument, fallback, options))
LUA_BACKEND_FUNCTION(void, checktype, (lua_State *s, int argument, int type), luaL_checktype(S(s), argument, type))
LUA_BACKEND_FUNCTION(void *, checkudata, (lua_State *s, int argument, const char *name), luaL_checkudata(S(s), argument, name))
LUA_BACKEND_FUNCTION(int, newmetatable, (lua_State *s, const char *name), luaL_newmetatable(S(s), name))
LUA_BACKEND_FUNCTION(int, loadbuffer, (lua_State *s, const char *data, size_t size, const char *name), luaL_loadbuffer(S(s), data, size, name))
LUA_BACKEND_FUNCTION(int, loadstring, (lua_State *s, const char *text), luaL_loadstring(S(s), text))
LUA_BACKEND_FUNCTION(int, loadfile, (lua_State *s, const char *fileName), luaL_loadfile(S(s), fileName))
LUA_BACKEND_FUNCTION(int, ref, (lua_State *s, int table), luaL_ref(S(s), table))
LUA_BACKEND_FUNCTION(void, unref, (lua_State *s, int table, int reference), luaL_unref(S(s), table, reference))

// those that only one of the versions has, or that differ
LUA_BACKEND_FUNCTION(size_t, rawlen, (lua_State *s, int index), BACKEND_RAWLEN)
LUA_BACKEND_FUNCTION(void, pushglobaltable, (lua_State *s), BACKEND_PUSHGLOBALTABLE)
LUA_BACKEND_FUNCTION(int, setfenv, (lua_State *s, int index), BACKEND_SETFENV)
LUA_BACKEND_FUNCTION(int, dump, (lua_State *s, lua_Writer writer, void *userData, int strip), BACKEND_DUMP)
LUA_BACKEND_FUNCTION(void, setfuncs, (lua_State *s, const luaL_Reg *functions, int upvalues), BACKEND_SETFUNCS)
LUA_BACKEND_FUNCTION(void, registerLibrary, (lua_State *s, const char *name, const luaL_Reg *functions), BACKEND_REGISTER)
LUA_BACKEND_FUNCTION(const char *, findtable, (lua_State *s, int index, const char *name, int size), BACKEND_FINDTABLE)
LUA_BACKEND_FUNCTION(void, requiref, (lua_State *s, const char *name, lua_CFunction open, int global), BACKEND_REQUIREF)

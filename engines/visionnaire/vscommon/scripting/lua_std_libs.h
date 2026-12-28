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

#ifndef VISIONNAIRE_VSCOMMON_SCRIPTING_LUA_STD_LIBS_H
#define VISIONNAIRE_VSCOMMON_SCRIPTING_LUA_STD_LIBS_H

// The libraries of the original that need the system, for both versions of Lua: `io`, `os`, `package` with `require`,
// LuaFileSystem (`lfs`), `socket` and `utf8`.

namespace Visionnaire {

struct lua_State;

/** Makes the libraries, after the ones of Lua itself. */
void OpenLuaStdLibs(lua_State *state);

/** Loads a Lua file without running it: the function, or the message of an error, is left on the stack. 0 if all is well. */
int LuaLoadFile(lua_State *state, const char *fileName);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_SCRIPTING_LUA_STD_LIBS_H

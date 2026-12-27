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

#include "visionnaire/vscommon/scripting/lua_api.h"

namespace Visionnaire {

/** Large enough for the messages of the engine (names of files, objects and fields). */
static const int kMessageSize = 2048;

const char *lua_pushfstring(lua_State *s, const char *format, ...) {
	char message[kMessageSize];
	va_list arguments;

	va_start(arguments, format);
	std::vsnprintf(message, sizeof(message), format, arguments);
	va_end(arguments);
	lua_pushstring(s, message);
	return lua_tostring(s, -1);
}

int luaL_error(lua_State *s, const char *format, ...) {
	// (a buffer on the stack: raising the error leaves the function without unwinding it in Lua 5.1)
	char message[kMessageSize];
	va_list arguments;

	va_start(arguments, format);
	std::vsnprintf(message, sizeof(message), format, arguments);
	va_end(arguments);
	return luaBackend().raise(s, message);
}

} // End of namespace Visionnaire

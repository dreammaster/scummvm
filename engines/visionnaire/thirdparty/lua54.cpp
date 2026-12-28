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

// Lua 5.4.0, the Lua of the games of the engine from 5.0.3 on, inside Visionnaire::Lua54 (see lua51.cpp). The sources are
// unchanged; the libraries that need the system are left out, and lua_std_libs.cpp has them.
#define FORBIDDEN_SYMBOL_ALLOW_ALL

#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "common/scummsys.h"

// Errors are raised with longjmp(), as there are no exceptions, and nothing is printed
#define LUA_USE_LONGJMP
#define lua_writestring(text, length) ((void)(text), (void)(length))
#define lua_writeline() ((void)0)
#define lua_writestringerror(format, text) ((void)(text))
// A fixed seed: the order of the keys of a table is the same in every run
#define luai_makeseed(state) 0x5EED

#ifdef _MSC_VER
// setjmp() in C++, shifts of small numbers, and variables that are only used once they are set
#pragma warning(push)
#pragma warning(disable: 4334 4611 4701)
#endif

namespace Visionnaire {
namespace Lua54 {

#include "visionnaire/thirdparty/lua54/lapi.c"
#include "visionnaire/thirdparty/lua54/lauxlib.c"
#include "visionnaire/thirdparty/lua54/lbaselib.c"
#include "visionnaire/thirdparty/lua54/lcode.c"
#include "visionnaire/thirdparty/lua54/lcorolib.c"
#include "visionnaire/thirdparty/lua54/lctype.c"
#include "visionnaire/thirdparty/lua54/ldblib.c"
#include "visionnaire/thirdparty/lua54/ldebug.c"
#include "visionnaire/thirdparty/lua54/ldo.c"
#include "visionnaire/thirdparty/lua54/ldump.c"
#include "visionnaire/thirdparty/lua54/lfunc.c"
#include "visionnaire/thirdparty/lua54/lgc.c"
#include "visionnaire/thirdparty/lua54/llex.c"
#include "visionnaire/thirdparty/lua54/lmathlib.c"
#include "visionnaire/thirdparty/lua54/lmem.c"
#include "visionnaire/thirdparty/lua54/lobject.c"
#include "visionnaire/thirdparty/lua54/lopcodes.c"
#include "visionnaire/thirdparty/lua54/lparser.c"
#include "visionnaire/thirdparty/lua54/lstate.c"
#include "visionnaire/thirdparty/lua54/lstring.c"
#include "visionnaire/thirdparty/lua54/lstrlib.c"
#include "visionnaire/thirdparty/lua54/ltable.c"
#include "visionnaire/thirdparty/lua54/ltablib.c"
#include "visionnaire/thirdparty/lua54/ltm.c"
#include "visionnaire/thirdparty/lua54/lundump.c"
#include "visionnaire/thirdparty/lua54/lutf8lib.c"
#include "visionnaire/thirdparty/lua54/lvm.c"
#include "visionnaire/thirdparty/lua54/lzio.c"

static const luaL_Reg kLibraries[] = {
	{LUA_GNAME, luaopen_base},
	{LUA_COLIBNAME, luaopen_coroutine},
	{LUA_TABLIBNAME, luaopen_table},
	{LUA_STRLIBNAME, luaopen_string},
	{LUA_MATHLIBNAME, luaopen_math},
	{LUA_UTF8LIBNAME, luaopen_utf8},
	{LUA_DBLIBNAME, luaopen_debug},
	{nullptr, nullptr}
};

void luaL_openlibs(lua_State *L) {
	for (const luaL_Reg *library = kLibraries; library->func; library++) {
		luaL_requiref(L, library->name, library->func, 1);
		lua_pop(L, 1);
	}

	// it reads from the console
	lua_getglobal(L, LUA_DBLIBNAME);
	lua_pushnil(L);
	lua_setfield(L, -2, "debug");
	lua_pop(L, 1);
}

} // End of namespace Lua54
} // End of namespace Visionnaire

#ifdef _MSC_VER
#pragma warning(pop)
#endif

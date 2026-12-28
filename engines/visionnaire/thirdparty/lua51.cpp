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

// Lua 5.1 with the additions of LuaJIT, the Lua of the games of the engine up to 5.0.1, inside Visionnaire::Lua51. It is
// built as one unit; the headers of ScummVM and of the system are included first, outside the namespace.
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
#include "common/textconsole.h"
#include "common/util.h"

#ifdef _MSC_VER
// setjmp() in C++, and shifts of small numbers
#pragma warning(push)
#pragma warning(disable: 4334 4611)
#endif

namespace Visionnaire {
namespace Lua51 {

#include "visionnaire/thirdparty/lua51/lapi.c"
#include "visionnaire/thirdparty/lua51/lauxlib.c"
#include "visionnaire/thirdparty/lua51/lbaselib.c"
#include "visionnaire/thirdparty/lua51/lcode.c"
#include "visionnaire/thirdparty/lua51/ldblib.c"
#include "visionnaire/thirdparty/lua51/ldebug.c"
#include "visionnaire/thirdparty/lua51/ldo.c"
#include "visionnaire/thirdparty/lua51/ldump.c"
#include "visionnaire/thirdparty/lua51/lfunc.c"
#include "visionnaire/thirdparty/lua51/lgc.c"
#include "visionnaire/thirdparty/lua51/ljit.c"
#include "visionnaire/thirdparty/lua51/llex.c"
#include "visionnaire/thirdparty/lua51/lmathlib.c"
#include "visionnaire/thirdparty/lua51/lmem.c"
#include "visionnaire/thirdparty/lua51/lobject.c"
#include "visionnaire/thirdparty/lua51/lopcodes.c"
#include "visionnaire/thirdparty/lua51/lparser.c"
#include "visionnaire/thirdparty/lua51/lstate.c"
#include "visionnaire/thirdparty/lua51/lstring.c"
#include "visionnaire/thirdparty/lua51/lstrlib.c"
#include "visionnaire/thirdparty/lua51/ltable.c"
#include "visionnaire/thirdparty/lua51/ltablib.c"
#include "visionnaire/thirdparty/lua51/ltm.c"
#include "visionnaire/thirdparty/lua51/lundump.c"
#include "visionnaire/thirdparty/lua51/lvm.c"
#include "visionnaire/thirdparty/lua51/lzio.c"

} // End of namespace Lua51
} // End of namespace Visionnaire

#ifdef _MSC_VER
#pragma warning(pop)
#endif

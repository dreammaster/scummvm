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

// Lua 5.4, the Lua of the games of the engine from 5.0.3 on, inside Visionnaire::Lua54.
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

#ifdef _WIN32
	#include <windows.h>
#else
	#include <dlfcn.h>
	#include <sys/types.h>
	#include <sys/wait.h>
	#include <unistd.h>
#endif

namespace Visionnaire {
namespace Lua54 {

#include <lapi.c>
#include <lauxlib.c>
#include <lbaselib.c>
#include <lcode.c>
#include <lcorolib.c>
#include <lctype.c>
#include <ldblib.c>
#include <ldebug.c>
#include <ldo.c>
#include <ldump.c>
#include <lfunc.c>
#include <lgc.c>
#include <linit.c>
#include <liolib.c>
#include <llex.c>
#include <lmathlib.c>
#include <lmem.c>
#include <loadlib.c>
#include <lobject.c>
#include <lopcodes.c>
#include <loslib.c>
#include <lparser.c>
#include <lstate.c>
#include <lstring.c>
#include <lstrlib.c>
#include <ltable.c>
#include <ltablib.c>
#include <ltm.c>
#include <lundump.c>
#include <lutf8lib.c>
#include <lvm.c>
#include <lzio.c>

} // End of namespace Lua54
} // End of namespace Visionnaire

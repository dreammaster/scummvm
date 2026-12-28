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

// The part of the script debugger that the scripts' error handler uses.
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vscommon/scripting/vis_lua.h"
#include "visionnaire/vscommon/scripting/vis_lua_objects.h"
#include "visionnaire/vsplayer/main/app_globals.h"

namespace Visionnaire {

// The error handler of the scripts (`debugerror(err)`): the message and then the traceback go to the log (at
// level 2). It gives nothing back, so the error that the call reports has no message.
int lua_debugerror(lua_State *state) {
	if (wxLog::loglevel > 1) {
		const char *message = lua_tolstring(state, -1, nullptr);
		wxString text;

		toUTF(&text, message ? message : "");
		wxLog::logexpanded("%s", text.mb_str().c_str());
	}

	lua_getglobal(state, "debug");
	lua_pushstring(state, "traceback");
	lua_gettable(state, -2);
	lua_remove(state, -2);
	lua_pcall(state, 0, 1, 0);

	if (wxLog::loglevel > 1) {
		const char *traceback = lua_tolstring(state, -1, nullptr);
		wxString text;

		toUTF(&text, traceback ? traceback : "");
		wxLog::logexpanded("%s", text.mb_str().c_str());
	}

	return 0;
}

void profileClean() {
}

} // End of namespace Visionnaire

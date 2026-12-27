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

#ifndef VISIONNAIRE_UTILS_DIAGNOSTICS_H
#define VISIONNAIRE_UTILS_DIAGNOSTICS_H

#include <string>

#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

void x_assert(bool condition, const char *expression, const char *file, int line);

class TDiagnostic {
public:
	static void BeginFixedRegion(wxString name);
	static void EndFixedRegion();
};

// A second, distinct network-facing profiler.
enum class ProfileArea {
	kValue1 = 1, // used once, bracketing sprite/picture creation
	kValue2 = 2, // the Lua scripts (vis_lua.cpp)
	kValue3 = 3, // drawing a frame (ShowFrame)
	kValue4 = 4, // used for every other observed section
};

class TCPDebuggerClient {
public:
	void BeginArea(ProfileArea area, const std::string &name, int frame);
	void EndArea(ProfileArea area, int frame);
	void NextFrame();
	void Activate(const char *address, int port);
};

extern TCPDebuggerClient debugger;

extern std::string debugger_addr;
extern int debugger_port;
extern bool profile;
extern bool profileAreas;

void collectProfileData();

} // End of namespace Visionnaire

#endif // VISIONNAIRE_UTILS_DIAGNOSTICS_H

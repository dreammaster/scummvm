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

#include "visionnaire/utils/diagnostics.h"

#include <cstdio>

namespace Visionnaire {

void x_assert(bool condition, const char *expression, const char *file, int line) {
	if (!condition) {
		std::fprintf(stderr, "assertion failed: %s (%s:%d)\n", expression, file, line);
	}
}

void TDiagnostic::BeginFixedRegion(wxString /*name*/) {
}

void TDiagnostic::EndFixedRegion() {
}

void TCPDebuggerClient::BeginArea(ProfileArea /*area*/, const std::string &/*name*/, int /*frame*/) {
}

void TCPDebuggerClient::NextFrame() {
}

void TCPDebuggerClient::EndArea(ProfileArea /*area*/, int /*frame*/) {
}

void TCPDebuggerClient::Activate(const char */*address*/, int /*port*/) {
}

void collectProfileData() {
}

TCPDebuggerClient debugger;
std::string debugger_addr;
int debugger_port = -1;
bool profile = false;
bool profileAreas = false;

} // End of namespace Visionnaire

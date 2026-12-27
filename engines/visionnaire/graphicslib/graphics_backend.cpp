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

#ifndef USE_REAL_SDL
#include "visionnaire/graphicslib/graphics_backend.h"

// Without it the player cannot start: this says so and Init() fails.

namespace Visionnaire {

bool CreateGraphicsBackend(const TGraphicsStartup &/*startup*/) {
	if (wxLog::loglevel >= 0)
		wxLog::logexpanded(L"There is no graphics backend (the OpenGL backend is not reconstructed yet).");

	return false;
}

} // End of namespace Visionnaire
#endif // USE_REAL_SDL

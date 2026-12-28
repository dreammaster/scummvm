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

#include "visionnaire/graphicslib/graphics_backend.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/graphicslib/software_graphics.h"
#include "visionnaire/visionnaire.h"

namespace Visionnaire {

// TODO: an OpenGL backend, with the shaders of the scripts (g_subSys)
bool CreateGraphicsBackend(const TGraphicsStartup &startup) {
	const wxSize &size = startup.gameResolution;

	if (size.width <= 0 || size.height <= 0) {
		warning("The game has no valid resolution (%d x %d)", size.width, size.height);
		return false;
	}

	g_engine->initScreen(size.width, size.height);
	delete graphics;
	graphics = new TSoftwareGraphics(size.width, size.height, startup.nearestNeighbor);
	return true;
}

} // End of namespace Visionnaire

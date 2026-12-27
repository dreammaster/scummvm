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

#ifndef VISIONNAIRE_GRAPHICSLIB_GRAPHICS_BACKEND_H
#define VISIONNAIRE_GRAPHICSLIB_GRAPHICS_BACKEND_H

// What Init() (app_functions.cpp) needs from the graphics backend. The original makes the OpenGL backend there:
// `g_subSys = new TGraphicsSubSystemGL` and `graphics = new TGraphicsOGL(...)`.

#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

/**
 * The arguments of the constructor of TGraphicsOGL, the values the game and the command line / config.ini ask
 * for.
 */
struct TGraphicsStartup {
	wxSize gameResolution;          ///< kGameWindowResolution (0x7E): the size of the game's own picture
	wxSize windowSize;              ///< the size of the window (`-r WxH`, else the game's size; full screen: the desktop)
	bool textureForWidescreen = true;   ///< `-utw` / UseTextureForWidescreen
	bool nearestNeighbor = false;       ///< kGameNearestNeighborInterpolation (0x2E9)
	bool fullscreen = true;
	bool resizeable = false;
	bool textureCompression = false;    ///< `-tc` / UseTextureCompression
	int picBufferSize = 0;              ///< kGamePicBufferSize (0x2DD)
	int preloadPicThreads = 0;          ///< kGamePreloadPicThreads (0x2DB)
	int preloadedPicBufferSize = 0;     ///< kGamePreloadedPicBufferSize (0x2DC)
};

/** Makes `g_subSys` and `graphics` for the settings; false when there is no backend (the cause is logged). */
bool CreateGraphicsBackend(const TGraphicsStartup &startup);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_GRAPHICS_BACKEND_H

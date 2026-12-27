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

#ifndef VISIONNAIRE_GRAPHICSLIB_SUB_SYS_H
#define VISIONNAIRE_GRAPHICSLIB_SUB_SYS_H

#include "common/str.h"
#include "visionnaire/graphicslib/shader.h"

namespace Visionnaire {

/** A texture of the backend (the particle container keeps one for all of its pictures; only its destructor is known). */
class TSubSysTexture {
public:
	virtual ~TSubSysTexture() {}
};

class TSubSys {
public:
	virtual ~TSubSys() {}

	virtual TShader *CreateShader() = 0;
	virtual void WindowResized(int width, int height, bool fullscreen) = 0;
	virtual Common::String GetGPUName() = 0;

	bool _isUpsideDown = false;
};

extern TSubSys *g_subSys;

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_SUB_SYS_H

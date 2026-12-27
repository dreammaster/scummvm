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

#ifndef VISIONNAIRE_STUBS_GLM_STUB_H
#define VISIONNAIRE_STUBS_GLM_STUB_H

// A stand-in for the one part of the glm vector maths library the way system
// uses (circleLineSegmentIntersection() takes glm::tvec2<float> arguments); the
// names are glm's own, as with wx_stub.h and sdl_stub.h.

namespace Visionnaire {

namespace glm {

template<typename T>
struct tvec2 {
	T x, y;
};

typedef tvec2<float> vec2;

} // End of namespace glm

} // End of namespace Visionnaire

#endif // VISIONNAIRE_STUBS_GLM_STUB_H

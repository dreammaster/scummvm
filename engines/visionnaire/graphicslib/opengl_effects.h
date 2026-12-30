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

#ifndef VISIONNAIRE_GRAPHICSLIB_OPENGL_EFFECTS_H
#define VISIONNAIRE_GRAPHICSLIB_OPENGL_EFFECTS_H

#include "common/str.h"

namespace Visionnaire {

// The original has shaders built in that games ask for by name. These are ScummVM's own, made to take the same
// values from the scripts.

extern const char *const kEffectVertexShader;
extern const char *const kCopyShader;

/** The fragment shader for a built-in name; null if there is none. */
const char *FindEffect(const Common::String &name);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_OPENGL_EFFECTS_H

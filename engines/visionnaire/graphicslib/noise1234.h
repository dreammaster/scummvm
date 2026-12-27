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

#ifndef VISIONNAIRE_GRAPHICSLIB_NOISE1234_H
#define VISIONNAIRE_GRAPHICSLIB_NOISE1234_H

// Noise functions for the scripts, after Stefan Gustavson's public domain Noise1234 and SimplexNoise1234.

namespace Visionnaire {

class Noise1234 {
public:
	static float noise(float x);
	static float noise(float x, float y);
	static float noise(float x, float y, float z);
	static float noise(float x, float y, float z, float w);
};

class SimplexNoise1234 {
public:
	static float noise(float x);
	static float noise(float x, float y);
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_NOISE1234_H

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

#ifndef VISIONNAIRE_PLAYER_H
#define VISIONNAIRE_PLAYER_H

// The player of the combined engine.

#include "common/str.h"

namespace Visionnaire {

/**
 * Runs the known game that is in the folder `path` (see detection.h).
 *
 * @param programName  the name the program was started with
 * @return the program's exit code
 */
int runGame(const Common::String &programName, const Common::String &path);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_PLAYER_H

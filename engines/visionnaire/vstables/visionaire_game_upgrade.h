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

#ifndef VISIONNAIRE_VSTABLES_VISIONAIRE_GAME_UPGRADE_H
#define VISIONNAIRE_VSTABLES_VISIONAIRE_GAME_UPGRADE_H

// The upgrade of the data of a project that was saved by an editor of an older version.

#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

/** The fixes of the versions 0x63-0xAC: all that are numbered `version` or more, oldest first. */
void applyVersionFixes(TVisionaireGame &game, int version);

/** The fixes of the versions 0xB3-0xB8 that come after the ones every version gets. */
void applyLateVersionFixes(TVisionaireGame &game, int version);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSTABLES_VISIONAIRE_GAME_UPGRADE_H

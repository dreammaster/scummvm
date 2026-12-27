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

#ifndef VISIONNAIRE_DATASTRUCT_VIS_ENUMS_H
#define VISIONNAIRE_DATASTRUCT_VIS_ENUMS_H

// Small enums shared by the type (TTypeData/TTypeGroup) and visionaire headers,
// which would otherwise include each other.

namespace Visionnaire {

enum class eVisionaireTable { kValue34 = 0x22 };

enum class TLoadingTypeEnum { kValue0 = 0, kValue1 = 1, kValue2 = 2 };

enum class eSaveGame { kValue0 = 0, kValue1 = 1, kValue2 = 2 };

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_VIS_ENUMS_H

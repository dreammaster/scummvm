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

#include "visionnaire/datastruct/type.h"
#include "visionnaire/vsplayer/main/app_globals.h"

#include "visionnaire/utils/diagnostics.h"

namespace Visionnaire {

TTypeData::TTypeData(int description, eTypeData type, eVisionaireTable link, int versionIn, int versionOut)
	: _description(description), _link(static_cast<int>(link)), _type(type), _versionIn(versionIn),
	  _versionOut(versionOut) {
}

TTypeData::TTypeData(int description, eTypeData type, int versionIn, int versionOut)
	: _description(description), _link(-2), _type(type), _versionIn(versionIn), _versionOut(versionOut) {
}

// Engine 5.3 (_ZN9TTypeDataC2Ei9eTypeData9eSaveGameiiii16eVisionaireTable): the constructor has the link as its last argument
// (offset +4) and does not check the savegame range any more. The engines before it have no such argument: the field is not a link.
TTypeData::TTypeData(int description, eTypeData type, eSaveGame savegame, int versionIn, int versionOut,
                     int saveVersionIn, int saveVersionOut, eVisionaireTable link)
	: _description(description), _link(g_engineVersion >= EngineVersion::k53 ? static_cast<int>(link) : -2), _type(type),
	  _versionIn(versionIn), _versionOut(versionOut),
	  _saveVersionIn(saveVersionIn), _saveVersionOut(saveVersionOut), _saveGameType(savegame) {
}

} // End of namespace Visionnaire

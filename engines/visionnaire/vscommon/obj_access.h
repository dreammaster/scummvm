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

#ifndef VISIONNAIRE_VSCOMMON_OBJ_ACCESS_H
#define VISIONNAIRE_VSCOMMON_OBJ_ACCESS_H

// How the game's data objects are named and found.

#include <cstdint>
#include <string>

#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vscommon/scripting/id.h"

namespace Visionnaire {

class TTypeGroup;
class TVisionaireGame;
class TVisionaireObject;

/** Sets the game that the paths are looked up in (InitCommands() does it). */
void InitObjectAccess(TVisionaireGame *game);

/** The type group (the list of the fields) of a table of the game's data (-1 is the game itself), or
 *  null for a number that is no table. */
TTypeGroup *GetTypeGroup(int table);

/** "(table,id)". */
wxString IdStr(const TId &id);
wxString IdStr(const TVisionaireObject &object);
wxString IdStr(const TVisObjRef &object);
std::string IdStrStd(const TId &id);
/** The same for the 4 raw bytes of an id (TVisionaireObject::GetId()). */
std::string IdStrStd(const std::uint8_t *id);

/** Follows the rest of a path (what comes after the object that `object` is now: dot, field,
 *  maybe a bracketed name, and so on) and leaves the object it ends at in `object`. A message tells
 *  what was wrong with the path when this returns false (and what was not found only when `warn`). */
bool FindObjectByNameRelative(const wxString &path, TVisObjRef &object, bool warn);
/** A whole path, starting with the name of a table. */
bool FindObjectByName(const wxString &path, TVisObjRef &object, bool warn);
/** Either "(table,id)" or a path; the reference is cleared when the object is not found. */
bool FindObjectByNameOrId(const wxString &path, TVisObjRef &object, bool warn);

/** The id of a field from its Lua name (`VName`: the name without the V). */
int GetFieldId(const wxString &name);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_OBJ_ACCESS_H

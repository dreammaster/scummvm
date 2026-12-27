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

#ifndef VISIONNAIRE_VSCOMMON_SCRIPTING_VIS_LUA_OBJECTS_H
#define VISIONNAIRE_VSCOMMON_SCRIPTING_VIS_LUA_OBJECTS_H

// How the data objects are seen by the scripts: a userdata (LuaVisionaireObject) with a metatable whose
// functions read and write the fields (GetInt, SetValue, GetLink ...).

#include "visionnaire/vscommon/scripting/vis_lua.h"
#include "visionnaire/datastruct/vis_obj_ref.h"

namespace Visionnaire {

class TSprite;
class TVisionaireObject;
class TVisObjRef;

/** What the userdata of a data object holds (the object is referenced by the game's tables). */
struct LuaVisionaireObject {
	TVisionaireObject *object;
};

/** The data object of the userdata at `index` (it is an error when it is not one); the userdata is taken
 *  off the stack when `remove` says so. */
LuaVisionaireObject *CheckVisionaireObject(lua_State *state, int index, bool remove);
/** Pushes the userdata of a data object (the empty object when there is none): the same one each time. */
void CreateVisionaireObject(lua_State *state, TVisionaireObject *object);
void CreateVisionaireObject(lua_State *state, const TVisObjRef &object);
/** Sets `object` to the data object of the userdata at `index` (of the Lua state of the game). */
bool GetObjectFromLua(TVisObjRef &object, int index);
/** The boolean at `index`, or `defaultValue` when it is not one. */
int luaL_optboolean(lua_State *state, int index, int defaultValue);
/** Logs the values on the stack. */
void stackDump(lua_State *state);
/** Forgets the tables that were made for the link fields of the objects (the Lua state goes). */
void ClearLuaObjectCaches();
/** The tables of the game as globals (`Scenes` ...). */
int luaopen_ExportTables(lua_State *state);
/** The id of the field of the object that `name` says (-1 when there is none): see visionaire_object_lua.cpp. */
int getFieldFromString(LuaVisionaireObject *self, const char *name);
/** The command behind the object method `to` (player_commands.cpp). */
void CmdVisObjTo(lua_State *state);

int luaopen_VisionaireObject(lua_State *state);
/** Makes the sprite class of the scripts (lua_sprite.cpp) and the function createSprite(). */
int luaopen_Sprite(lua_State *state);
/** The sprite of the userdata at `index` (it is an error when it is not a sprite). */
TSprite **CheckSprite(lua_State *state, int index);
/** createSprite("path"): pushes a new sprite. */
int CreateSprite(lua_State *state);
/** Pushes a new sprite for the scripts that is a copy of `sprite`. */
void CreateTSprite(lua_State *state, const TSprite &sprite);
/** Makes the global `particleSystem` (particles.cpp). */
int luaopen_Particles(lua_State *state);
int lua_debugerror(lua_State *state);

/** Makes a global for the field with this id (named after the XML name of the field). */
void SetField(int field);
/** Makes the global of every field. */
void SetFields();
/** Makes a global for each table of the game's data. */
void SetTables();
/** Makes the globals for the enums of the scripts (lua_globals.cpp). */
void SetEnums();
/** Puts the commands the scripts call into the Lua state (command.h). */

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_SCRIPTING_VIS_LUA_OBJECTS_H

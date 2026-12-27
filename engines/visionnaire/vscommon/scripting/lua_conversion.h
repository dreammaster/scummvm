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

#ifndef VISIONNAIRE_VSCOMMON_SCRIPTING_LUA_CONVERSION_H
#define VISIONNAIRE_VSCOMMON_SCRIPTING_LUA_CONVERSION_H

// How the values of the game's data go to Lua and come back.

#include "common/std/vector.h"
#include "visionnaire/baselib/t_char_holder.h"
#include "visionnaire/baselib/t_text_language.h"
#include "visionnaire/datastruct/t_sprite.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

/** Pushes a data object (a userdata of the scripts; see vis_lua_objects.h); an empty one is nil. */
void ConvertToLua(const TVisObjRef &object);
/** Pushes a table of the objects (numbered from 1) that has the metatable of the tables of the game, so
 *  that an object of it can also be got by its name. */
void ConvertToLua(const TVList &objects);
void ConvertToLua(const wxPoint &point);
void ConvertToLua(const wxRect &rect);
void ConvertToLua(const TSprite &sprite);
void ConvertToLua(const TTextLanguage &text);
void ConvertToLua(const Std::vector<int> &values);
void ConvertToLua(const Std::vector<bool> &values);
void ConvertToLua(const Std::vector<float> &values);
void ConvertToLua(const Std::vector<wxPoint> &values);
void ConvertToLua(const Std::vector<TTextLanguage> &values);
void ConvertToLua(const Std::vector<wxRect> &values);
void ConvertToLua(const Std::vector<TCharHolder> &values);
void ConvertToLua(const Std::vector<TSprite> &values);

bool ConvertFromLua(TVisObjRef &object, int index);
/** The objects of a table, numbered from 1; each is an object or the name or id of one. */
bool ConvertFromLua(TVList &objects, int index);
bool ConvertFromLua(wxPoint &point, int index);
bool ConvertFromLua(wxRect &rect, int index);
bool ConvertFromLua(TSprite &sprite, int index);
bool ConvertFromLua(TTextLanguage &text, int index);
bool ConvertFromLua(Std::vector<wxPoint> &values, int index);
bool ConvertFromLua(Std::vector<wxRect> &values, int index);
bool ConvertFromLua(Std::vector<TSprite> &values, int index);
bool ConvertFromLua(Std::vector<int> &values, int index);
bool ConvertFromLua(Std::vector<bool> &values, int index);
bool ConvertFromLua(Std::vector<float> &values, int index);
bool ConvertFromLua(Std::vector<TCharHolder> &values, int index);
bool ConvertFromLua(Std::vector<TTextLanguage> &values, int index);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_SCRIPTING_LUA_CONVERSION_H

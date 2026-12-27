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

// The global variables of the Lua scripts in the savegames.
#include <cstring>

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/baselib/base64.h"
#include "visionnaire/vscommon/scripting/lua_api.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/vscommon/obj_access.h"
#include "visionnaire/vscommon/scripting/vis_lua_objects.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/vsplayer/scripting/scriptingutils.cpp";

/** The table of the ScriptVariable records. */
static const int kScriptVariableTable = 0x22;

/** Collects the bytes lua_dump gives. */
static int writer(lua_State *, const void *data, size_t size, void *buffer) {
	luaL_addlstring(static_cast<luaL_Buffer *>(buffer), static_cast<const char *>(data), size);
	return 0;
}

/**
 * WORKAROUND: Lua 5.4 has no LUA_GLOBALSINDEX: this stands for it in the two functions below, which push the
 * table of the globals while they work on it.
 */
static const int kGlobalsIndex = -1000000;
static int s_stackBase = 0;

// Saves the table at `index` of the stack as the children of `parent` (the global variables, with an empty
// parent, when it is the table of the globals).
static void traverseTable(int index, TVisObjRef &parent, TVisionaireGame &game) {
	const TVisObjRef none;
	const bool isGlobalTable = (index == kGlobalsIndex);

	if (isGlobalTable) {
		lua_pushglobaltable(L);
		index = lua_gettop(L);
		s_stackBase = 1;
	}

	lua_pushnil(L);

	while (lua_next(L, index) != 0) {
		int keyType = lua_type(L, -2);

		if (keyType != LUA_TNUMBER && keyType != LUA_TSTRING) {
			lua_settop(L, -2);
			continue;
		}

		wxString key;

		if (keyType == LUA_TSTRING)
			toUTF(&key, lua_tolstring(L, -2, nullptr));
		else
			key = CONVTOSTR(static_cast<long>(lua_tonumber(L, -2)));

		if (isGlobalTable && IsInternalGlobalVar(key)) {
			lua_settop(L, -2);
			continue;
		}

		int valueType = lua_type(L, -1);
		bool isNumberOrString = (valueType == LUA_TNUMBER || valueType == LUA_TSTRING);
		bool isBoolean = (valueType == LUA_TBOOLEAN);
		bool isFunction = (valueType == LUA_TFUNCTION);
		bool skip = false;

		if (!isNumberOrString && !isBoolean && valueType != LUA_TTABLE && !isFunction && valueType != LUA_TUSERDATA) {
			lua_settop(L, -2);
			continue;
		}

		if (isFunction) {
			if (isGlobalTable) {
				skip = true;
			} else {
				lua_pushstring(L, "_savefunctions_");
				lua_rawget(L, -4);
				skip = (lua_type(L, -1) == LUA_TNIL);
				lua_settop(L, -2);
			}
		} else if (valueType == LUA_TTABLE) {
			lua_pushstring(L, "_temporary_");
			lua_rawget(L, -2);
			skip = (lua_type(L, -1) != LUA_TNIL);
			lua_settop(L, -2);
		} else if (valueType == LUA_TUSERDATA) {
			// Only the data objects are saved. (The original takes one value too many off the stack for a userdata
			// that has no metatable at all; here such a value is just skipped.)
			skip = true;

			if (lua_getmetatable(L, -1)) {
				lua_getfield(L, LUA_REGISTRYINDEX, "Visionaire.TVisionaireObject");
				skip = !lua_rawequal(L, -1, -2);
				lua_settop(L, -2);
				lua_settop(L, -2);
			}
		}

		if (skip) {
			lua_settop(L, -2);
			continue;
		}

		TVisObjRef variable;

		if (parent.IsEmpty())
			variable = game.CreateActiveObject(kScriptVariableTable, none);
		else
			variable = game.CreateObject(kScriptVariableTable, parent, kScriptVariableItems);

		variable.SetName(TCharHolder(key));
		variable.SetValue(kScriptVariableKeyType, keyType, TSendEventEnum::kSendEvent);
		variable.SetValue(kScriptVariableValueType, valueType, TSendEventEnum::kSendEvent);
		variable.SetValue(kScriptVariableIsGlobalVar, isGlobalTable, TSendEventEnum::kSendEvent);

		if (isNumberOrString) {
			wxString value;

			toUTF(&value, lua_tolstring(L, -1, nullptr));
			variable.SetValue(kScriptVariableValue, value, TSendEventEnum::kSendEvent);
		} else if (isBoolean) {
			variable.SetValue(kScriptVariableValue, wxString(lua_toboolean(L, -1) ? L"true" : L"false"),
			                  TSendEventEnum::kSendEvent);
		} else if (valueType == LUA_TUSERDATA) {
			// (the metatable of the data objects was found by the check above)
			if (lua_getmetatable(L, -1)) {
				lua_getfield(L, LUA_REGISTRYINDEX, "Visionaire.TVisionaireObject");

				if (lua_rawequal(L, -1, -2)) {
					LuaVisionaireObject *object = static_cast<LuaVisionaireObject *>(lua_touserdata(L, -3));
					wxString value;

					toUTF(&value, IdStrStd(object->object->GetId()).c_str());
					variable.SetValue(kScriptVariableValue, value, TSendEventEnum::kSendEvent);
				}

				lua_settop(L, -3);
			}
		} else if (isFunction) {
			// WORKAROUND: ScummVM's lua_dump() is a fatal error, so functions are saved as an empty text and
			// cannot be restored.
			std::string text;

			if (isLua54()) {
				luaL_Buffer buffer;

				luaL_buffinit(L, &buffer);

				if (lua_dump(L, writer, &buffer, 0) != 0 && wxLog::loglevel >= 0)
					wxLog::logexpanded(L"unable to dump given function");

				luaL_pushresult(&buffer);

				size_t length = 0;
				const char *code = lua_tolstring(L, -1, &length);

				text = base64_encode(reinterpret_cast<const unsigned char *>(code), static_cast<unsigned int>(length));
				lua_settop(L, -2);
			}

			wxString value;

			toUTF(&value, text.c_str());
			variable.SetValue(kScriptVariableValue, value, TSendEventEnum::kSendEvent);
		} else {
			// A table: its elements are the children of the record, up to 10 levels down.
			int top = lua_gettop(L);

			if (top - s_stackBase <= 0x13) {
				traverseTable(top, variable, game);
			} else {
				// The name of the whole table, the one at the top.
				wxString name(variable.GetName());
				TVisObjRef ancestor = variable.GetParent();

				while (!ancestor.IsEmpty()) {
					name = wxString(ancestor.GetName());
					ancestor = ancestor.GetParent();
				}

				if (wxLog::loglevel > 0) {
					wxLog::logexpanded(L"The whole lua table '%s' was not saved because there are more than 10 nested "
					                   L"levels. Either fix possible cyclic reference or use '_temporary_' field to avoid "
					                   L"table being stored in savegames.", name.wc_str());
				}
			}
		}

		lua_settop(L, -2);
	}

	if (isGlobalTable) {
		lua_settop(L, index - 1);
		s_stackBase = 0;
	}
}

void SaveGlobalScriptVariables(TVisionaireGame &game) {
	lua_settop(L, 0);

	int stackSizeBefore = lua_gettop(L);
	TVisObjRef none;

	traverseTable(kGlobalsIndex, none, game);

	x_assert(stackSizeBefore == lua_gettop(L), "stackSizeBefore == stackSizeAfter", kSourceFile, 0xB3);
}

/** Puts the records of the list into the table at `index`. */
static void loadList(const TVList &list, int index, TVisionaireGame &game) {
	(void)game;

	for (TVisionaireObject *object : list) {
		int keyType = object->GetInt(kScriptVariableKeyType);
		int valueType = object->GetInt(kScriptVariableValueType);
		wxString value = object->GetStr(kScriptVariableValue);

		switch (valueType) {
		case LUA_TBOOLEAN:
			lua_pushboolean(L, value.ToStdWstring() == L"true");
			break;
		case LUA_TNUMBER: {
			double number = 0.0;

			if (!value.ToDouble(&number) && wxLog::loglevel >= 0) {
				wxLog::logexpanded(L"lua variable %s might not be parsed correctly %f", wxString(object->GetName().mb_str()).wc_str(),
				                   number);
			}

			lua_pushnumber(L, number);
			break;
		}
		case LUA_TSTRING:
			lua_pushstring(L, value.mb_str());
			break;
		case LUA_TTABLE: {
			lua_createtable(L, 0, 0);

			int table = lua_gettop(L);
			TVList items;

			object->GetLinks(kScriptVariableItems, TypeOrder::kValue0, items);
			loadList(items, table, game);
			break;
		}
		case LUA_TFUNCTION: {
			std::string code = base64_decode(std::string(value.mb_str()));

			luaL_loadbuffer(L, code.data(), code.size(), "");
			break;
		}
		case LUA_TUSERDATA: {
			TVisObjRef reference;

			FindObjectByNameOrId(value, reference, true);
			CreateVisionaireObject(L, reference);
			break;
		}
		default:
			// (nil and light userdata are never saved)
			continue;
		}

		// The key, after the value. (What the original does with any other kind is not defined, the record is skipped.)
		if (keyType == LUA_TNUMBER) {
			double number = 0.0;

			if (!object->GetName().ToDouble(&number)) {
				x_assert(false, "false", kSourceFile, 0xFA);
				lua_settop(L, -2);
				continue;
			}

			lua_pushnumber(L, number);
		} else if (keyType == LUA_TSTRING) {
			lua_pushstring(L, object->GetName().mb_str());
		} else {
			lua_settop(L, -2);
			continue;
		}

		if (index == kGlobalsIndex) {
			lua_pushglobaltable(L);
			lua_insert(L, -3);
			lua_settable(L, -3);
			lua_settop(L, -2);
		} else {
			lua_settable(L, index);
		}
	}
}

void LoadGlobalScriptVariables(TVisionaireGame &game) {
	int stackSizeBefore = lua_gettop(L);
	TVList all;
	TVList globals;

	game.GetList(kScriptVariableTable, all, false);

	for (TVisionaireObject *object : all) {
		if (object->GetBool(kScriptVariableIsGlobalVar))
			globals.push_back(TVisObjRef(*object));
	}

	if (!globals.empty())
		loadList(globals, kGlobalsIndex, game);

	x_assert(stackSizeBefore == lua_gettop(L), "stackSizeBefore == stackSizeAfter", kSourceFile, 0x11D);
}

} // End of namespace Visionnaire

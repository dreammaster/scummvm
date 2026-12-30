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

// How the scripts see the data of the game.
#include "common/hash-ptr.h"

#include "visionnaire/vscommon/scripting/vis_lua_objects.h"

#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/baselib/t_xml_names.h"
#include "visionnaire/vscommon/scripting/lua_api.h"
#include "visionnaire/datastruct/table.h"
#include "visionnaire/datastruct/type_grp.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vscommon/obj_access.h"
#include "visionnaire/vscommon/scripting/lua.h"
#include "visionnaire/vscommon/scripting/lua_conversion.h"
#include "visionnaire/vscommon/scripting/vis_lua.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/vscommon/scripting/visionaireobjectLua.cpp";
static const char *const kObjectMetatable = "Visionaire.TVisionaireObject";
static const char *const kTableMetatable = "Visionaire.TVisionaireTable";
static const char *const kObjectExpected = "'VisionaireObject' expected";

// ---------------------------------------------------------------------------------------------------------
// The caches (the original's hash maps LinksCache, RefStringIndexCache and lua_functions)

/** The key of an id in the caches. */
static unsigned long idKey(const TId &id) {
	return (static_cast<unsigned long>(id.getId()) & 0xFFFFFF) | (static_cast<unsigned long>(id.getTable()) << 24);
}

static TId idOf(const TVisionaireObject *object) {
	const uint8 *id = object->GetId();

	return TId(id[0] + (id[1] << 8) + (static_cast<signed char>(id[2]) << 16), id[3]);
}

/** For each object (by id), the registry entries of the tables that getLinks() made for its link fields
 *  (field, entry), so that the same table is given while the field does not change. */
static Std::unordered_map<unsigned long, Std::vector<Std::pair<int, int> > > *s_linksCache = nullptr;
/** For each of those tables (by its address) the position of the first object of each name, which finds
 *  an object by its name. */
static Std::unordered_map<const void *, Std::unordered_map<Common::String, int> > *s_refStringIndexCache = nullptr;
/** The functions of the methods, by name. */
static Std::unordered_map<Common::String, lua_CFunction> *s_luaFunctions = nullptr;

// The registry entry of the table for that field, or 0.
static int CheckLuaFieldsCache(const TId &id, int field) {
	auto found = s_linksCache->find(idKey(id));

	if (found == s_linksCache->end())
		return 0;

	for (const Std::pair<int, int> &entry : found->_value) {
		if (entry.first == field)
			return entry.second;
	}

	return 0;
}

static void AddLuaFieldsCache(const TId &id, int field, int reference) {
	(*s_linksCache)[idKey(id)].push_back(Std::make_pair(field, reference));
}

/** Gives up the table of a cached entry: the entry of the registry and the index of its names. (The
 *  original lets the entries of the registry be when it clears all of the cache of an object, and the
 *  index of the names when it clears all of the cache.) */
static void dropCachedTable(int reference) {
	lua_rawgeti(L, LUA_REGISTRYINDEX, reference);
	s_refStringIndexCache->erase(lua_topointer(L, -1));
	lua_settop(L, -2);
	luaL_unref(L, LUA_REGISTRYINDEX, reference);
}

// Forgets the tables that were made for a field of the object (or for all of its fields, when `field` is -1);
// with the id (-1,-1) of nothing, for all of the objects.
void UnrefLuaFieldsCache(const TId &id, int field) {
	if (!L) {
		s_linksCache->clear();
		s_refStringIndexCache->clear();
		return;
	}

	if (id.getId() == -1 && id.getTable() == 0xFF) {
		for (const auto &cached : *s_linksCache) {
			for (const Std::pair<int, int> &entry : cached._value)
				dropCachedTable(entry.second);
		}

		s_linksCache->clear();
		return;
	}

	auto found = s_linksCache->find(idKey(id));

	if (found == s_linksCache->end())
		return;

	Std::vector<Std::pair<int, int> > &entries = found->_value;

	if (field == -1) {
		for (const Std::pair<int, int> &entry : entries)
			dropCachedTable(entry.second);

		s_linksCache->erase(found);
		return;
	}

	for (size_t i = 0; i < entries.size(); i++) {
		if (entries[i].first == field) {
			dropCachedTable(entries[i].second);
			entries.erase(entries.begin() + i);
			return;
		}
	}
}

// The userdata of an object that goes away is let go, and the tables made for its fields are forgotten.
void LuaObjectUnref(const TId &id, int handle) {
	if (!L)
		return;

	luaL_unref(L, LUA_REGISTRYINDEX, handle);
	UnrefLuaFieldsCache(id, -1);
}

/** Forgets all that the caches know (the Lua state is gone). */
void ClearLuaObjectCaches() {
	s_linksCache->clear();
	s_refStringIndexCache->clear();
	s_luaFunctions->clear();
}

// ---------------------------------------------------------------------------------------------------------
// Making and checking the userdata

static wxString utf(const char *text) {
	wxString result;

	toUTF(&result, text ? text : "");
	return result;
}

// The data object of the userdata at `index`; it is an error when there is not one. The userdata is taken from
// the stack when `remove` says so.
LuaVisionaireObject *CheckVisionaireObject(lua_State *state, int index, bool remove) {
	LuaVisionaireObject *object = static_cast<LuaVisionaireObject *>(luaL_checkudata(state, index, kObjectMetatable));

	if (!object)
		luaL_argerror(state, index, kObjectExpected);

	if (remove)
		lua_remove(state, index);

	return object;
}

bool GetObjectFromLua(TVisObjRef &object, int index) {
	LuaVisionaireObject *userdata = static_cast<LuaVisionaireObject *>(luaL_checkudata(L, index, kObjectMetatable));

	if (!userdata)
		return false;

	object.Set(userdata->object);
	return true;
}

int luaL_optboolean(lua_State *state, int index, int defaultValue) {
	if (lua_type(state, index) == LUA_TBOOLEAN)
		return lua_toboolean(state, index);

	return defaultValue;
}

// Pushes the userdata of the object (an object that is not there is the empty object of the game); a new one is
// made, and kept in the registry, only the first time.
void CreateVisionaireObject(lua_State *state, TVisionaireObject *object) {
	if (!object) {
		TVisObjRef empty = GetLuaGame()->GetEmptyObject();

		object = empty.GetObjectPointer();

		if (!object) {
			LuaVisionaireObject *userdata = static_cast<LuaVisionaireObject *>(lua_newuserdata(state, sizeof(LuaVisionaireObject)));

			userdata->object = empty.GetReference();
			lua_getfield(state, LUA_REGISTRYINDEX, kObjectMetatable);
			lua_setmetatable(state, -2);
			return;
		}
	}

	if (object->GetLuaObject() != 0) {
		lua_rawgeti(state, LUA_REGISTRYINDEX, object->GetLuaObject());
		return;
	}

	LuaVisionaireObject *userdata = static_cast<LuaVisionaireObject *>(lua_newuserdata(state, sizeof(LuaVisionaireObject)));

	userdata->object = object->GetReference();
	lua_getfield(state, LUA_REGISTRYINDEX, kObjectMetatable);
	lua_setmetatable(state, -2);

	int reference = luaL_ref(state, LUA_REGISTRYINDEX);

	object->SetLuaObject(reference);
	lua_rawgeti(state, LUA_REGISTRYINDEX, reference);
}

void CreateVisionaireObject(lua_State *state, const TVisObjRef &object) {
	CreateVisionaireObject(state, object.GetObjectPointer());
}

// obj.new() makes a userdata without an object.
static int new_T(lua_State *state) {
	lua_remove(state, 1);

	LuaVisionaireObject *userdata = static_cast<LuaVisionaireObject *>(lua_newuserdata(state, sizeof(LuaVisionaireObject)));

	userdata->object = nullptr;
	lua_getfield(state, LUA_REGISTRYINDEX, kObjectMetatable);
	lua_setmetatable(state, -2);
	return 1;
}

// A table of the game made by a script is a plain table.
static int new_TT(lua_State *state) {
	lua_remove(state, 1);
	lua_createtable(state, 0, 0);
	lua_getfield(state, LUA_REGISTRYINDEX, kTableMetatable);
	lua_setmetatable(state, -2);
	return 1;
}

// ---------------------------------------------------------------------------------------------------------
// The methods that read a field

/** The start of most of the methods: the object is checked and taken off the stack, and the field (a
 *  number) is the first argument. Null when it is not a number (the method then gives nothing). */
static TVisionaireObject *objectAndField(lua_State *state, int &field) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, true);

	if (lua_type(state, 1) != LUA_TNUMBER)
		return nullptr;

	field = static_cast<int>(lua_tointeger(state, 1));
	return self->object;
}

static int GetBool(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	lua_pushboolean(state, object->GetBool(field));
	return 1;
}

static int GetStr(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	lua_pushstring(state, object->GetStrHolder(field).mb_str());
	return 1;
}

static int GetSprite(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	CreateTSprite(state, object->GetSprite(field));
	return 1;
}

static int GetRect(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	ConvertToLua(*object->GetRect(field));
	return 1;
}

static int GetTexts(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	Std::vector<TTextLanguage> *texts = nullptr;

	object->GetTexts(field, &texts);
	ConvertToLua(*texts);
	return 1;
}

// getTextStr(field [, language]) is the text of a text object (the field links to it) in the language, which is
// the standard language of the game when it is not given; "" when there is no such text.
static int GetTextStr(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	int language;

	if (lua_type(state, 2) == LUA_TNUMBER) {
		language = static_cast<int>(lua_tointeger(state, 2));
	} else {
		TVisObjRef standard = GetLuaGame()->GetGame().GetLink(kGameStandardLanguage);
		const uint8 *id = standard.GetId();

		language = id[0] + (id[1] << 8) + (static_cast<signed char>(id[2]) << 16);
	}

	Std::vector<TTextLanguage> *texts = nullptr;
	TVisionaireObject *linked = object->GetLink(field);

	if (linked)
		linked->GetTexts(kTextTextLanguages, &texts);

	if (texts) {
		for (TTextLanguage &text : *texts) {
			if (text.languageId == language) {
				lua_pushstring(state, text.text.mb_str());
				return 1;
			}
		}
	}

	lua_pushstring(state, "");
	return 1;
}

static int GetPoint(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	ConvertToLua(*object->GetPoint(field));
	return 1;
}

static int GetName(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, false);

	lua_pushstring(state, self->object->GetName().mb_str());
	return 1;
}

static int ClearLink(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (object)
		object->ClearLink(field, true);

	return 0;
}

static int GetInt(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	lua_pushinteger(state, object->GetInt(field));
	return 1;
}

static int GetFloat(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	lua_pushnumber(state, object->GetFloat(field));
	return 1;
}

static int IsEmpty(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, true);

	lua_pushboolean(state, self->object ? self->object->IsEmpty() : true);
	return 1;
}

static int IsAnyObject(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, true);

	lua_pushboolean(state, self->object ? self->object->IsAnyObject() : false);
	return 1;
}

// getId() is {tableId = , id = }.
static int GetId(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, false);
	const uint8 *id = self->object->GetId();

	lua_createtable(state, 0, 0);
	lua_pushstring(state, "tableId");
	lua_pushinteger(state, static_cast<signed char>(id[3]));
	lua_settable(state, -3);
	lua_pushstring(state, "id");
	lua_pushinteger(state, id[0] + (id[1] << 8) + (static_cast<signed char>(id[2]) << 16));
	lua_settable(state, -3);
	return 1;
}

static int DeleteVisionaireObject(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, false);

	if (self->object) {
		self->object->Release();
		self->object = nullptr;
	}

	return 0;
}

// __eq: the objects of the same id.
static int EqVisionaireObject(lua_State *state) {
	LuaVisionaireObject *first = CheckVisionaireObject(state, 1, false);
	LuaVisionaireObject *second = CheckVisionaireObject(state, 2, false);

	if (first->object && second->object)
		lua_pushboolean(state, memcmp(first->object->GetId(), second->object->GetId(), 4) == 0);
	else
		lua_pushboolean(state, false);

	return 1;
}

static int GetInts(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	Std::vector<int> values;

	object->GetInts(field, values);
	ConvertToLua(values);
	return 1;
}

static int GetFloats(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	Std::vector<float> values;

	object->GetFloats(field, values);
	ConvertToLua(values);
	return 1;
}

static int GetBools(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	Std::vector<bool> values;

	object->GetBools(field, values);
	ConvertToLua(values);
	return 1;
}

static int GetPaths(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	Std::vector<TCharHolder> values;

	object->GetPaths(field, values);
	ConvertToLua(values);
	return 1;
}

static int SetName(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, true);

	if (lua_type(state, 1) != LUA_TSTRING)
		return 0;

	self->object->SetName(TCharHolder(utf(lua_tolstring(state, 1, nullptr))));
	return 0;
}

// ---------------------------------------------------------------------------------------------------------
// Making, copying and removing objects while the game runs (Night of the Rabbit: the objects the scripts make are temporary: they are
// not saved, and only they can be removed again)

static void deleteVisObjectGame(const TVisObjRef &object) {
	TVList children;

	object.GetChildren(children);

	for (TVisionaireObject *child : children)
		deleteVisObjectGame(TVisObjRef(child));

	// (a reference of its own is given up by Remove(), as it is by the TVisObjRef that removes its object)
	TVisObjRef own(object);

	own.Remove();
}

static bool duplicateVisObjectGame(lua_State *state, const TVisObjRef &source, const wxString &name, TVisObjRef &result, TVisObjRef parent,
                                   int field) {
	TVisionaire *game = GetLuaGame();
	TVList all;

	all.push_back(source);

	for (size_t i = 0; i < all.size(); i++) {
		TVisObjRef current(all.at(static_cast<int>(i)));
		TVList children;

		current.GetChildren(children);

		for (TVisionaireObject *child : children)
			all.push_back(child);
	}

	all.erase(all.begin());
	game->BeginPaste();

	if (parent.IsEmpty())
		parent = source.GetParent();

	if (field == -1)
		field = source.GetParentField();

	const uint8 *parentId = parent.GetId();

	result = game->PasteObject(source, TId(parentId[0] + (parentId[1] << 8) + (static_cast<signed char>(parentId[2]) << 16), parentId[3]), field);
	result.SetTemporary(true);

	for (TVisionaireObject *child : all) {
		TVisObjRef pasted = game->PasteObject(TVisObjRef(child), TId(-1, -1), -1);

		pasted.SetTemporary(true);
	}

	game->EndPaste(true);

	if (!result.IsEmpty()) {
		// the list the copy is in has changed (a table of it that a script has is out of date)
		TVisObjRef copyParent = result.GetParent();

		if (!copyParent.IsEmpty())
			UnrefLuaFieldsCache(idOf(copyParent.GetObjectPointer()), result.GetParentField());
	}

	if (!result.IsEmpty())
		result.SetName(TCharHolder(name));

	CreateVisionaireObject(state, result.GetObjectPointer());
	return true;
}

// The new object goes up its list until it is behind `after` (the ones the scripts make are put at the end), and the parent is told.
static void moveBehind(TVisObjRef &object, TVisionaireObject *after) {
	long last = -1;

	while (object.GetOrder() > after->GetOrder()) {
		if (last == object.GetOrder())
			break;

		last = object.GetOrder();
		object.ChangeOrder(TMoveOrderEnum::kUp);
	}

	TVisObjRef parent = object.GetParent();

	parent.GetObjectPointer()->GetData()->NotifyEvent(object.GetParentField(), TEventEnum::kChanged, nullptr);
}

// `after` (an object of the same list) is the one it is put behind.
static int Create(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, true);
	int field = static_cast<int>(luaL_checkinteger(state, 1));
	wxString name = utf(luaL_checklstring(state, 2, nullptr));
	LuaVisionaireObject *after = static_cast<LuaVisionaireObject *>(lua_touserdata(state, 3));
	int table = -2;

	for (const TTypeData *type : self->object->GetTypeGroup()->GetTypes()) {
		if (type->GetDescription() == field) {
			table = type->GetTypeLink();
			break;
		}
	}

	if (table == -2) {
		char message[80];

		snprintf(message, sizeof(message), "don't know which table the field %d has", field);
		lua_pushstring(state, message);
		return lua_error(state);
	}

	TVisObjRef parent(self->object);
	TVisObjRef created = GetLuaGame()->CreateObject(table, parent, field);

	if (!created.IsEmpty())
		created.SetName(TCharHolder(name));

	created.SetTemporary(true);
	UnrefLuaFieldsCache(idOf(self->object), field);

	if (after && after->object && !after->object->IsEmpty())
		moveBehind(created, after->object);

	CreateVisionaireObject(state, created.GetObjectPointer());
	return 1;
}

static int Remove(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, true);

	if (!self->object->IsTemporary()) {
		lua_pushstring(state, "can't remove an object which is not temporary");
		return lua_error(state);
	}

	deleteVisObjectGame(TVisObjRef(self->object));
	return 0;
}

// The copy is temporary.
static int Duplicate(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, false);
	wxString name = utf(luaL_checklstring(state, 2, nullptr));
	LuaVisionaireObject *parent = static_cast<LuaVisionaireObject *>(lua_touserdata(state, 3));
	int field = static_cast<int>(luaL_optinteger(state, 4, -1));
	LuaVisionaireObject *after = static_cast<LuaVisionaireObject *>(lua_touserdata(state, 5));
	TVisObjRef result;

	duplicateVisObjectGame(state, TVisObjRef(self->object), name, result, parent ? TVisObjRef(parent->object) : TVisObjRef(), field);
	result.SetTemporary(true);

	if (after && after->object && !after->object->IsEmpty())
		moveBehind(result, after->object);

	return 1;
}

// tostring(object) is `Name (table,id)`.
static int PrintVisionaireObject(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, true);
	wxString text;

	if (self->object && !self->object->IsEmpty()) {
		const uint8 *id = self->object->GetId();

		text = wxString(self->object->GetName().c_str().ToU32String() + Common::U32String::format(" (%d,%d)",
		                static_cast<signed char>(id[3]), id[0] + (id[1] << 8) + (static_cast<signed char>(id[2]) << 16)));
	} else {
		text = wxString("---Empty---");
	}

	lua_pushstring(state, text.mb_str());
	return 1;
}

static int GetLink(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	CreateVisionaireObject(state, object->GetLink(field));
	return 1;
}

static int GetParent(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, true);
	TVisObjRef parent(self->object->GetParent());

	CreateVisionaireObject(state, parent.GetObjectPointer());
	return 1;
}

// getObject("path" [, warn]) is the object that the path (the fields to follow, see obj_access.h) leads to from
// this one; the warnings are on unless `false` is given.
static int GetObject(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, true);

	if (lua_type(state, 1) != LUA_TSTRING)
		return 0;

	bool warn = true;

	if (lua_type(state, 2) == LUA_TBOOLEAN)
		warn = lua_toboolean(state, 2) != 0;

	TVisObjRef object(self->object);

	FindObjectByNameRelative(utf(lua_tolstring(state, 1, nullptr)), object, warn);
	CreateVisionaireObject(state, object.GetObjectPointer());
	return 1;
}

// The path of a field
static int GetObjectPath(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	lua_pushstring(state, object->GetPath(field).GetFullPath().mb_str());
	return 1;
}

static int GetPoints(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	Std::vector<wxPoint> values;

	object->GetPoints(field, values);
	ConvertToLua(values);
	return 1;
}

static int GetRects(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	Std::vector<wxRect> values;

	object->GetRects(field, values);
	ConvertToLua(values);
	return 1;
}

static int GetSprites(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	Std::vector<TSprite> values;

	object->GetSprites(field, values);
	ConvertToLua(values);
	return 1;
}

// getLinks(field) is a table of the objects that the field links to.
static int GetLinks(lua_State *state) {
	int field;
	TVisionaireObject *object = objectAndField(state, field);

	if (!object)
		return 0;

	TId id = idOf(object);
	int reference = CheckLuaFieldsCache(id, field);

	if (reference != 0) {
		lua_rawgeti(state, LUA_REGISTRYINDEX, reference);
		return 1;
	}

	TVList list;

	object->GetLinks(field, TypeOrder::kValue0, list);
	ConvertToLua(list);
	reference = luaL_ref(state, LUA_REGISTRYINDEX);
	AddLuaFieldsCache(id, field, reference);
	lua_rawgeti(state, LUA_REGISTRYINDEX, reference);

	// the position of the first object of each name (the Lua tables count from 1)
	Std::unordered_map<Common::String, int> &names = (*s_refStringIndexCache)[lua_topointer(state, -1)];

	names.clear();

	for (int i = static_cast<int>(list.size()) - 1; i >= 0; i--)
		names[list.at(i)->GetName().mb_str()] = i + 1;

	return 1;
}

// ---------------------------------------------------------------------------------------------------------
// The tables of the game

// The __index of the tables of the game and of the lists of objects.
static int GetTableIndex(lua_State *state) {
	int keyType = lua_type(state, 2);

	if (keyType != LUA_TNUMBER && keyType != LUA_TSTRING)
		return 0;

	const char *key = lua_tolstring(state, 2, nullptr);

	lua_pushstring(state, "tableId");
	lua_rawget(state, 1);

	if (lua_type(state, -1) != LUA_TNIL) {
		// a table of the game: the object at the number, or of the name
		int tableId = static_cast<int>(lua_tointeger(state, -1));

		lua_settop(state, -2);

		TTable *table = nullptr;

		if (!luaGame->GetTable(tableId, &table))
			return 0;

		if (keyType == LUA_TNUMBER) {
			int index = static_cast<int>(lua_tointeger(state, 2));

			if (index > 0 && static_cast<unsigned long>(index) <= table->GetCount()) {
				TVisionaireObject *object = nullptr;

				if (!table->GetObjectAtPosition(&object, index - 1))
					return 0;

				CreateVisionaireObject(state, object);
				return 1;
			}

			if (wxLog::loglevel >= 0)
				wxLog::logexpanded("Index out of bounds %d", index);

			return 0;
		}

		if (strcmp(key, "__len") == 0) {
			TVList list;

			table->GetList(list, true);
			lua_pushinteger(state, static_cast<lua_Integer>(list.size()));
			return 1;
		}

		TVisObjRef found;

		table->GetByName(utf(key), found);
		CreateVisionaireObject(state, found.GetObjectPointer());
		return 1;
	}

	// a list of objects: a number that is not in it is nothing, a name is looked up
	if (keyType == LUA_TNUMBER) {
		lua_rawget(state, 1);
		return 1;
	}

	lua_settop(state, -2);
	lua_remove(state, 2);

	auto index = s_refStringIndexCache->find(lua_topointer(state, 1));

	if (index != s_refStringIndexCache->end()) {
		auto position = index->_value.find(key);

		if (position != index->_value.end()) {
			lua_pushinteger(state, position->_value);
			lua_rawget(state, 1);
			return 1;
		}
	}

	lua_pushnil(state);

	while (lua_next(state, 1)) {
		LuaVisionaireObject *entry = static_cast<LuaVisionaireObject *>(luaL_checkudata(state, -1, kObjectMetatable));

		if (!entry)
			luaL_argerror(state, -1, kObjectExpected);

		if (entry->object->GetName() == key)
			return 1;

		lua_settop(state, -2);
	}

	if (wxLog::loglevel >= 0)
		wxLog::logexpanded("Visobj %s could not be found in linklist", utf(key).mb_str().c_str());

	return 0;
}

// The globals `Characters`, `Scenes` ... (the plural names of the tables) are the tables of the game.
int luaopen_ExportTables(lua_State *state) {
	x_assert(lua_gettop(state) == 0, "lua_gettop(L) == 0", kSourceFile, 0x80);

	lua_createtable(state, 0, 0);

	int methods = lua_gettop(state);

	luaL_newmetatable(state, kTableMetatable);

	int metatable = lua_gettop(state);

	lua_pushlstring(state, "__metatable", 11);
	lua_pushvalue(state, methods);
	lua_settable(state, metatable);

	lua_pushstring(state, "__index");
	lua_pushcclosure(state, GetTableIndex, 0);
	lua_settable(state, -3);

	lua_createtable(state, 0, 0);

	int methodsMeta = lua_gettop(state);

	lua_pushlstring(state, "__call", 6);
	lua_pushcclosure(state, new_TT, 0);
	lua_settable(state, methods);

	lua_pushlstring(state, "new", 3);
	lua_pushvalue(state, -2);
	lua_settable(state, methodsMeta);
	lua_setmetatable(state, methods);
	lua_settop(state, -3);

	for (int table = 0; table != 0x27; table++) {
		lua_createtable(state, 0, 0);
		lua_pushstring(state, "tableId");
		lua_pushinteger(state, table);
		lua_settable(state, -3);
		lua_getfield(state, LUA_REGISTRYINDEX, kTableMetatable);
		lua_setmetatable(state, -2);
		lua_setglobal(state, GetLuaGame()->GetTableNamePlural(table, true).mb_str());
	}

	x_assert(lua_gettop(state) == 0, "lua_gettop(L) == 0", kSourceFile, 0xAA);
	return 0;
}

// ---------------------------------------------------------------------------------------------------------
// The fields by their names

// The id of the field that `name` says.
int getFieldFromString(LuaVisionaireObject *self, const char *name) {
	const uint8 *id = self->object->GetId();
	int table = static_cast<signed char>(id[3]);
	TTypeGroup *group = GetTypeGroup(table);

	if (name[0] == 'V' && name[1] > '@' && name[1] <= 'Z')
		name++;

	Common::String singular(self->object->GetVisionaire()->GetTableNameSingular(table, true).mb_str());
	Common::String withTable = singular + name;
	int field = TXMLNames::GetNrByUtf8Name(withTable.c_str());

	if (field == -1 || group->GetType(field, false) == static_cast<eTypeData>(-1)) {
		field = TXMLNames::GetNrByUtf8Name(name);

		if (field != -1 && group->GetType(field, false) != static_cast<eTypeData>(-1))
			return field;
	} else {
		return field;
	}

	// no field of that name: for an active record the one of the record it stands for
	int base = -1;

	switch (static_cast<uint8>(id[3])) {
	case 0x19:
		base = 7;
		break;
	case 0x1A:
		base = 9;
		break;
	case 0x18:
		base = 0xE;
		break;
	default:
		break;
	}

	// (for the other tables the original adds the name to the name it has made before, which is the name of
	// the table and the name already: it tries the name twice)
	if (base != -1)
		withTable = Common::String(self->object->GetVisionaire()->GetTableNameSingular(base, true).mb_str());

	if (!withTable.empty()) {
		withTable += name;
		field = TXMLNames::GetNrByUtf8Name(withTable.c_str());
	}

	x_assert(field != -1, "fieldID != -1", kSourceFile, 0x3FB);
	return field;
}

/** The method that gets a field of the type, called with the object and the field on the stack. */
static int callGetter(lua_State *state, eTypeData type) {
	switch (type) {
	case eTypeData::kBool:
		return GetBool(state);
	case eTypeData::kInt:
		return GetInt(state);
	case eTypeData::kString:
		return GetStr(state);
	case eTypeData::kPath:
		return GetObjectPath(state);
	case eTypeData::kFloat:
		return GetFloat(state);
	case eTypeData::kRectList:
		return GetRects(state);
	case eTypeData::kSpriteList:
		return GetSprites(state);
	case eTypeData::kPointList:
		return GetPoints(state);
	case eTypeData::kIntList:
		return GetInts(state);
	case eTypeData::kPathList:
		return GetPaths(state);
	case eTypeData::kFloatList:
		return GetFloats(state);
	case eTypeData::kBoolList:
		return GetBools(state);
	case eTypeData::kPoint:
		return GetPoint(state);
	case eTypeData::kRect:
		return GetRect(state);
	case eTypeData::kSprite:
		return GetSprite(state);
	case eTypeData::kLink:
		return GetLink(state);
	case eTypeData::kLinkList:
		return GetLinks(state);
	case eTypeData::kTextList:
		return GetTexts(state);
	default:
		// (the string list and the unused type have no getter: the original goes on with what is on the stack)
		return 1;
	}
}

// The __index of the objects. A name of a method gives the method; the special names `id`, `tableId`, `name` and
// `parent` give those; any other is a field.
static int GetIndex(lua_State *state) {
	if (lua_type(state, 2) == LUA_TSTRING) {
		auto method = s_luaFunctions->find(lua_tolstring(state, 2, nullptr));

		if (method != s_luaFunctions->end()) {
			lua_pushcclosure(state, method->_value, 0);
			return 1;
		}
	}

	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, true);

	if (lua_type(state, 1) != LUA_TSTRING)
		return 0;

	const char *name = lua_tolstring(state, 1, nullptr);
	const uint8 *id = self->object->GetId();

	if (strcmp(name, "id") == 0) {
		lua_pushinteger(state, id[0] + (id[1] << 8) + (static_cast<signed char>(id[2]) << 16));
		return 1;
	}

	if (strcmp(name, "tableId") == 0) {
		lua_pushinteger(state, static_cast<signed char>(id[3]));
		return 1;
	}

	// Engine 5.3: `empty` is a boolean that works on an empty object too (the scripts test
	// `game.CurrentObject.empty`); any other name on an empty object is the error.
	if (strcmp(name, "empty") == 0) {
		lua_pushboolean(state, self->object->IsEmpty());
		return 1;
	}

	if (self->object->IsEmpty()) {
		lua_pushstring(state, "error: object is empty");
		return lua_error(state);
	}

	if (strcmp(name, "name") == 0) {
		lua_pushstring(state, self->object->GetName().mb_str());
		return 1;
	}

	if (strcmp(name, "order") == 0) {
		lua_pushinteger(state, self->object->GetOrder());
		return 1;
	}

	if (strcmp(name, "parent") == 0) {
		TVisObjRef parent(self->object->GetParent());

		CreateVisionaireObject(state, parent.GetObjectPointer());
		return 1;
	}

	if (strcmp(name, "parentField") == 0) {
		lua_pushinteger(state, self->object->GetParentField());
		return 1;
	}

	TTypeGroup *group = GetTypeGroup(static_cast<signed char>(id[3]));
	int field = getFieldFromString(self, name);
	TTypeData *typeData = group->GetTypeDataPtr(field);

	if (!typeData) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("Unknown data-field \"%s\" for object %s %s.", utf(name).mb_str().c_str(),
			                   IdStr(*self->object).mb_str().c_str(), self->object->GetName().mb_str());

		lua_debugerror(state);
		return 0;
	}

	lua_settop(state, -2);
	CreateVisionaireObject(state, self->object);
	lua_pushinteger(state, field);
	return callGetter(state, typeData->GetType());
}

// ---------------------------------------------------------------------------------------------------------
// The methods that write

// setTextStr(field, "text" [, language]) sets the text of the text object that the field links to, in the
// language (the standard one when it is not given), adding the language when the text has none.
static int SetTextStr(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, true);

	if (lua_type(state, 1) != LUA_TNUMBER || lua_type(state, 2) != LUA_TSTRING)
		return 0;

	int field = static_cast<int>(lua_tointeger(state, 1));
	const char *text = lua_tolstring(state, 2, nullptr);
	int language;

	if (lua_type(state, 3) == LUA_TNUMBER) {
		language = static_cast<int>(lua_tointeger(state, 3));
	} else {
		TVisObjRef standard = GetLuaGame()->GetGame().GetLink(kGameStandardLanguage);
		const uint8 *id = standard.GetId();

		language = id[0] + (id[1] << 8) + (static_cast<signed char>(id[2]) << 16);
	}

	Std::vector<TTextLanguage> *texts = nullptr;
	TVisionaireObject *linked = self->object->GetLink(field);

	if (linked)
		linked->GetTexts(kTextTextLanguages, &texts);

	if (!texts)
		return 0;

	for (TTextLanguage &entry : *texts) {
		if (entry.languageId == language) {
			entry.text = TCharHolder(text);
			return 0;
		}
	}

	TTextLanguage added;

	added.languageId = language;
	added.text = TCharHolder(text);
	texts->push_back(added);
	return 0;
}

/** The error when a value could not be set. */
static int setValueFailed(lua_State *state, TVisionaireObject *object, const char *reason) {
	const uint8 *id = object->GetId();

	// (on the stack, as an error does not come back to free a string)
	lua_pushstring(state, luaGame->GetVisTableName(static_cast<signed char>(id[3]), true).mb_str().c_str());
	return luaL_error(state, "call to setValue on object %s (%s,%d) failed%s\n", object->GetName().mb_str(),
	                  lua_tostring(state, -1), id[0] + (id[1] << 8) + (static_cast<signed char>(id[2]) << 16), reason);
}

// setValue(field, value) sets a field to a value; what is given has to be of the type of the field (or a text
// for a path and a link, which are then looked up).
static int SetValue(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, true);
	TVisionaireObject *object = self->object;

	if (lua_type(state, 1) != LUA_TNUMBER)
		return setValueFailed(state, object, ", first argument is not a number.");

	int field = static_cast<int>(lua_tointeger(state, 1));
	bool done = false;

	switch (lua_type(state, 2)) {
	case LUA_TBOOLEAN:
		done = object->SetValue(field, lua_toboolean(state, 2) != 0, TSendEventEnum::kSendEvent);
		break;
	case LUA_TNUMBER:
		switch (object->GetTypeField(field)) {
		case static_cast<int>(eTypeData::kInt):
			// (Lua 5.4: lua_tointeger gives 0 for a number with a fraction, such as 215 * 0.85; the original takes the number
			// and cuts it, as Lua 5.1 did)
			done = object->SetValue(field, static_cast<int>(lua_tonumber(state, 2)), TSendEventEnum::kSendEvent);
			break;
		case static_cast<int>(eTypeData::kBool):
			done = object->SetValue(field, lua_toboolean(state, 2) != 0, TSendEventEnum::kSendEvent);
			break;
		case static_cast<int>(eTypeData::kFloat):
			done = object->SetValue(field, static_cast<float>(lua_tonumber(state, 2)), TSendEventEnum::kSendEvent);
			break;
		default:
			break;
		}
		break;
	case LUA_TSTRING:
		switch (object->GetTypeField(field)) {
		case static_cast<int>(eTypeData::kString):
			done = object->SetValue(field, utf(lua_tolstring(state, 2, nullptr)), TSendEventEnum::kSendEvent);
			break;
		case static_cast<int>(eTypeData::kPath): {
			wxFileName path(utf(lua_tolstring(state, 2, nullptr)).ToU32String());

			path.NormalizePath();
			done = object->SetValue(field, path, TSendEventEnum::kSendEvent);
			break;
		}
		case static_cast<int>(eTypeData::kLink): {
			TVisObjRef found;

			if (FindObjectByNameOrId(utf(lua_tolstring(state, 2, nullptr)), found, true)) {
				const uint8 *linkId = found.GetId();

				done = object->SetLink(field, TId(linkId[0] + (linkId[1] << 8) + (static_cast<signed char>(linkId[2]) << 16), linkId[3]), true);
			}
			break;
		}
		default:
			break;
		}
		break;
	case LUA_TTABLE:
		switch (object->GetTypeField(field)) {
		case static_cast<int>(eTypeData::kPoint): {
			wxPoint value;

			ConvertFromLua(value, 2);
			done = object->SetValue(field, value, TSendEventEnum::kSendEvent);
			break;
		}
		case static_cast<int>(eTypeData::kRect): {
			wxRect value;

			ConvertFromLua(value, 2);
			done = object->SetValue(field, value, TSendEventEnum::kSendEvent);
			break;
		}
		case static_cast<int>(eTypeData::kSprite): {
			TSprite value;

			ConvertFromLua(value, 2);
			done = object->SetValue(field, value, TSendEventEnum::kSendEvent);
			break;
		}
		case static_cast<int>(eTypeData::kPointList): {
			Std::vector<wxPoint> value;

			ConvertFromLua(value, 2);
			done = object->SetValue(field, value, TSendEventEnum::kSendEvent);
			break;
		}
		case static_cast<int>(eTypeData::kRectList): {
			Std::vector<wxRect> value;

			ConvertFromLua(value, 2);
			done = object->SetValue(field, value, TSendEventEnum::kSendEvent);
			break;
		}
		case static_cast<int>(eTypeData::kSpriteList): {
			Std::vector<TSprite> value;

			ConvertFromLua(value, 2);
			done = object->SetValue(field, value, TSendEventEnum::kSendEvent);
			break;
		}
		case static_cast<int>(eTypeData::kLinkList): {
			TVList value;

			if (ConvertFromLua(value, 2))
				done = object->SetValue(field, value, true);
			break;
		}
		case static_cast<int>(eTypeData::kTextList): {
			Std::vector<TTextLanguage> value;

			ConvertFromLua(value, 2);
			done = object->SetValue(field, value, TSendEventEnum::kSendEvent);
			break;
		}
		case static_cast<int>(eTypeData::kBoolList): {
			Std::vector<bool> value;

			ConvertFromLua(value, 2);
			done = object->SetValue(field, value, TSendEventEnum::kSendEvent);
			break;
		}
		default:
			break;
		}
		break;
	case LUA_TUSERDATA:
		if (object->GetTypeField(field) == static_cast<int>(eTypeData::kLink)) {
			LuaVisionaireObject *linked = static_cast<LuaVisionaireObject *>(luaL_checkudata(state, 2, kObjectMetatable));

			if (!linked)
				luaL_argerror(state, 2, kObjectExpected);

			lua_remove(state, 2);
			done = object->SetLink(field, idOf(linked->object), true);
		}
		break;
	default:
		// (nothing, a light userdata and a function are not set)
		return 0;
	}

	if (!done)
		return setValueFailed(state, object, "");

	return 0;
}

// The object, the field and the value are put on the stack the way setValue() takes them.
static int SetIndex(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, true);

	if (lua_type(state, 1) != LUA_TSTRING)
		return 0;

	const char *name = lua_tolstring(state, 1, nullptr);
	TTypeGroup *group = GetTypeGroup(static_cast<signed char>(self->object->GetId()[3]));
	int field = getFieldFromString(self, name);

	if (!group->GetTypeDataPtr(field)) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("Unknown data-field \"%s\" for object %s %s.", utf(name).mb_str().c_str(),
			                   IdStr(*self->object).mb_str().c_str(), self->object->GetName().mb_str());

		lua_debugerror(state);
		return 0;
	}

	lua_remove(state, 1);
	lua_pushinteger(state, field);
	lua_insert(state, 1);
	CreateVisionaireObject(state, self->object);
	lua_insert(state, 1);
	return SetValue(state);
}

// ---------------------------------------------------------------------------------------------------------
// Debugging

// Logs what is on the stack, one line for each.
void stackDump(lua_State *state) {
	int top = lua_gettop(state);

	for (int i = 1; i <= top; i++) {
		int type = lua_type(state, i);

		if (wxLog::loglevel <= 1)
			continue;

		switch (type) {
		case LUA_TSTRING:
			wxLog::logexpanded("%d '%s'", i, utf(lua_tolstring(state, i, nullptr)).mb_str().c_str());
			break;
		case LUA_TBOOLEAN:
			wxLog::logexpanded("%d %s", i, utf(lua_toboolean(state, i) ? "true" : "false").mb_str().c_str());
			break;
		case LUA_TNUMBER:
			wxLog::logexpanded("%d %g", i, lua_tonumber(state, i));
			break;
		case LUA_TTABLE:
			wxLog::logexpanded("%d %s", i, utf("table").mb_str().c_str());
			break;
		default:
			wxLog::logexpanded("%d %s", i, utf(lua_typename(state, type)).mb_str().c_str());
			break;
		}
	}
}

// debug([thread,] message [, level]) is the stack traceback of Lua's debug library (db_errorfb) that is logged
// as well as given.
static int DoStack(lua_State *state) {
	const int kFirstLevels = 12;
	const int kLastLevels = 10;
	lua_State *thread = state;
	int argument = 0;

	if (lua_type(state, 1) == LUA_TTHREAD) {
		thread = lua_tothread(state, 1);
		argument = 1;
	}

	int level;
	bool firstPart = true;
	lua_Debug info;

	if (lua_isnumber(state, argument + 2)) {
		level = static_cast<int>(lua_tointeger(state, argument + 2));
		lua_settop(state, -2);
	} else {
		level = (state == thread) ? 1 : 0;
	}

	if (lua_gettop(state) == argument)
		lua_pushlstring(state, "", 0);
	else if (!lua_isstring(state, argument + 1))
		return 1;
	else
		lua_pushlstring(state, "\n", 1);

	lua_pushlstring(state, "stack traceback:", 16);

	while (lua_getstack(thread, level++, &info)) {
		if (level > kFirstLevels && firstPart) {
			if (!lua_getstack(thread, level + kLastLevels, &info)) {
				level--;
			} else {
				lua_pushlstring(state, "\n\t...", 5);

				while (lua_getstack(thread, level + kLastLevels, &info))
					level++;
			}

			firstPart = false;
			continue;
		}

		lua_pushlstring(state, "\n\t", 2);
		lua_getinfo(thread, "Snl", &info);
		lua_pushfstring(state, "%s:", info.short_src);

		if (info.currentline > 0)
			lua_pushfstring(state, "%d:", info.currentline);

		if (*info.namewhat != '\0')
			lua_pushfstring(state, " in function '%s'", info.name);
		else if (*info.what == 'm')
			lua_pushfstring(state, " in main chunk");
		else if (*info.what == 'C' || *info.what == 't')
			lua_pushlstring(state, " ?", 2);
		else
			lua_pushfstring(state, " in function <%s:%d>", info.short_src, info.linedefined);

		lua_concat(state, lua_gettop(state) - argument);
	}

	lua_concat(state, lua_gettop(state) - argument);

	const char *traceback = lua_tolstring(state, -1, nullptr);

	if (wxLog::loglevel > 1)
		wxLog::logexpanded("%s", utf(traceback).mb_str().c_str());

	return 1;
}

// info() is a table that describes the object: its type (`_Type`, the name of its table), `_Name`, `_Id` and
// `_Parent`, and then the value of each field of its type, under the name of the field.
static int VisObjInfo(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, false);

	lua_remove(state, 1);

	TVisionaireObject *object = self->object;
	int table = static_cast<signed char>(object->GetId()[3]);
	TTypeGroup *group = GetTypeGroup(table);
	wxString typeName = object->GetVisionaire()->GetTableNameSingular(table, true);

	lua_createtable(state, 0, 0);
	lua_pushstring(state, "_Type");
	lua_pushstring(state, typeName.mb_str());
	lua_settable(state, -3);

	lua_pushstring(state, "_Name");
	CreateVisionaireObject(state, object);
	lua_insert(state, 1);
	GetName(state);
	lua_remove(state, 1);
	lua_settable(state, -3);

	lua_pushstring(state, "_Id");
	CreateVisionaireObject(state, object);
	lua_insert(state, 1);
	GetId(state);
	lua_settable(state, -3);

	lua_pushstring(state, "_Parent");
	CreateVisionaireObject(state, object);
	lua_insert(state, 1);
	GetParent(state);
	lua_settable(state, -3);

	for (TTypeData *typeData : group->GetTypes()) {
		lua_pushstring(state, TXMLNames::GetStringUtf8(typeData->GetDescription()));
		CreateVisionaireObject(state, object);
		lua_insert(state, 1);
		lua_pushinteger(state, typeData->GetDescription());
		lua_insert(state, 2);
		callGetter(state, typeData->GetType());
		lua_remove(state, 1);
		lua_settable(state, -3);
	}

	return 1;
}

// `to` is the command VisObjTo.
static int VisObjTo(lua_State *state) {
	CmdVisObjTo(state);
	return 0;
}

namespace {

struct LuaMethod {
	const char *name;
	lua_CFunction function;
};

const LuaMethod kObjectMethods[] = {
	{"isEmpty", IsEmpty},
	{"isAnyObject", IsAnyObject},
	{"getId", GetId},
	{"getParent", GetParent},
	{"getObject", GetObject},
	{"getName", GetName},
	{"setName", SetName},
	{"setValue", SetValue},
	{"clearLink", ClearLink},
	{"setTextStr", SetTextStr},
	{"getInt", GetInt},
	{"getFloat", GetFloat},
	{"getBool", GetBool},
	{"getStr", GetStr},
	{"getPath", GetObjectPath},
	{"getSprite", GetSprite},
	{"getRect", GetRect},
	{"getPoint", GetPoint},
	{"getLink", GetLink},
	{"getLinks", GetLinks},
	{"debug", DoStack},
	{"getPoints", GetPoints},
	{"getRects", GetRects},
	{"getSprites", GetSprites},
	{"getBools", GetBools},
	{"getPaths", GetPaths},
	{"getInts", GetInts},
	{"getFloats", GetFloats},
	{"getTexts", GetTexts},
	{"getTextStr", GetTextStr},
	{"duplicate", Duplicate},
	{"create", Create},
	{"remove", Remove},
	{"to", VisObjTo},
	{"info", VisObjInfo},
};

} // End of anonymous namespace

// The registration is that of the "Lunar" class template again (see lua_sprite.cpp), but the methods are not put
// in the table of the methods: __index finds them in s_luaFunctions.
int luaopen_VisionaireObject(lua_State *state) {
	lua_createtable(state, 0, 0);

	int methods = lua_gettop(state);

	luaL_newmetatable(state, kObjectMetatable);

	int metatable = lua_gettop(state);

	lua_pushlstring(state, "__metatable", 11);
	lua_pushvalue(state, methods);
	lua_settable(state, metatable);

	lua_pushlstring(state, "__tostring", 10);
	lua_pushcclosure(state, PrintVisionaireObject, 0);
	lua_settable(state, metatable);

	lua_pushstring(state, "__index");
	lua_pushcclosure(state, GetIndex, 0);
	lua_settable(state, -3);

	lua_pushstring(state, "__newindex");
	lua_pushcclosure(state, SetIndex, 0);
	lua_settable(state, -3);

	lua_pushlstring(state, "__gc", 4);
	lua_pushcclosure(state, DeleteVisionaireObject, 0);
	lua_settable(state, -3);

	lua_pushlstring(state, "__eq", 4);
	lua_pushcclosure(state, EqVisionaireObject, 0);
	lua_settable(state, -3);

	lua_createtable(state, 0, 0);

	int methodsMeta = lua_gettop(state);

	lua_pushlstring(state, "__call", 6);
	lua_pushcclosure(state, new_T, 0);
	lua_settable(state, methods);

	lua_pushlstring(state, "new", 3);
	lua_pushvalue(state, -2);
	lua_settable(state, methodsMeta);
	lua_setmetatable(state, methods);

	for (const LuaMethod &method : kObjectMethods)
		(*s_luaFunctions)[method.name] = method.function;

	lua_settop(state, -3);
	return luaopen_ExportTables(state);
}

void initVisionaireObjectLuaStatics() {
	s_linksCache = new Std::unordered_map<unsigned long, Std::vector<Std::pair<int, int> > >();
	s_luaFunctions = new Std::unordered_map<Common::String, lua_CFunction>();
	s_refStringIndexCache = new Std::unordered_map<const void *, Std::unordered_map<Common::String, int> >();
}

void deinitVisionaireObjectLuaStatics() {
	delete s_refStringIndexCache;
	s_refStringIndexCache = nullptr;
	delete s_luaFunctions;
	s_luaFunctions = nullptr;
	delete s_linksCache;
	s_linksCache = nullptr;
}

} // End of namespace Visionnaire

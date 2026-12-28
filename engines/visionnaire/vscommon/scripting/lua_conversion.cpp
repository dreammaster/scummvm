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

#include "visionnaire/vscommon/scripting/lua_conversion.h"

#include "visionnaire/vscommon/scripting/lua_api.h"
#include "visionnaire/vscommon/scripting/vis_lua.h"

namespace Visionnaire {

// Reads the field `name` of the table at `index` as a number into `out`; false if it is not there.
// (The key is on the stack when the table is asked, see lua_conversion.h; the value is let go.)
static bool readNumber(const char *name, int index, int &out) {
	lua_pushstring(L, name);
	lua_gettable(L, index);

	if (lua_type(L, -1) == LUA_TNIL) {
		lua_settop(L, -2);
		return false;
	}

	out = (int)lua_tonumber(L, -1);
	lua_settop(L, -2);
	return true;
}

static void setInteger(const char *name, lua_Integer value) {
	lua_pushstring(L, name);
	lua_pushinteger(L, value);
	lua_settable(L, -3);
}

bool ConvertFromLua(wxPoint &point, int index) {
	return readNumber("x", index, point.x) && readNumber("y", index, point.y);
}

void ConvertToLua(const wxPoint &point) {
	lua_createtable(L, 0, 2);
	setInteger("x", point.x);
	setInteger("y", point.y);
}

bool ConvertFromLua(wxRect &rect, int index) {
	return readNumber("x", index, rect.x) && readNumber("y", index, rect.y) &&
	       readNumber("width", index, rect.width) && readNumber("height", index, rect.height);
}

void ConvertToLua(const wxRect &rect) {
	lua_createtable(L, 0, 4);
	setInteger("x", rect.x);
	setInteger("y", rect.y);
	setInteger("width", rect.width);
	setInteger("height", rect.height);
}

// The path has to be there; the position (a table), the transparency mode, the transparent color and the pause
// are left as a new sprite has them when they are not (-1: the position keeps its scale, the mode is not set,
// the pause is -1).
bool ConvertFromLua(TSprite &sprite, int index) {
	lua_pushstring(L, "path");
	lua_gettable(L, index);

	if (lua_type(L, -1) == LUA_TNIL) {
		lua_settop(L, -2);
		return false;
	}

	sprite.SetPath(TCharHolder(lua_tolstring(L, -1, nullptr)));
	lua_settop(L, -2);

	wxPoint position;

	lua_pushstring(L, "position");
	lua_gettable(L, index);

	if (lua_type(L, -1) == LUA_TTABLE)
		ConvertFromLua(position, -2);

	lua_settop(L, -2);
	sprite.SetPosition(position, -1.0f);

	int transparency = -1;

	lua_pushstring(L, "transparency");
	lua_gettable(L, index);

	if (lua_type(L, -1) == LUA_TNUMBER)
		transparency = (int)lua_tointeger(L, -1);

	lua_settop(L, -2);

	unsigned int color = (unsigned int) -1;

	lua_pushstring(L, "transpcolor");
	lua_gettable(L, index);

	if (lua_type(L, -1) == LUA_TNUMBER)
		color = (unsigned int)(int64)lua_tonumber(L, -1);

	lua_settop(L, -2);
	sprite.SetTransparency((eTransparencyMode)transparency, color);

	int pause = -1;

	lua_pushstring(L, "pause");
	lua_gettable(L, index);

	if (lua_type(L, -1) == LUA_TNUMBER)
		pause = (int)lua_tonumber(L, -1);

	lua_settop(L, -2);
	sprite.SetPause(pause);
	return true;
}

void ConvertToLua(const TSprite &sprite) {
	lua_createtable(L, 0, 5);

	lua_pushstring(L, "path");
	lua_pushstring(L, sprite.GetPath().GetFullPath().mb_str());
	lua_settable(L, -3);

	lua_pushstring(L, "position");
	ConvertToLua(sprite.GetPosition());
	lua_settable(L, -3);

	setInteger("transparency", (int)sprite.GetTransparency());
	setInteger("transpcolor", sprite.GetTransparentColor());
	setInteger("pause", sprite.GetPause());
}

// The sound and the text have to be there; the language is -1 when it is not.
bool ConvertFromLua(TTextLanguage &text, int index) {
	lua_pushstring(L, "sound");
	lua_gettable(L, index);

	if (lua_type(L, -1) == LUA_TNIL) {
		lua_settop(L, -2);
		return false;
	}

	text.audioFile = TCharHolder(lua_tolstring(L, -1, nullptr));
	lua_settop(L, -2);

	lua_pushstring(L, "text");
	lua_gettable(L, index);

	if (lua_type(L, -1) == LUA_TNIL) {
		lua_settop(L, -2);
		return false;
	}

	text.text = TCharHolder(lua_tolstring(L, -1, nullptr));
	lua_settop(L, -2);

	int language = -1;

	lua_pushstring(L, "language");
	lua_gettable(L, index);

	if (lua_type(L, -1) == LUA_TNUMBER)
		language = (int)lua_tonumber(L, -1);

	lua_settop(L, -2);
	text.languageId = language;
	return true;
}

// The text of a TCharHolder for Lua ("" when it has none).
static const char *luaText(const TCharHolder &holder) {
	return holder.mb_str();
}

void ConvertToLua(const TTextLanguage &text) {
	lua_createtable(L, 0, 3);

	lua_pushstring(L, "text");
	lua_pushstring(L, luaText(text.text));
	lua_settable(L, -3);

	lua_pushstring(L, "sound");
	lua_pushstring(L, luaText(text.audioFile));
	lua_settable(L, -3);

	setInteger("language", text.languageId);
}

void ConvertToLua(const Std::vector<int> &values) {
	lua_createtable(L, 0, (int)values.size());

	lua_Integer key = 1;

	for (int value : values) {
		lua_pushinteger(L, key++);
		lua_pushinteger(L, value);
		lua_settable(L, -3);
	}
}

void ConvertToLua(const Std::vector<bool> &values) {
	lua_createtable(L, 0, (int)values.size());

	lua_Integer key = 1;

	for (bool value : values) {
		lua_pushinteger(L, key++);
		lua_pushboolean(L, value);
		lua_settable(L, -3);
	}
}

// (the original sets these with a raw set)
void ConvertToLua(const Std::vector<float> &values) {
	lua_createtable(L, 0, (int)values.size());

	lua_Integer key = 1;

	for (float value : values) {
		lua_pushinteger(L, key++);
		lua_pushnumber(L, value);
		lua_rawset(L, -3);
	}
}

void ConvertToLua(const Std::vector<wxPoint> &values) {
	lua_createtable(L, 0, (int)values.size());

	lua_Integer key = 1;

	for (const wxPoint &value : values) {
		lua_pushinteger(L, key++);
		ConvertToLua(value);
		lua_settable(L, -3);
	}
}

void ConvertToLua(const Std::vector<TTextLanguage> &values) {
	lua_createtable(L, 0, (int)values.size());

	lua_Integer key = 1;

	for (const TTextLanguage &value : values) {
		lua_pushinteger(L, key++);
		ConvertToLua(value);
		lua_settable(L, -3);
	}
}

void ConvertToLua(const Std::vector<wxRect> &values) {
	lua_createtable(L, 0, (int)values.size());

	lua_Integer key = 1;

	for (const wxRect &value : values) {
		lua_pushinteger(L, key++);
		ConvertToLua(value);
		lua_settable(L, -3);
	}
}

void ConvertToLua(const Std::vector<TCharHolder> &values) {
	lua_createtable(L, 0, (int)values.size());

	lua_Integer key = 1;

	for (const TCharHolder &value : values) {
		lua_pushinteger(L, key++);
		lua_pushstring(L, luaText(value));
		lua_settable(L, -3);
	}
}

void ConvertToLua(const Std::vector<TSprite> &values) {
	lua_createtable(L, 0, (int)values.size());

	lua_Integer key = 1;

	for (const TSprite &value : values) {
		lua_pushinteger(L, key++);
		ConvertToLua(value);
		lua_settable(L, -3);
	}
}

// The points 1, 2 ... of the table, until there is none; every one needs its x and y.
bool ConvertFromLua(Std::vector<wxPoint> &values, int index) {
	for (lua_Integer key = 1;; key++) {
		lua_pushinteger(L, key);
		lua_gettable(L, index);

		if (lua_type(L, -1) == LUA_TNIL) {
			lua_settop(L, -2);
			return true;
		}

		wxPoint point;

		if (!readNumber("x", -2, point.x) || !readNumber("y", -2, point.y)) {
			lua_settop(L, -2);
			return false;
		}

		values.push_back(point);
		lua_settop(L, -2);
	}
}

bool ConvertFromLua(Std::vector<wxRect> &values, int index) {
	for (lua_Integer key = 1;; key++) {
		lua_pushinteger(L, key);
		lua_gettable(L, index);

		if (lua_type(L, -1) == LUA_TNIL) {
			lua_settop(L, -2);
			return true;
		}

		wxRect rect;

		if (!ConvertFromLua(rect, -2)) {
			lua_settop(L, -2);
			return false;
		}

		values.push_back(rect);
		lua_settop(L, -2);
	}
}

// Every entry has to be a table.
bool ConvertFromLua(Std::vector<TSprite> &values, int index) {
	for (lua_Integer key = 1;; key++) {
		lua_pushinteger(L, key);
		lua_gettable(L, index);

		if (lua_type(L, -1) == LUA_TNIL) {
			lua_settop(L, -2);
			return true;
		}

		if (lua_type(L, -1) != LUA_TTABLE) {
			lua_settop(L, -2);
			return false;
		}

		TSprite sprite;

		if (!ConvertFromLua(sprite, -2)) {
			lua_settop(L, -2);
			return false;
		}

		values.push_back(sprite);
		lua_settop(L, -2);
	}
}

// Every entry has to be a number.
bool ConvertFromLua(Std::vector<int> &values, int index) {
	for (lua_Integer key = 1;; key++) {
		lua_pushinteger(L, key);
		lua_gettable(L, index);

		if (lua_type(L, -1) == LUA_TNIL) {
			lua_settop(L, -2);
			return true;
		}

		if (lua_type(L, -1) != LUA_TNUMBER) {
			lua_settop(L, -2);
			return false;
		}

		values.push_back((int)lua_tonumber(L, -1));
		lua_settop(L, -2);
	}
}

bool ConvertFromLua(Std::vector<bool> &values, int index) {
	for (lua_Integer key = 1;; key++) {
		lua_pushinteger(L, key);
		lua_gettable(L, index);

		if (lua_type(L, -1) == LUA_TNIL) {
			lua_settop(L, -2);
			return true;
		}

		if (lua_type(L, -1) != LUA_TBOOLEAN) {
			lua_settop(L, -2);
			return false;
		}

		values.push_back(lua_toboolean(L, -1) != 0);
		lua_settop(L, -2);
	}
}

// The same, without going through the metatables.
bool ConvertFromLua(Std::vector<float> &values, int index) {
	values.reserve(lua_rawlen(L, index));

	for (lua_Integer key = 1;; key++) {
		lua_pushinteger(L, key);
		lua_rawget(L, index);

		if (lua_type(L, -1) == LUA_TNIL) {
			lua_settop(L, -2);
			return true;
		}

		if (lua_type(L, -1) != LUA_TNUMBER) {
			lua_settop(L, -2);
			return false;
		}

		values.push_back((float)lua_tonumber(L, -1));
		lua_settop(L, -2);
	}
}

// Every entry has to be a string.
bool ConvertFromLua(Std::vector<TCharHolder> &values, int index) {
	for (lua_Integer key = 1;; key++) {
		lua_pushinteger(L, key);
		lua_gettable(L, index);

		if (lua_type(L, -1) == LUA_TNIL) {
			lua_settop(L, -2);
			return true;
		}

		if (lua_type(L, -1) != LUA_TSTRING) {
			lua_settop(L, -2);
			return false;
		}

		values.push_back(TCharHolder(lua_tolstring(L, -1, nullptr)));
		lua_settop(L, -2);
	}
}

bool ConvertFromLua(Std::vector<TTextLanguage> &values, int index) {
	for (lua_Integer key = 1;; key++) {
		lua_pushinteger(L, key);
		lua_gettable(L, index);

		if (lua_type(L, -1) == LUA_TNIL) {
			lua_settop(L, -2);
			return true;
		}

		TTextLanguage text;

		if (!ConvertFromLua(text, -2)) {
			lua_settop(L, -2);
			return false;
		}

		values.push_back(text);
		lua_settop(L, -2);
	}
}

// The text is run as Lua (a table constructor, "return " first is its business) and the table it gives is read
// as the sprite. The answer is always true.
bool TSprite::SetFromLuaString(const wxString &value) {
	LuaDoString(Common::String(value.mb_str()), Common::String());
	ConvertFromLua(*this, -1);
	lua_settop(L, -2);
	return true;
}

} // End of namespace Visionnaire

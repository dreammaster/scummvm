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

#include "visionnaire/vscommon/scripting/argument.h"

#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vscommon/scripting/id.h"
#include "visionnaire/vscommon/scripting/lua.h"
#include "visionnaire/vscommon/scripting/lua_conversion.h"

namespace Visionnaire {

namespace {
static const wxString *kPathPrefix = nullptr;
}  // namespace

void TArgument::Clear() {
	_value.clear();
	_type = TArgType::kNone;
}

void TArgument::SetType(TArgType type) {
	// default-initializes the new type's payload.
	switch (type) {
	case TArgType::kNone:
		_value.clear();
		break;
	case TArgType::kBool:
		_value = false;
		break;
	case TArgType::kInt:
		_value = 0;
		break;
	case TArgType::kFloat:
		_value = 0.0;
		break;
	case TArgType::kPoint:
		_value = wxPoint();
		break;
	case TArgType::kRect:
		_value = wxRect();
		break;
	case TArgType::kString:
	case TArgType::kPath:
		_value = wxString();
		break;
	case TArgType::kSprite:
		_value = TSprite();
		break;
	case TArgType::kObject:
		_value = TVisObjRef();
		break;
	case TArgType::kText:
		_value = TTextLanguage();
		break;
	case TArgType::kIntList:
		_value = Std::vector<int>();
		break;
	case TArgType::kFloatList:
		_value = Std::vector<float>();
		break;
	case TArgType::kPointList:
		_value = Std::vector<wxPoint>();
		break;
	case TArgType::kRectList:
		_value = Std::vector<wxRect>();
		break;
	case TArgType::kStringList:
	case TArgType::kPathList:
		_value = Std::vector<TCharHolder>();
		break;
	case TArgType::kSpriteList:
		_value = Std::vector<TSprite>();
		break;
	case TArgType::kObjectList:
		_value = TVList();
		break;
	case TArgType::kTextList:
		_value = Std::vector<TTextLanguage>();
		break;
	case TArgType::kAny:
	case TArgType::kFlags:
		// (not types of a value: they only say what a command takes)
		_value.clear();
		break;
	}
	_type = type;
}

void TArgument::Set(bool value) {
	_value = value;
	_type = TArgType::kBool;
}

void TArgument::Set(int value) {
	_value = value;
	_type = TArgType::kInt;
}

void TArgument::Set(double value) {
	_value = value;
	_type = TArgType::kFloat;
}

void TArgument::Set(const wxPoint &value) {
	_value = value;
	_type = TArgType::kPoint;
}

void TArgument::Set(const wxRect &value) {
	_value = value;
	_type = TArgType::kRect;
}

void TArgument::Set(const wxString &value) {
	_value = value;
	_type = TArgType::kString;
}

void TArgument::SetPath(const wxString &value) {
	_value = value.StartsWith(*kPathPrefix) ? value.Mid(8, -1) : value;
	_type = TArgType::kPath;
}

void TArgument::Set(const TSprite &value) {
	_value = value;
	_type = TArgType::kSprite;
}

void TArgument::Set(const TTextLanguage &value) {
	_value = value;
	_type = TArgType::kText;
}

void TArgument::Set(const TVisObjRef &value) {
	_value = value;
	_type = TArgType::kObject;
}

void TArgument::Set(TVisionaireObject *value) {
	_value = TVisObjRef(value);
	_type = TArgType::kObject;
}

void TArgument::Set(const TVList &value) {
	_value = value;
	_type = TArgType::kObjectList;
}

void TArgument::Set(const Std::vector<int> &value) {
	_value = value;
	_type = TArgType::kIntList;
}

void TArgument::Set(const Std::vector<float> &value) {
	_value = value;
	_type = TArgType::kFloatList;
}

void TArgument::Set(const Std::vector<wxPoint> &value) {
	_value = value;
	_type = TArgType::kPointList;
}

void TArgument::Set(const Std::vector<wxRect> &value) {
	_value = value;
	_type = TArgType::kRectList;
}

void TArgument::Set(const Std::vector<TSprite> &value) {
	_value = value;
	_type = TArgType::kSpriteList;
}

void TArgument::Set(const Std::vector<TCharHolder> &value) {
	_value = value;
	_type = TArgType::kStringList;
}

void TArgument::SetPaths(const Std::vector<TCharHolder> &value) {
	_value = value;
	_type = TArgType::kPathList;
}

void TArgument::Set(const Std::vector<TTextLanguage> &value) {
	_value = value;
	_type = TArgType::kTextList;
}

void TArgument::Add(const TVisObjRef &value) {
	if (_type != TArgType::kObjectList)
		SetType(TArgType::kObjectList);
	_value.get<TVList>().push_back(value);
}

void TArgument::Add(int value) {
	if (_type != TArgType::kIntList)
		SetType(TArgType::kIntList);
	_value.get<Std::vector<int>>().push_back(value);
}

void TArgument::Add(float value) {
	if (_type != TArgType::kFloatList)
		SetType(TArgType::kFloatList);
	_value.get<Std::vector<float>>().push_back(value);
}

void TArgument::Add(const wxPoint &value) {
	if (_type != TArgType::kPointList)
		SetType(TArgType::kPointList);
	_value.get<Std::vector<wxPoint>>().push_back(value);
}

void TArgument::Add(const wxRect &value) {
	if (_type != TArgType::kRectList)
		SetType(TArgType::kRectList);
	_value.get<Std::vector<wxRect>>().push_back(value);
}

void TArgument::Add(const TSprite &value) {
	if (_type != TArgType::kSpriteList)
		SetType(TArgType::kSpriteList);
	_value.get<Std::vector<TSprite>>().push_back(value);
}

void TArgument::Add(const wxString &value) {
	if (_type != TArgType::kStringList)
		SetType(TArgType::kStringList);
	_value.get<Std::vector<TCharHolder>>().push_back(TCharHolder(value));
}

void TArgument::AddPath(const wxString &value) {
	if (_type != TArgType::kPathList)
		SetType(TArgType::kPathList);
	wxString stripped = value.StartsWith(*kPathPrefix) ? value.Mid(8, -1) : value;
	_value.get<Std::vector<TCharHolder>>().push_back(TCharHolder(stripped));
}

bool TArgument::GetBool() const {
	return GetOr(TArgType::kBool, false);
}

int TArgument::GetInt() const {
	return GetOr(TArgType::kInt, 0);
}

float TArgument::GetFloat() const {
	return static_cast<float>(GetOr(TArgType::kFloat, 0.0));
}

const wxPoint &TArgument::GetPoint() const {
	static const wxPoint kDefault;
	return GetOr(TArgType::kPoint, kDefault);
}

const wxRect &TArgument::GetRect() const {
	static const wxRect kDefault;
	return GetOr(TArgType::kRect, kDefault);
}

const wxString &TArgument::GetString() const {
	static const wxString kDefault;
	return GetOr(TArgType::kString, kDefault);
}

const wxString &TArgument::GetPath() const {
	static const wxString kDefault;
	return GetOr(TArgType::kPath, kDefault);
}

const TSprite &TArgument::GetSprite() const {
	static const TSprite kDefault;
	return GetOr(TArgType::kSprite, kDefault);
}

const TTextLanguage &TArgument::GetText() const {
	static const TTextLanguage kDefault;
	return GetOr(TArgType::kText, kDefault);
}

TVisObjRef TArgument::GetObject() const {
	return _type == TArgType::kObject ? _value.get<TVisObjRef>() : TVisObjRef();
}

const Std::vector<int> &TArgument::GetIntList() const {
	static const Std::vector<int> kDefault;
	return GetOr(TArgType::kIntList, kDefault);
}

const Std::vector<float> &TArgument::GetFloatList() const {
	static const Std::vector<float> kDefault;
	return GetOr(TArgType::kFloatList, kDefault);
}

const Std::vector<wxPoint> &TArgument::GetPointList() const {
	static const Std::vector<wxPoint> kDefault;
	return GetOr(TArgType::kPointList, kDefault);
}

const Std::vector<wxRect> &TArgument::GetRectList() const {
	static const Std::vector<wxRect> kDefault;
	return GetOr(TArgType::kRectList, kDefault);
}

const Std::vector<TCharHolder> &TArgument::GetStringList() const {
	static const Std::vector<TCharHolder> kDefault;
	return GetOr(TArgType::kStringList, kDefault);
}

const Std::vector<TCharHolder> &TArgument::GetPathList() const {
	static const Std::vector<TCharHolder> kDefault;
	return GetOr(TArgType::kPathList, kDefault);
}

const Std::vector<TSprite> &TArgument::GetSpriteList() const {
	static const Std::vector<TSprite> kDefault;
	return GetOr(TArgType::kSpriteList, kDefault);
}

const TVList &TArgument::GetObjectList() const {
	static const TVList kDefault;
	return GetOr(TArgType::kObjectList, kDefault);
}

const Std::vector<TTextLanguage> &TArgument::GetTextList() const {
	static const Std::vector<TTextLanguage> kDefault;
	return GetOr(TArgType::kTextList, kDefault);
}

bool TArgument::ConvertToInt() {
	if (_type != TArgType::kFloat)
		return false;
	Set(static_cast<int>(_value.get<double>()));
	return true;
}

bool TArgument::ConvertToIntList() {
	if (_type == TArgType::kFloatList) {
		const auto &floats = _value.get<Std::vector<float>>();
		Std::vector<int> ints;
		ints.reserve(floats.size());
		for (float f : floats)
			ints.push_back(static_cast<int>(f));
		Set(ints);
		return true;
	}
	if (_type == TArgType::kNone) {
		Set(Std::vector<int>());
		return true;
	}
	return false;
}

bool TArgument::ConvertToObject() {
	if (_type == TArgType::kNone) {
		Set(TVisObjRef());
		return true;
	}
	if (_type != TArgType::kString)
		return false;

	const wxString &str = _value.get<wxString>();
	int a = 0, b = 0;
	sscanf(str.mb_str().c_str(), "%d,%d", &a, &b);
	if (TId(a, b) == *AnyId) {
		Set(GetLuaGame()->GetAnyObject());
		return true;
	}
	TVisObjRef found;
	if (!FindObjectByNameOrId(str, found, true))
		return false;
	Set(found);
	return true;
}

bool TArgument::ConvertToObjectList() {
	if (_type == TArgType::kNone) {
		Set(TVList());
		return true;
	}
	if (_type != TArgType::kStringList)
		return false;

	TVList result;
	for (const TCharHolder &name : _value.get<Std::vector<TCharHolder>>()) {
		TVisObjRef found;
		if (!FindObjectByNameOrId(name.GetFullPath(), found, true))
			return false;
		result.push_back(found);
	}
	Set(result);
	return true;
}

// Pushes the value on the Lua stack, as the table or the userdata that the scripts see (a sprite as the table of
// ConvertToLua(TSprite), not the userdata); nothing for no value, and nothing for a list of sprites.
void TArgument::ToLua() const {
	switch (_type) {
	case TArgType::kBool:
		lua_pushboolean(L, GetBool());
		break;
	case TArgType::kInt:
		lua_pushinteger(L, GetInt());
		break;
	case TArgType::kFloat:
		lua_pushnumber(L, _value.get<double>());
		break;
	case TArgType::kPoint:
		ConvertToLua(GetPoint());
		break;
	case TArgType::kRect:
		ConvertToLua(GetRect());
		break;
	case TArgType::kString:
	case TArgType::kPath:
		lua_pushstring(L, GetString().mb_str());
		break;
	case TArgType::kSprite:
		ConvertToLua(GetSprite());
		break;
	case TArgType::kObject:
		ConvertToLua(GetObject());
		break;
	case TArgType::kText:
		ConvertToLua(GetText());
		break;
	case TArgType::kIntList:
		ConvertToLua(GetIntList());
		break;
	case TArgType::kFloatList:
		ConvertToLua(GetFloatList());
		break;
	case TArgType::kPointList:
		ConvertToLua(GetPointList());
		break;
	case TArgType::kRectList:
		ConvertToLua(GetRectList());
		break;
	case TArgType::kStringList:
	case TArgType::kPathList:
		ConvertToLua(GetStringList());
		break;
	case TArgType::kObjectList:
		ConvertToLua(GetObjectList());
		break;
	case TArgType::kTextList:
		ConvertToLua(GetTextList());
		break;
	default:
		break;
	}
}

void initArgumentStatics() {
	kPathPrefix = new const wxString("vispath:");
}

void deinitArgumentStatics() {
	delete kPathPrefix;
	kPathPrefix = nullptr;
}

} // End of namespace Visionnaire

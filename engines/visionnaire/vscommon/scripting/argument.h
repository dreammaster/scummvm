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

#ifndef VISIONNAIRE_VSCOMMON_SCRIPTING_ARGUMENT_H
#define VISIONNAIRE_VSCOMMON_SCRIPTING_ARGUMENT_H

#include <variant>
#include <vector>

#include "visionnaire/baselib/t_char_holder.h"
#include "visionnaire/datastruct/t_sprite.h"
#include "visionnaire/baselib/t_text_language.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/datastruct/vis_obj_ref.h"

namespace Visionnaire {

class TVisionaireObject;

// Real enumerator names aren't recoverable (just raw case values); named here for the concrete C++ type each one
// carries.
enum class TArgType {
	kNone = 0,
	kBool = 1,
	kInt = 2,
	kFloat = 3,
	kPoint = 4,
	kRect = 5,
	kString = 6,
	kPath = 7,
	kSprite = 8,
	kObject = 9,      // TVisObjRef
	kText = 10,       // TTextLanguage
	kIntList = 11,
	kFloatList = 12,
	kPointList = 13,
	kRectList = 14,
	kStringList = 15,
	kPathList = 16,
	kSpriteList = 17,
	kObjectList = 18, // TVList
	kTextList = 19,
	// The type that a command asks for when it takes any value (the type is then taken from the Lua value), and
	// the `flags` table of a call (which is not converted).
	kAny = 20,
	kFlags = 21,
};

class TArgument {
public:
	TArgument() = default;

	void Clear();
	TArgType GetType() const {
		return _type;
	}
	void SetType(TArgType type);

	void Set(bool value);
	void Set(int value);
	void Set(double value);
	void Set(const wxPoint &value);
	void Set(const wxRect &value);
	void Set(const wxString &value);
	// Strips a leading "vispath:" prefix if present, keeping the rest of the path unchanged otherwise.
	void SetPath(const wxString &value);
	void Set(const TSprite &value);
	void Set(const TTextLanguage &value);
	void Set(const TVisObjRef &value);
	void Set(TVisionaireObject *value);
	void Set(const TVList &value);
	void Set(const std::vector<int> &value);
	void Set(const std::vector<float> &value);
	void Set(const std::vector<wxPoint> &value);
	void Set(const std::vector<wxRect> &value);
	void Set(const std::vector<TSprite> &value);
	void Set(const std::vector<TCharHolder> &value);
	void SetPaths(const std::vector<TCharHolder> &value);
	void Set(const std::vector<TTextLanguage> &value);

	void Add(const TVisObjRef &value);
	void Add(int value);
	void Add(float value);
	void Add(const wxPoint &value);
	void Add(const wxRect &value);
	void Add(const TSprite &value);
	void Add(const wxString &value);
	void AddPath(const wxString &value);

	bool GetBool() const;
	int GetInt() const;
	float GetFloat() const;
	const wxPoint &GetPoint() const;
	const wxRect &GetRect() const;
	const wxString &GetString() const;
	const wxString &GetPath() const;
	const TSprite &GetSprite() const;
	const TTextLanguage &GetText() const;
	TVisObjRef GetObject() const;
	const std::vector<int> &GetIntList() const;
	const std::vector<float> &GetFloatList() const;
	const std::vector<wxPoint> &GetPointList() const;
	const std::vector<wxRect> &GetRectList() const;
	const std::vector<TCharHolder> &GetStringList() const;
	const std::vector<TCharHolder> &GetPathList() const;
	const std::vector<TSprite> &GetSpriteList() const;
	const TVList &GetObjectList() const;
	const std::vector<TTextLanguage> &GetTextList() const;

	// Only succeeds (returns true) when currently kFloat, converting in place to kInt; otherwise leaves this
	// unchanged and returns false.
	bool ConvertToInt();
	// Only succeeds when currently kFloatList (converting each element to int) or kNone (becoming an empty
	// kIntList); otherwise leaves this unchanged and returns false.
	bool ConvertToIntList();
	// Resolves the current value to a game-data object reference, converting in place to kObject.
	bool ConvertToObject();
	// A kStringList resolves each entry via FindObjectByNameOrId() into a new kObjectList, failing (unchanged)
	// if any entry doesn't resolve; kNone or an empty kObjectList becomes an empty kObjectList; any other type
	// fails.
	bool ConvertToObjectList();

	void ToLua() const;
	void CopyTo(TArgument &dest) const {
		dest._type = _type;
		dest._value = _value;
	}

private:
	using Payload = std::variant<std::monostate, bool, int, double, wxPoint, wxRect, wxString, TSprite, TVisObjRef,
	      TTextLanguage, std::vector<int>, std::vector<float>, std::vector<wxPoint>,
	      std::vector<wxRect>, std::vector<TCharHolder>, std::vector<TSprite>, TVList,
	      std::vector<TTextLanguage>>;

	template<typename T>
	const T &GetOr(TArgType type, const T &defaultValue) const {
		return _type == type ? std::get<T>(_value) : defaultValue;
	}

	TArgType _type = TArgType::kNone;
	Payload _value;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_SCRIPTING_ARGUMENT_H

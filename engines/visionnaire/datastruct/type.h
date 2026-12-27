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

#ifndef VISIONNAIRE_DATASTRUCT_TYPE_H
#define VISIONNAIRE_DATASTRUCT_TYPE_H

#include "common/std/vector.h"
#include "visionnaire/datastruct/vis_enums.h"

namespace Visionnaire {

// The 21 kinds of value a field can hold (0-18 as in Deponia 1, 20 is new in Night of the Rabbit).
enum class eTypeData : int {
	kBool = 0,
	kInt = 1,
	kString = 2,
	kPath = 3,
	kFloat = 4,
	kUnused5 = 5,
	kRectList = 6,
	kSpriteList = 7,
	kPointList = 8,
	kStringList = 9,
	kIntList = 10,
	kPathList = 11,
	kFloatList = 12,
	kPoint = 13,
	kRect = 14,
	kSprite = 15,
	kLink = 16,
	kLinkList = 17,
	kTextList = 18,
	kUnused19 = 19,   // (size 0 in TData::GetDataSize, like kUnused5)
	kBoolList = 20    // (new in Night of the Rabbit: a Std::vector<bool>, 0x28 bytes; used by ConditionConditionsNegate)
};

class TTypeData {
public:
	// A link field: `link` is the table it points into.
	TTypeData(int description, eTypeData type, eVisionaireTable link, int versionIn, int versionOut);
	// A plain value field (link = -2).
	TTypeData(int description, eTypeData type, int versionIn, int versionOut);
	// A field with its own savegame version range. In 5.3 it can be a link too (the last
	// argument, default -2: not a link; 5.0.3 had no such argument and asserted that a
	// savegame-only field has versionIn <= 1 and an open versionOut).
	TTypeData(int description, eTypeData type, eSaveGame savegame, int versionIn, int versionOut,
	          int saveVersionIn, int saveVersionOut, eVisionaireTable link = static_cast<eVisionaireTable>(-2));
	TTypeData(const TTypeData &other) = default;
	TTypeData &operator=(const TTypeData &other) = default;
	~TTypeData() = default;

	int GetDescription() const {
		return _description;
	}
	eTypeData GetType() const {
		return _type;
	}
	int GetTypeLink() const {
		return _link;
	}
	bool IsTempType() const {
		return _isTemp;
	}
	bool IsInFile() const {
		return _inFile;
	}
	int GetOffset() const {
		return _offset;
	}
	// Savegame fields (type 1) fit a savegame request, game fields (type 0) fit a game-data request, and "both"
	// fields (type 2) fit either.
	bool IsFittingSaveGameType(bool forSaveGame) const {
		int type = static_cast<int>(_saveGameType);
		return forSaveGame ? (type == 1 || type == 2) : (type == 0 || type == 2);
	}
	eSaveGame GetSaveGameType() const {
		return _saveGameType;
	}
	int GetVersionIn() const {
		return _versionIn;
	}
	int GetVersionOut() const {
		return _versionOut;
	}
	int GetVersionSaveGameIn() const {
		return _saveVersionIn;
	}
	int GetVersionSaveGameOut() const {
		return _saveVersionOut;
	}
	// Two fields are the same field if they have the same data type and field id.
	bool operator==(const TTypeData &other) const {
		return _type == other._type && _description == other._description;
	}

	// Set by TTypeGroup::AddType() as it lays the record's storage out.
	void SetOffset(int offset) {
		_offset = offset;
	}
	void SetTemp(bool temp) {
		_isTemp = temp;
	}
	void SetInFile(bool inFile) {
		_inFile = inFile;
	}

private:
	int _description;
	int _link = -2;
	eTypeData _type;
	int _versionIn;
	int _versionOut;
	int _saveVersionIn = -1;
	int _saveVersionOut = -1;
	eSaveGame _saveGameType = eSaveGame::kValue0;
	int _offset = 0;
	bool _isTemp = false;
	bool _inFile = false;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_TYPE_H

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

#ifndef VISIONNAIRE_DATASTRUCT_TYPE_GRP_H
#define VISIONNAIRE_DATASTRUCT_TYPE_GRP_H

#include "common/std/vector.h"
#include "visionnaire/datastruct/type.h"
#include "visionnaire/datastruct/vis_enums.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TVedFile;
class TVisionaireObject;

struct TLookupEntry {
	int typeElement = 0;
	int index = 0;
	bool valid = false;
};

struct TLookupTable {
	TLookupEntry *pEntries = nullptr;
	int numEntries = 0;
};

extern TLookupTable g_lookupTable;

class TTypeGroup {
public:
	typedef void (*CreateFunction)(TVisionaireObject *);
	typedef wxString (*NameFunction)(const TVisionaireObject *);

	TTypeGroup(int description, eVisionaireTable table, int versionIn, int versionOut);
	TTypeGroup(int description, eVisionaireTable table, eSaveGame saveGameType, int versionIn, int versionOut,
	           int saveVersionIn, int saveVersionOut);
	TTypeGroup(const TTypeGroup &other);
	TTypeGroup &operator=(const TTypeGroup &other);
	~TTypeGroup();

	void SetCreate(CreateFunction create) {
		_onCreate = create;
	}
	void SetInit(CreateFunction init) {
		_onInit = init;
	}
	void SetNameInList(NameFunction name) {
		_nameInList = name;
	}
	// Run the matching callback on a record, if one is set.
	void OnCreate(TVisionaireObject *object) const;
	void OnInit(TVisionaireObject *object) const;
	// Fills `outName` from the list-name callback; false if there is none.
	bool GetNameInList(const TVisionaireObject *object, wxString &outName) const;

	// Frees every field and starts the group over for the file-version range
	// [versionLow, versionHigh]; storage sizes and the scrambled flag reset.
	void ClearTypes(int versionLow, int versionHigh);
	// Adds a field if its version range suits the current one, laying out
	// its storage (see the .cpp for the exact rules) and registering it in
	// g_lookupTable.
	void AddType(const TTypeData &type);
	// Rebuilds the "needed" list - the stored (and optionally non-temporary,
	// optionally link-only) fields that fit a savegame or game-data request.
	void SetupNeededTypes(bool forSaveGame, bool linkTypesOnly, bool skipTemp);
	// Deterministically shuffles the field order using `seed` (once only),
	// keeping g_lookupTable in step - used to hide the file layout.
	void SetScrambled(int seed);

	const Std::vector<TTypeData *> &GetTypes() const {
		return _types;
	}
	const Std::vector<TTypeData *> &GetNeededTypes() const {
		return _neededTypes;
	}
	eVisionaireTable GetTypeElement() const {
		return static_cast<eVisionaireTable>(_table);
	}
	int GetDescription() const {
		return _description;
	}
	int GetVersionIn() const {
		return _versionIn;
	}
	int GetVersionOut() const {
		return _versionOut;
	}
	eSaveGame GetSaveGameType() const {
		return _saveGameType;
	}
	int GetSizeData() const {
		return _sizeData;
	}
	int GetSizeTempData() const {
		return _sizeTempData;
	}
	bool IsFittingSaveGameType(bool forSaveGame) const;
	bool AppliesToFileVersion(const TVedFile &file) const;

	// Field lookup by description id.
	const TTypeData &GetTypeData(int description) const;
	TTypeData *GetTypeDataPtr(int description) const;
	eTypeData GetType(int description, bool logMissing) const;
	int GetTypeLink(int description) const;

private:
	Std::vector<TTypeData *> _types;
	Std::vector<TTypeData *> _neededTypes;
	int _sizeData = 0;
	int _sizeTempData = 0;
	int _versionLow = 0;
	int _versionHigh = 0;
	int _table;
	eSaveGame _saveGameType = eSaveGame::kValue2;
	int _description;
	int _versionIn;
	int _versionOut;
	int _saveVersionIn = -1;
	int _saveVersionOut = -1;
	CreateFunction _onCreate = nullptr;
	CreateFunction _onInit = nullptr;
	NameFunction _nameInList = nullptr;
	bool _scrambled = false;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_TYPE_GRP_H

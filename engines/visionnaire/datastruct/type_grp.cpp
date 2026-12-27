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

#include "visionnaire/datastruct/type_grp.h"

#include "visionnaire/datastruct/data.h"
#include "visionnaire/datastruct/ved_file.h"
#include "visionnaire/utils/diagnostics.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/datastruct/typegrp.cpp";

TLookupTable g_lookupTable;

TTypeGroup::TTypeGroup(int description, eVisionaireTable table, int versionIn, int versionOut)
	: _table(static_cast<int>(table)), _description(description), _versionIn(versionIn),
	  _versionOut(versionOut) {
}

TTypeGroup::TTypeGroup(int description, eVisionaireTable table, eSaveGame saveGameType, int versionIn,
                       int versionOut, int saveVersionIn, int saveVersionOut)
	: _table(static_cast<int>(table)), _saveGameType(saveGameType), _description(description),
	  _versionIn(versionIn), _versionOut(versionOut), _saveVersionIn(saveVersionIn),
	  _saveVersionOut(saveVersionOut) {
}

TTypeGroup::TTypeGroup(const TTypeGroup &/*other*/) : _table(0), _description(0), _versionIn(0), _versionOut(0) {
	x_assert(false, "false", kSourceFile, 0xC6);
}

TTypeGroup &TTypeGroup::operator=(const TTypeGroup &/*other*/) {
	x_assert(false, "false", kSourceFile, 0xC6);
	return *this;
}

TTypeGroup::~TTypeGroup() {
	for (TTypeData *type : _types)
		delete type;
}

void TTypeGroup::OnCreate(TVisionaireObject *object) const {
	if (_onCreate)
		_onCreate(object);
}

void TTypeGroup::OnInit(TVisionaireObject *object) const {
	if (_onInit)
		_onInit(object);
}

bool TTypeGroup::GetNameInList(const TVisionaireObject *object, wxString &outName) const {
	if (!_nameInList)
		return false;
	outName = _nameInList(object);
	return true;
}

void TTypeGroup::ClearTypes(int versionLow, int versionHigh) {
	for (TTypeData *type : _types)
		delete type;
	_types.clear();
	_versionLow = versionLow;
	_versionHigh = versionHigh;
	_sizeData = 0;
	_sizeTempData = 0;
	_scrambled = false;
}

bool TTypeGroup::IsFittingSaveGameType(bool forSaveGame) const {
	int type = static_cast<int>(_saveGameType);
	return forSaveGame ? (type == 1 || type == 2) : (type == 0 || type == 2);
}

bool TTypeGroup::AppliesToFileVersion(const TVedFile &file) const {
	bool isSaveGame = file.IsSaveGame();
	if (!IsFittingSaveGameType(isSaveGame))
		return false;
	return isSaveGame ? file.GetVersionOk(_saveVersionIn, _saveVersionOut)
	                  : file.GetVersionOk(_versionIn, _versionOut);
}

void TTypeGroup::AddType(const TTypeData &typeData) {
	TTypeData data(typeData);
	int versionIn = data.GetVersionIn();
	int versionOut = data.GetVersionOut();

	if (static_cast<int>(data.GetSaveGameType()) == 1) {
		versionIn = data.GetVersionSaveGameIn();
		versionOut = data.GetVersionSaveGameOut();
	} else if (static_cast<int>(data.GetSaveGameType()) == 2) {
		if (versionIn != -1 && (data.GetVersionSaveGameIn() == -1 || versionIn < data.GetVersionSaveGameIn()))
			versionIn = data.GetVersionSaveGameIn();
		if (versionOut != -1 && (data.GetVersionSaveGameOut() == -1 || versionOut < data.GetVersionSaveGameOut()))
			versionOut = data.GetVersionSaveGameOut();
	}

	// The high end of the range decides when the low end doesn't settle it.
	bool fitsHighEnd = versionIn <= _versionHigh && (versionOut > _versionHigh || versionOut == -1);
	bool add;
	if (versionIn <= _versionLow && (versionOut > _versionLow || versionOut == -1))
		add = true;
	else
		add = fitsHighEnd;
	if (!add)
		return;

	x_assert(g_lookupTable.pEntries != nullptr, "g_lookupTable.pEntries != NULL", kSourceFile, 0x9C);
	if (!g_lookupTable.pEntries)
		return;

	TLookupEntry &entry = g_lookupTable.pEntries[data.GetDescription()];
	entry.index = static_cast<int>(_types.size());
	entry.valid = true;
	entry.typeElement = _table;

	if (versionOut <= _versionHigh && versionOut != -1) {
		data.SetOffset(_sizeTempData);
		data.SetTemp(true);
		data.SetInFile(true);
		_sizeTempData += TData::GetDataSize(data.GetType());
	} else {
		bool inFile = versionIn <= _versionLow && (versionOut > _versionLow || versionOut == -1);
		data.SetOffset(_sizeData);
		data.SetTemp(false);
		data.SetInFile(inFile);
		_sizeData += TData::GetDataSize(data.GetType());
	}
	_types.push_back(new TTypeData(data));
}

void TTypeGroup::SetupNeededTypes(bool forSaveGame, bool linkTypesOnly, bool skipTemp) {
	_neededTypes.clear();
	if (!IsFittingSaveGameType(forSaveGame))
		return;

	for (TTypeData *type : _types) {
		if (linkTypesOnly && type->GetType() != eTypeData::kLink && type->GetType() != eTypeData::kLinkList)
			continue;
		if (!type->IsFittingSaveGameType(forSaveGame) || !type->IsInFile())
			continue;
		if (skipTemp && type->IsTempType())
			continue;
		_neededTypes.push_back(type);
	}
}

// Each field's description plus the seed picks a partner slot in 1..n-1; where that slot is later than the
// field's own, the two fields swap places (and their lookup entries' indices follow).
void TTypeGroup::SetScrambled(int seed) {
	if (!_scrambled && _types.size() > 1) {
		for (int i = 0; i < static_cast<int>(_types.size()); i++) {
			int count = static_cast<int>(_types.size());
			int partner = (_types[i]->GetDescription() + seed) % (count - 1) + 1;
			if (partner > i && count > partner) {
				TTypeData *first = _types[i];
				TTypeData *second = _types[partner];
				g_lookupTable.pEntries[first->GetDescription()].index = partner;
				g_lookupTable.pEntries[second->GetDescription()].index = i;
				_types[i] = second;
				_types[partner] = first;
			}
		}
	}
	_scrambled = true;
}

// `descr`'s lookup entry must be in range (the original asserts; a missing/foreign entry logs "T" - the
// original's own, unexplained message text - and returns the shared placeholder).
const TTypeData &TTypeGroup::GetTypeData(int description) const {
	static const TTypeData noType(-1, static_cast<eTypeData>(-1), 0, 0);

	x_assert(description >= 0 && description < g_lookupTable.numEntries,
	         "descr >= 0 && descr < g_lookupTable.numEntries", kSourceFile, 0x131);
	if (description >= 0 && description < g_lookupTable.numEntries) {
		const TLookupEntry &entry = g_lookupTable.pEntries[description];
		if (entry.valid && entry.typeElement == _table)
			return *_types[entry.index];
	}

	x_assert(false, "false", kSourceFile, 0x13A);
	if (wxLog::loglevel > 0)
		wxLog::logexpanded(L"T");
	return noType;
}

TTypeData *TTypeGroup::GetTypeDataPtr(int description) const {
	if (description < 0 || description >= g_lookupTable.numEntries)
		return nullptr;
	const TLookupEntry &entry = g_lookupTable.pEntries[description];
	if (!entry.valid || entry.typeElement != _table)
		return nullptr;
	return _types[entry.index];
}

eTypeData TTypeGroup::GetType(int description, bool logMissing) const {
	x_assert(description >= 0 && description < g_lookupTable.numEntries,
	         "descr >= 0 && descr < g_lookupTable.numEntries", kSourceFile, 0x153);
	if (description >= 0 && description < g_lookupTable.numEntries) {
		const TLookupEntry &entry = g_lookupTable.pEntries[description];
		if (entry.valid && entry.typeElement == _table)
			return _types[entry.index]->GetType();
	}

	if (logMissing) {
		if (wxLog::loglevel > 0)
			wxLog::logexpanded(L"T");
		x_assert(false, "false", kSourceFile, 0x15E);
	}
	return static_cast<eTypeData>(-1);
}

// Linear search by description.
int TTypeGroup::GetTypeLink(int description) const {
	for (const TTypeData *type : _types) {
		if (type->GetDescription() == description)
			return type->GetTypeLink();
	}
	return -2;
}

} // End of namespace Visionnaire

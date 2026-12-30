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

#include "visionnaire/datastruct/visionaire.h"

#include "visionnaire/baselib/sort.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/utils/event_handler.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/datastruct/load_save_progress_event.h"
#include "visionnaire/baselib/t_xml_names.h"
#include "visionnaire/datastruct/xml_project_reader.h"
#include "visionnaire/baselib/xml_writer.h"
#include "visionnaire/datastruct/link.h"
#include "visionnaire/baselib/t_composed_file_manager.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/datastruct/table.h"
#include "visionnaire/datastruct/ved_file.h"
#include "visionnaire/datastruct/visionaire_object.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/datastruct/visionaire.cpp";

bool TVisionaire::IsVisPlayerMode = false;
int TVisionaire::ActiveInstances = 0;
wxString *TVisionaire::s_tableNameInvalid = nullptr;

static int s_newGameId = 0;

static bool isEmptyId(const TId &id) {
	return id.getId() == -1 && id.getTable() == 0xFF;
}

// The link table's order: by target, then owner, then field.
static bool linkRefLess(const TLinkRef &a, const TLinkRef &b) {
	if (a.to.getTable() != b.to.getTable())
		return (signed char)a.to.getTable() < (signed char)b.to.getTable();
	if (a.to.getId() != b.to.getId())
		return a.to.getId() < b.to.getId();
	if (a.from.getTable() != b.from.getTable())
		return (signed char)a.from.getTable() < (signed char)b.from.getTable();
	if (a.from.getId() != b.from.getId())
		return a.from.getId() < b.from.getId();
	return a.field < b.field;
}

// The place of the first link that is not before `ref`.
static Std::vector<TLinkRef>::iterator findLink(Std::vector<TLinkRef> &links, const TLinkRef &ref) {
	size_t low = 0;
	size_t high = links.size();

	while (low < high) {
		const size_t middle = (low + high) / 2;

		if (linkRefLess(links[middle], ref))
			low = middle + 1;
		else
			high = middle;
	}
	return links.begin() + low;
}

TVisionaire::TVisionaire(const TTypeGroup &gameTypeGroup, int version)
	: _gameId(s_newGameId++), _version(version), _projectType(-1), _revision(-1), _linksCount(-1),
	  _hasIdMapping(false), _modified(false), _shuttingDown(false), _destroying(false), _mainObject(nullptr),
	  _gameTypeGroup(&gameTypeGroup), _emptyObject(nullptr), _anyObject(nullptr), _poolSize(0) {
	ActiveInstances++;
	_emptyObject = new TVisionaireObject(this);
	_anyObject = new TVisionaireObject(true, this);
}

TVisionaire::~TVisionaire() {
	_destroying = true;
	ActiveInstances--;
	Clear();
	_shuttingDown = true;

	for (TTable *table : _tableList)
		delete table;
	_tableList.clear();
	_tables.clear();
	for (TTableNamesEntry *names : _tableNames)
		delete names;
	_tableNames.clear();

	if (_mainObject) {
		_mainObject->Remove(false, true);
		_mainObject = nullptr;
	}
	if (_emptyObject) {
		_emptyObject->Remove(false, true);
		_emptyObject = nullptr;
	}
	if (_anyObject) {
		_anyObject->Remove(false, true);
		_anyObject = nullptr;
	}
}

void TVisionaire::CleanUp() {
	TXMLNames::CleanUp();
	delete[] g_lookupTable.pEntries;
	g_lookupTable.pEntries = nullptr;
}

void TVisionaire::Clear() {
	_shuttingDown = true;
	x_assert(_mappedIds.empty(), "MappedIds.empty()", kSourceFile, 0x74);
	x_assert(_tempParentLinks.empty(), "TempParentLinkRefs.empty()", kSourceFile, 0x75);

	if (_mainObject && _mainObject->GetData()) {
		TTypeGroup *group = _mainObject->GetData()->GetTypeGroupPtrNonConst();
		if (group) {
			group->SetupNeededTypes(false, false, false);
			_mainObject->GetData()->Clear();
		}
	}

	for (TTable *table : _tableList) {
		TTypeGroup *group = table->GetTypeGroup();
		if (group) {
			group->SetupNeededTypes(false, false, false);
			table->Clear();
		}
	}

	_links.clear();
	_shuttingDown = false;
}

bool TVisionaire::NewGame() {
	if (!_mainObject)
		_mainObject = new TVisionaireObject(1, 1, -1, this, _gameTypeGroup, false);

	Clear();
	_path = wxFileName();
	_modified = false;
	return true;
}

TVisObjRef TVisionaire::GetGame() const {
	x_assert(_mainObject != nullptr, "MainObject != NULL", kSourceFile, 0x99);
	return TVisObjRef(*_mainObject);
}

TVisObjRef TVisionaire::GetEmptyObject() const {
	return TVisObjRef(_emptyObject);
}

TVisObjRef TVisionaire::GetAnyObject() const {
	x_assert(_anyObject != nullptr, "AnyObject != NULL", kSourceFile, 0xA9);
	return TVisObjRef(_anyObject);
}

// The table a TId's table byte (a signed number) names, or -1.
int TVisionaire::tableIndex(const TId &id) const {
	int index = (signed char)id.getTable();
	if (index < 0 || index >= (int)_tables.size())
		return -1;
	return index;
}

void TVisionaire::CreateTables(int count) {
	_tables.clear();
	_tables.resize(count, nullptr);
	_tableList.clear();
	for (TTableNamesEntry *names : _tableNames)
		delete names;
	_tableNames.clear();
	_tableNames.resize(count, nullptr);
}

bool TVisionaire::AddTable(int description, int identifier, const wxString &visName, const wxString &singular,
                           const wxString &plural, const TTypeGroup &typeGroup, int activeLinkField, bool flag) {
	x_assert(identifier < (int)_tables.size(), "identifier < (int) Tables.size()", kSourceFile, 0x504);
	if (identifier < 0 || identifier >= (int)_tables.size())
		return false;

	if (_tables[identifier]) {
		x_assert(false, "false", kSourceFile, 0x508);
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("TVisionaire::AddTable: table %s (id: %d) already exists", visName.mb_str().c_str(),
			                   identifier);
		return false;
	}

	TTable *table = new TTable(this, description, identifier, visName, _gameId,
	                           const_cast<TTypeGroup *>(&typeGroup), activeLinkField, flag);
	_tables[identifier] = table;
	_tableList.push_back(table);

	_visNameIds[visName.ToU32String()] = identifier;
	_singularIds[singular.ToU32String()] = identifier;
	_pluralIds[plural.ToU32String()] = identifier;

	TTableNamesEntry *names = new TTableNamesEntry;
	names->visName = visName;
	names->singular = singular;
	names->plural = plural;
	delete _tableNames[identifier];
	_tableNames[identifier] = names;
	return true;
}

bool TVisionaire::GetTable(int identifier, TTable **outTable) const {
	if (identifier < 0 || identifier >= (int)_tables.size())
		return false;
	*outTable = _tables[identifier];
	return true;
}

bool TVisionaire::GetTableConst(int identifier, const TTable **outTable) const {
	if (identifier < 0 || identifier >= (int)_tables.size())
		return false;
	*outTable = _tables[identifier];
	return true;
}

const TTypeGroup *TVisionaire::GetTypeGroup(int identifier, int &description) const {
	const TTypeGroup *group = nullptr;

	if (identifier >= 0 && identifier < (int)_tables.size() && _tables[identifier] &&
	    _tables[identifier]->GetTypeGroup(description, &group))
		return group;

	if (wxLog::loglevel >= 0)
		wxLog::logexpanded("TVisionaire::GetTypeGroup: no table %d", identifier);
	return group;
}

void TVisionaire::CompleteTables() const {
	for (const TTable *table : _tables)
		x_assert(table != nullptr, "*node != NULL", kSourceFile, 0x53A);
	for (const TTable *table : _tableList)
		x_assert(table != nullptr, "*node != NULL", kSourceFile, 0x53E);
}

const wxString &TVisionaire::GetVisTableName(int identifier, bool warn) const {
	static const wxString game("Game");

	if (identifier == -1)
		return game;
	if (identifier >= 0 && identifier < (int)_tableNames.size() && _tableNames[identifier])
		return _tableNames[identifier]->visName;

	if (warn && wxLog::loglevel > 0)
		wxLog::logexpanded("TVisionaire::GetVisTableName: invalid table %d", identifier);
	x_assert(false, "false", kSourceFile, 0x48B);
	return *s_tableNameInvalid;
}

const wxString &TVisionaire::GetTableNameSingular(int identifier, bool warn) const {
	static const wxString game("Game");

	if (identifier == -1)
		return game;
	if (identifier >= 0 && identifier < (int)_tableNames.size() && _tableNames[identifier])
		return _tableNames[identifier]->singular;

	if (warn && wxLog::loglevel > 0)
		wxLog::logexpanded("TVisionaire::GetTableNameSingular: invalid table %d", identifier);
	x_assert(false, "false", kSourceFile, 0x48B);
	return *s_tableNameInvalid;
}

const wxString &TVisionaire::GetTableNamePlural(int identifier, bool warn) const {
	static const wxString game("Game");

	if (identifier == -1)
		return game;
	if (identifier >= 0 && identifier < (int)_tableNames.size() && _tableNames[identifier])
		return _tableNames[identifier]->plural;

	if (warn && wxLog::loglevel > 0)
		wxLog::logexpanded("TVisionaire::GetTableNamePlural: invalid table %d", identifier);
	x_assert(false, "false", kSourceFile, 0x48B);
	return *s_tableNameInvalid;
}

static int lookupTableName(const Std::unordered_map<Common::U32String, int> &ids, const wxString &name, bool warn) {
	if (name.Cmp(wxString("Game")) == 0)
		return -1;

	auto it = ids.find(name.ToU32String());
	if (it != ids.end())
		return it->_value;

	if (warn && wxLog::loglevel > 0)
		wxLog::logexpanded("TVisionaire: no table named %s", name.mb_str().c_str());
	return -2;
}

int TVisionaire::GetTableIdentifierByVisName(const wxString &name, bool warn) const {
	return lookupTableName(_visNameIds, name, warn);
}

int TVisionaire::GetTableIdentifierBySingularName(const wxString &name, bool warn) const {
	return lookupTableName(_singularIds, name, warn);
}

int TVisionaire::GetTableIdentifierByPluralName(const wxString &name, bool warn) const {
	return lookupTableName(_pluralIds, name, warn);
}

int TVisionaire::GetTableIdentifierByDescription(int description, bool warn) const {
	for (const TTable *table : _tableList) {
		if (table->GetDescription() == description)
			return table->GetIdentifier();
	}

	if (warn && wxLog::loglevel > 0)
		wxLog::logexpanded("TVisionaire: no table with description %d", description);
	return -2;
}

TVisionaireObject *TVisionaire::GetObjectById(const TId &id) const {
	if (_mainObject && id == _mainObject->GetTId())
		return _mainObject;

	int index = tableIndex(id);
	if (index < 0 || !_tables[index])
		return nullptr;
	return _tables[index]->GetObject(id);
}

bool TVisionaire::GetObjectById(const TId &id, TVisObjRef &out, bool warn) const {
	if (_mainObject && id == _mainObject->GetTId()) {
		out = TVisObjRef(*_mainObject);
		return true;
	}

	int index = tableIndex(id);
	if (index < 0 || !_tables[index])
		return false;
	return _tables[index]->GetObject(id, out, !warn);
}

bool TVisionaire::GetObjectByName(const wxString &name, int table, TVisObjRef &out) {
	if (table < 0 || table >= (int)_tables.size() || !_tables[table])
		return false;
	return _tables[table]->GetByName(name, out);
}

TVisObjRef TVisionaire::CreateObject(int table, TVisObjRef &parent, int field) {
	if (table < 0 || table >= (int)_tables.size() || !_tables[table])
		return TVisObjRef();

	_modified = true;
	return TVisObjRef(_tables[table]->CreateObject(parent.GetObjectPointer(), field, true));
}

TVisionaireObject *TVisionaire::CreateObjectWithId(int table, const TId &id, int order) {
	if (table < 0 || table >= (int)_tables.size() || !_tables[table])
		return nullptr;
	return _tables[table]->CreateObjectWithId(id, order);
}

// Makes a copy, with the same id, of an object of another project and hangs it under its parent.
TVisObjRef TVisionaire::CloneObject(const TVisObjRef &source, bool /*flag*/) {
	if (source.IsEmpty()) {
		x_assert(false, "false", kSourceFile, 0x101);
		return TVisObjRef();
	}

	TVisionaireObject *original = source.GetObjectPointer();
	TId id(PackVisId(source.GetId()), source.GetId()[3]);
	int index = tableIndex(id);
	if (index < 0 || !_tables[index]) {
		x_assert(false, "false", kSourceFile, 0x11C);
		return TVisObjRef();
	}

	TVisionaireObject *copy = _tables[index]->CreateObjectWithId(id, original->GetOrder());
	if (!copy)
		return TVisObjRef();

	copy->SetParent(original->GetParentId(), original->GetParentField());
	copy->GetData()->CopyContent(*original->GetData(), true, nullptr);
	copy->SetName(source.GetName());

	TVisionaireObject *parent = GetObjectById(copy->GetParentId());
	if (parent && parent->GetData() && !(_mainObject && copy->GetParentId() == _mainObject->GetTId())) {
		TId copyId = copy->GetTId();
		parent->GetData()->SetParentLink(copy->GetParentField(), copyId, false);
	}
	return TVisObjRef(copy);
}

// Copies an object, its content and (recursively) its children under a new parent.
TVisionaireObject *TVisionaire::CopyObject(const TVisionaireObject *source, TVisionaireObject *parent, int field,
                                           bool /*flag*/) {
	x_assert(source != nullptr && parent != nullptr, "srcObject != NULL && parent != NULL", kSourceFile, 0x134);
	if (!source || !parent)
		return nullptr;

	int index = tableIndex(source->GetTId());
	if (index < 0 || !_tables[index])
		return nullptr;

	TVisionaireObject *copy = _tables[index]->CreateObject(parent, field, false);
	copy->SetOrder(source->GetOrder());
	copy->CopyContent(source, true, nullptr);

	TVList children;
	source->GetChildren(children);
	for (TVisionaireObject *child : children)
		CopyObject(child, copy, child->GetParentField(), false);
	return copy;
}

TVisObjRef TVisionaire::CopyObject(const TVisObjRef &source, TVisObjRef &parent, int field) {
	if (source.IsEmpty())
		return TVisObjRef();
	return TVisObjRef(CopyObject(source.GetObjectPointer(), parent.GetObjectPointer(), field, false));
}

TVisObjRef TVisionaire::CreateActiveObject(int table, const TVisObjRef &source) {
	if (table < 0 || table >= (int)_tables.size() || !_tables[table])
		return TVisObjRef();
	const uint8 *id = source.GetId();
	return TVisObjRef(_tables[table]->CreateActiveObject(TId(PackVisId(id), id[3])));
}

TVisObjRef TVisionaire::GetActiveObject(int table, const TId &id) {
	if (table < 0 || table >= (int)_tables.size() || !_tables[table])
		return TVisObjRef();
	return TVisObjRef(_tables[table]->GetActiveObject(id));
}

void TVisionaire::ResetActiveData() {
	for (TTable *table : _tableList)
		table->ResetActiveData();
}

void TVisionaire::ResetActiveData(eVisionaireTable table) {
	int index = (int)table;
	if (index < 0 || index >= (int)_tables.size() || !_tables[index]) {
		x_assert(false, "false", kSourceFile, 0x16A);
		return;
	}
	_tables[index]->ResetActiveData();
}

bool TVisionaire::RemoveObjectWithoutChildren(TVisObjRef &object) {
	uint8 const *idBytes = object.GetId();
	int index = (signed char)idBytes[3];
	if (index >= 0 && index < (int)_tables.size() && _tables[index] && object.GetObjectPointer())
		return _tables[index]->RemoveObject(object.GetObjectPointer());

	x_assert(false, "false", kSourceFile, 0x185);
	return false;
}

// The children (through parent links) go first, then the object leaves its table.
bool TVisionaire::RemoveObjectByParent(TVisionaireObject *object) {
	x_assert(object != nullptr, "obj != NULL", kSourceFile, 0x1AB);
	if (!object)
		return false;

	if (object->GetData()) {
		for (const TTypeData *type : object->GetData()->GetTypeGroupPtr()->GetTypes()) {
			int field = type->GetDescription();

			if (type->GetType() == eTypeData::kLink) {
				const TLink &link = GetRefLink(object->GetValue(field, eTypeData::kLink));
				if (!link.IsParentLink() || isEmptyId(link.GetId()))
					continue;

				TVisionaireObject *child = GetObjectById(link.GetId());
				if (child)
					RemoveObject(child);
			} else if (type->GetType() == eTypeData::kLinkList) {
				Std::vector<TLink> links = GetRefLinks(object->GetValue(field, eTypeData::kLinkList));
				for (const TLink &link : links) {
					if (!link.IsParentLink() || isEmptyId(link.GetId()))
						continue;

					TVisionaireObject *child = GetObjectById(link.GetId());
					if (child)
						RemoveObject(child);
				}
			}
		}
	}

	int index = tableIndex(object->GetTId());
	if (index < 0 || !_tables[index]) {
		x_assert(false, "false", kSourceFile, 0x1C8);
		return false;
	}
	return _tables[index]->RemoveObject(object);
}

// An object with a parent is removed by removing the parent's link to it (which removes it); one without by
// RemoveObjectByParent().
bool TVisionaire::RemoveObject(TVisionaireObject *object) {
	x_assert(object != nullptr, "obj != NULL", kSourceFile, 0x18B);
	if (!object || object->IsEmpty() || _shuttingDown)
		return false;

	_modified = true;
	TVisionaireObject *parent = object->GetParent();
	if (parent && !parent->IsEmpty())
		return parent->GetData()->RemoveLink(object->GetParentField(), object->GetTId(), false);

	if (object->GetTId().getTable() == 0xFF)
		return false;
	if (tableIndex(object->GetTId()) < 0) {
		x_assert(false, "false", kSourceFile, 0x19D);
		return false;
	}
	return RemoveObjectByParent(object);
}

bool TVisionaire::RemoveParentLinkedObject(const TLink &link) {
	if (!link.IsParentLink() || isEmptyId(link.GetId()))
		return false;

	TVisionaireObject *object = GetObjectById(link.GetId());
	if (!object)
		return false;
	return RemoveObject(object);
}

bool TVisionaire::GetList(int table, TVList &out, bool sortByOrder) const {
	if (table < 0 || table >= (int)_tables.size() || !_tables[table])
		return false;
	_tables[table]->GetList(out, sortByOrder);
	return true;
}

long TVisionaire::GetListSize(int table) const {
	if (table < 0 || table >= (int)_tables.size() || !_tables[table])
		return -1;
	return (long)_tables[table]->GetCount();
}

// 0 up, 1 down, 2 first, 3 last.
bool TVisionaire::ChangeOrder(const TVisObjRef &object, TMoveOrderEnum move) {
	if (object.IsEmpty() || object.GetParent().IsEmpty())
		return false;

	const uint8 *id = object.GetId();
	int index = (signed char)id[3];
	if (index < 0 || index >= (int)_tables.size() || !_tables[index]) {
		x_assert(false, "false", kSourceFile, 0x1EA);
		return false;
	}

	TTable *table = _tables[index];
	bool moved;
	switch (move) {
	case TMoveOrderEnum::kUp:
		moved = table->MoveOrderUp(object.GetObjectPointer());
		break;
	case TMoveOrderEnum::kDown:
		moved = table->MoveOrderDown(object.GetObjectPointer());
		break;
	case TMoveOrderEnum::kFirst:
		moved = table->MoveOrderFirst(object.GetObjectPointer());
		break;
	case TMoveOrderEnum::kLast:
		moved = table->MoveOrderLast(object.GetObjectPointer());
		break;
	default:
		return false;
	}

	if (moved)
		_modified = true;
	return moved;
}

unsigned long TVisionaire::GetSizeMemory(int table) const {
	if (table < 0 || table >= (int)_tables.size() || !_tables[table])
		return 0;
	return _tables[table]->GetSizeMemory();
}

void TVisionaire::RemoveTempData() {
	for (TTable *table : _tableList)
		table->RemoveTempData();
}

void TVisionaire::CreateTempData() {
	for (TTable *table : _tableList)
		table->CreateTempData();
}

// The original reserves 0x88 bytes per object up front (an object and its record in one block).
void TVisionaire::InitMemory(int count) {
	_poolSize = count;
}

void *TVisionaire::Reserve() {
	return nullptr;
}

bool TVisionaire::InitAsMasterProject() {
	if (_projectType == 1)
		return false;

	_projectType = 0;
	InitVersionedIds();
	return true;
}

void TVisionaire::InitAsSlaveProject() {
	_projectType = 1;
	InitVersionedIds();
}

void TVisionaire::IncreaseRevision() {
	_revision = (_revision > 0) ? _revision + 1 : 1;
}

void TVisionaire::InitVersionedIds() {
	for (TTable *table : _tableList)
		table->InitVersionedId();
}

bool TVisionaire::HasPath() const {
	return _path.IsOk();
}

// Player mode keeps no link table.
void TVisionaire::AddLink(const TId &from, const TId &to, int field, bool sorted) {
	if (IsVisPlayerMode)
		return;

	TLinkRef ref;
	ref.from = from;
	ref.to = to;
	ref.field = field;

	if (!sorted || _links.empty()) {
		_links.push_back(ref);
		return;
	}

	Std::vector<TLinkRef>::iterator position = findLink(_links, ref);
	if (position != _links.end() && !linkRefLess(ref, *position)) {
		x_assert(false, "false", kSourceFile, 0x5AD);
		return;
	}
	_links.insert(position, ref);
}

// Finds the entry in the sorted table.
bool TVisionaire::RemoveLink(const TId &from, const TId &to, int field) {
	if (IsVisPlayerMode)
		return true;

	TLinkRef ref;
	ref.from = from;
	ref.to = to;
	ref.field = field;

	Std::vector<TLinkRef>::iterator position = findLink(_links, ref);
	if (position == _links.end() || linkRefLess(ref, *position)) {
		x_assert(false, "false", kSourceFile, 0x5EC);
		return false;
	}
	_links.erase(position);
	return true;
}

void TVisionaire::AddParentLink(const TId &parent, const TId &child, int field) {
	TLinkRef ref;
	ref.from = parent;
	ref.to = child;
	ref.field = field;
	_tempParentLinks.push_back(ref);
}

// Every entry whose target is `id`.
void TVisionaire::GetObjectsLinkedTo(const TId &id, Std::vector<TLinkRef> &out) const {
	for (const TLinkRef &ref : _links) {
		if (ref.to == id)
			out.push_back(ref);
	}
}

void TVisionaire::StoreLinksCount() {
	_linksCount = (long)_links.size();
}

// The child learns its parent and the field it hangs under.
void TVisionaire::SetupParents() {
	for (const TLinkRef &ref : _tempParentLinks) {
		TVisionaireObject *child = GetObjectById(ref.to);
		if (child)
			child->SetParent(ref.from, ref.field);
	}
	_tempParentLinks.clear();
}

void TVisionaire::SortLinks() {
	stableSort(_links.begin(), _links.end(), linkRefLess);
}

void TVisionaire::BeginPaste() {
	for (TTable *table : _tableList)
		table->BeginPaste();
}

void TVisionaire::EndPaste(bool notify) {
	for (TTable *table : _tableList)
		table->EndPaste(notify);
	_mappedIds.clear();
}

void TVisionaire::EndMerge() {
	for (TTable *table : _tableList)
		table->EndPaste();
	_mappedIds.clear();
	_hasIdMapping = false;
}

// A binary search of the mappings.
TId TVisionaire::GetMappedId(const TId &id) const {
	for (const TMappedId &mapping : _mappedIds) {
		if (mapping.from == id)
			return mapping.to;
	}
	return TId(-1, -1);
}

TVisionaireObject *TVisionaire::PasteObject(const TVisionaireObject *source, const TId &parentId, int parentField) {
	int index = tableIndex(source->GetTId());
	if (index < 0 || !_tables[index])
		return nullptr;
	return _tables[index]->PasteObject(source, parentId, parentField);
}

TVisObjRef TVisionaire::PasteObject(const TVisObjRef &source, const TId &parentId, int parentField) {
	if (source.IsEmpty())
		return TVisObjRef();
	return TVisObjRef(PasteObject(source.GetObjectPointer(), parentId, parentField));
}

void TVisionaire::GetNewObjects(TVList &out) const {
	for (const TTable *table : _tableList)
		table->GetNewObjects(out);
}

void TVisionaire::GetDeletedObjects(const TVisionaire &other, TVList &out) const {
	for (const TTable *table : _tableList) {
		const TTable *otherTable = nullptr;
		if (other.GetTableConst(table->GetIdentifier(), &otherTable) && otherTable)
			table->GetDeletedObjects(otherTable, out);
	}
}

void TVisionaire::GetChangedObjects(TVList &out) const {
	for (const TTable *table : _tableList)
		table->GetChangedObjects(out);
}

int TVisionaire::GetConflictedObjectsCount(const TVisionaire &other) const {
	int count = 0;
	for (const TTable *table : _tableList) {
		const TTable *otherTable = nullptr;
		if (other.GetTableConst(table->GetIdentifier(), &otherTable) && otherTable)
			count += table->GetConflictedObjectsCount(otherTable);
	}
	return count;
}

void TVisionaire::ImportNewObjects(const TVisionaire &source) {
	for (TTable *table : _tableList) {
		const TTable *sourceTable = nullptr;
		if (source.GetTableConst(table->GetIdentifier(), &sourceTable) && sourceTable)
			table->ImportNewObjects(source, const_cast<TTable *>(sourceTable));
	}
}

void TVisionaire::MergeObjects(const TVisionaire &/*other*/, TVisObjectCompareInfo &/*info*/) {
}

void TVisionaire::SetVisPlayerMode(bool playerMode) {
	IsVisPlayerMode = playerMode;
}

/** The order in which the tables are written when the data are scrambled. */
static const int ScrambledSortOrder[0x25] = {3, 16, -1, 0, 25, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 31, 14,
                                             15, 17, 18, 19, 20, 21, 34, 22, 23, 24, 26, 35, 27, 28, 29, 30, 32, 33};

// Table `first` goes before `second` in the order above.
static bool ScrambledSorting(TTable *first, TTable *second) {
	int firstPosition = -1;
	int secondPosition = -1;

	for (int i = 0; i < 0x25; i++) {
		if (ScrambledSortOrder[i] == first->GetIdentifier())
			firstPosition = i;

		if (ScrambledSortOrder[i] == second->GetIdentifier())
			secondPosition = i;
	}

	x_assert(secondPosition != -1 && firstPosition != -1, "newPosT1 != -1 && newPosT2 != -1", kSourceFile, 0x55C);
	return firstPosition < secondPosition;
}

// The tables are put in the scrambled order and every type group scrambles its fields (with the description of
// its table as the seed). Used when the data are written as XML.
void TVisionaire::SetScrambled() {
	stableSort(_tableList.begin(), _tableList.end(), ScrambledSorting);

	for (TTable *table : _tables) {
		if (table && table->GetTypeGroup())
			table->GetTypeGroup()->SetScrambled(table->GetDescription());
	}
}

// Writes the project or a savegame to `writer`.
bool TVisionaire::SaveData(TProjectFileWriter &writer, EventHandler *handler, bool forceXml) {
	if (writer.IsSaveGame() && !forceXml)
		return BinarySave(wxFileName(), handler, true, &writer);

	int rootTag = writer.IsSaveGame() ? kSaveGame : kVisionaireAdventure;

	writer.StartTag(rootTag);

	if (!writer.IsSaveGame()) {
		writer.AddAttribute(kProjectType, _projectType);
		writer.AddAttribute(kRevision, _revision);
	}

	InitWithVersion(_version);

	if (TXMLNames::IsScrambled())
		SetScrambled();

	writer.SetVersion(_version, _version);
	writer.AddAttribute(kVersion, _version);
	writer.FinishAttributes(true);

	x_assert(!_mainObject->IsEmpty(), "MainObject->IsEmpty() == false", kSourceFile, 0x32F);

	if (_mainObject->IsEmpty()) {
		x_assert(false, "false", kSourceFile, 0x341);
		return false;
	}

	TTypeGroup *typeGroup = _mainObject->GetData()->GetTypeGroupPtrNonConst();

	if (!typeGroup) {
		x_assert(false, "false", kSourceFile, 0x341);
		return false;
	}

	if (handler)
		handler->AddPendingEvent(new LoadSaveProgressEvent(-1, true));

	typeGroup->SetupNeededTypes(writer.IsSaveGame(), false, true);

	if (!_mainObject->GetData()->Serialize(writer)) {
		x_assert(false, "false", kSourceFile, 0x33B);
		return false;
	}

	for (TTable *table : _tableList) {
		if (handler)
			handler->AddPendingEvent(new LoadSaveProgressEvent(table->GetIdentifier(), true));

		TTypeGroup *tableTypeGroup = table->GetTypeGroup();

		if (!tableTypeGroup) {
			x_assert(false, "false", kSourceFile, 0x352);
			continue;
		}

		tableTypeGroup->SetupNeededTypes(writer.IsSaveGame(), false, true);
		table->Serialize(writer);
	}

	writer.FinishTag(rootTag);
	return true;
}

// A savegame: the writer is set to write one, the data are written (binary, into the buffer of the writer) and
// the writer finishes (TXMLStringWriter::FinishWrite() compresses and encrypts the buffer as the content flags
// of the file say).
bool TVisionaire::SaveSaveGame(TProjectFileWriter &writer) {
	writer.SetSaveGame(true);

	if (!SaveData(writer, nullptr, false))
		return false;

	writer.FinishWrite();
	return true;
}

// Nothing to do before saving (TVisionaireGame::BeforeSave() is the editor's).
bool TVisionaire::BeforeSave() {
	return true;
}

// The game data as XML text (empty if BeforeSave() fails or the data cannot be written).
wxString TVisionaire::SaveDataGameToString() {
	if (!BeforeSave())
		return wxString();

	TXMLStringWriter writer;

	writer.SetSaveGame(false);

	if (!SaveData(writer, nullptr, false))
		return wxString();

	writer.FinishWrite();
	writer.GetBufferNonConst().AppendByte(0);
	wxString text;

	toUTF(&text, reinterpret_cast<const char *>(writer.GetBuffer().GetData()));
	return text;
}

// `saveGame` is 0 for game data and 1 for a savegame (which is only ever loaded in one go, type 2); `type` is
// described at TLoadingTypeEnum.
bool TVisionaire::Load(const wxFileName &file, const wxString &extra, eSaveGame saveGame,
                       TLoadingTypeEnum type, int *outFlag, TSignalSlot *slot, EventHandler *handler) {
	int gameType = (int)saveGame;
	int loadType = (int)type;

	x_assert(gameType == 0 || gameType == 1, "gameType == t_DATAGAME || gameType == t_SAVEGAME", kSourceFile, 0x212);
	x_assert(loadType == 2 || gameType != 1, "gameType != t_SAVEGAME || loadingType == t_ALL", kSourceFile, 0x213);

	bool isSaveGame = gameType == 1;

	if (file.IsOk())
		_loadedFile = file;
	_path = file;

	TTimer timer;
	timer.SetTime();

	int xmlRoot;
	if (loadType == 0 || loadType == 2) {
		if (isSaveGame) {
			for (TTable *table : _tableList)
				table->ResetActiveData();
			xmlRoot = 0x21;
		} else {
			Clear();
			xmlRoot = 0x64;
		}
	} else {
		xmlRoot = isSaveGame ? 0x21 : 0x64;
	}

	x_assert(!_mainObject->IsEmpty(), "!MainObject->IsEmpty()", kSourceFile, 0x23F);

	TVedFile ved;
	if (!TComposedFileManager::Open(ved, file))
		return false;

	// (the build of 2009, known once the container is open, reads its project once (TVisionaireGame::LoadDataGame()), so the
	// first read is the whole one: the parents and the order of the links are set up, and the fields of older formats
	// stay for UpdateVersion())
	if (g_engineVersion == EngineVersion::k2009 && type == TLoadingTypeEnum::kValue0) {
		type = TLoadingTypeEnum::kValue2;
		loadType = (int)type;
	}

	ved.CheckBinary();
	ved.SetSaveGame(isSaveGame);
	_linksCount = (long)_links.size();

	if (ved.IsBinary()) {
		if (!BinaryLoad(ved, type, slot, outFlag, handler)) {
			if (wxLog::loglevel >= 0)
				wxLog::logexpanded("Failed to load ved file %s", file.GetName().mb_str().c_str());
			return false;
		}
	} else {
		TXMLProjectReader reader(this);

		if (!reader.ReadXMLDoc(ved, extra, xmlRoot, type, outFlag, slot, handler, (int)_tableList.size())) {
			if (wxLog::loglevel >= 0)
				wxLog::logexpanded("Failed to load ved file %s", file.GetName().mb_str().c_str());
			return false;
		}
	}

	if (wxLog::loglevel > 1)
		wxLog::logexpanded("Serialization finished. Needed time: %ld ms", timer.GetTime());
	timer.SetTime();

	if (loadType != 0) {
		SetupParents();
		if (wxLog::loglevel > 1)
			wxLog::logexpanded("SetupParents finished. Needed time: %ld ms", timer.GetTime());
		timer.SetTime();

		SortLinks();
		if (wxLog::loglevel > 1)
			wxLog::logexpanded("SortLinks finished. Needed time: %ld ms", timer.GetTime());
		timer.SetTime();
	}

	return true;
}

void TVisionaire::initStatics() {
	TVisionaire::s_tableNameInvalid = new wxString("<invalid table>");
}

void TVisionaire::deinitStatics() {
	delete TVisionaire::s_tableNameInvalid;
	TVisionaire::s_tableNameInvalid = nullptr;
}

} // End of namespace Visionnaire

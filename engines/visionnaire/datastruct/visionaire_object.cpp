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

#include "visionnaire/datastruct/visionaire_object.h"

#include "visionnaire/baselib/sort.h"
#include "visionnaire/datastruct/table.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/datastruct/visionaireobject.cpp";
static const char *const kRefCountAssert = "RefCount > 0 && RefCount < 3000";

static TCharHolder &emptyName() {
	static TCharHolder empty;
	return empty;
}

void TVisionaireObject::SetNameNewObject(const TCharHolder &name) {
	GetNameNewObject() = name;
}

TCharHolder &TVisionaireObject::GetNameNewObject() {
	static TCharHolder s_nameNewObject;
	return s_nameNewObject;
}

TVisionaireObject::TVisionaireObject(TVisionaire *visionaire)
	: _id(-1, -1), _parentId(-1, -1), _order(-1), _flags(0), _data(nullptr), _visionaire(visionaire),
	  _refCount(1), _parentField(-1), _luaObject(0) {
}

TVisionaireObject::TVisionaireObject(bool anyObject, TVisionaire *visionaire)
	: _id(-1, -1), _parentId(-1, -1), _order(-1), _flags(anyObject ? kAnyObject : 0), _data(nullptr),
	  _visionaire(visionaire), _refCount(1), _parentField(-1), _luaObject(0) {
}

// The record is always allocated separately here; `inPlace` only sets the flag (the original constructs it in
// the memory block that follows the object).
TVisionaireObject::TVisionaireObject(int id, int order, int table, TVisionaire *visionaire,
                                     const TTypeGroup *typeGroup, bool inPlace)
	: _id(id, table), _parentId(-1, -1), _flags(0), _data(nullptr), _visionaire(visionaire), _refCount(1),
	  _parentField(-1), _luaObject(0) {
	SetOrder(order);
	_data = new TDataGroup(typeGroup, this);
	if (inPlace)
		_flags |= kMemoryBlocked;
}

TVisionaireObject::~TVisionaireObject() {
	x_assert(_refCount == 0, "RefCount == 0", kSourceFile, 0x11C);

	if (_luaObject)
		LuaObjectUnref(_id, _luaObject);

	if (TVisionaire::ActiveInstances > 0 && _visionaire && !_visionaire->IsLinkRemovalSuppressed())
		unlinkFromObjectsLinkedTo();

	delete _data;
	_data = nullptr;
}

// The part of Remove() and the destructor that tells the objects linking to
// this one to drop those links.
void TVisionaireObject::unlinkFromObjectsLinkedTo() {
	if (_id.getId() == -1 || _id.getTable() == 0xFF)
		return;

	Std::vector<TLinkRef> linked;
	_visionaire->GetObjectsLinkedTo(_id, linked);
	for (const TLinkRef &ref : linked) {
		TVisionaireObject *object = _visionaire->GetObjectById(ref.from);
		if (object && object->isValid())
			object->_data->RemoveLink(ref.field, _id, false);
	}
}

// The original's assignments assert.
TVisionaireObject &TVisionaireObject::operator=(const TVisionaireObject &/*other*/) {
	x_assert(false, "false", kSourceFile, 0);
	return *this;
}

TVisionaireObject &TVisionaireObject::operator=(const TVisionaireObject * /*other*/) {
	x_assert(false, "false", kSourceFile, 0);
	return *this;
}

// "any" objects equal each other, a removed object equals another removed (or empty) one, otherwise the ids (24
// bits) and tables are compared.
bool TVisionaireObject::operator==(const TVisionaireObject &other) const {
	if (_flags & kAnyObject)
		return (other._flags & kAnyObject) != 0;
	if (other._flags & kAnyObject)
		return false;

	bool thisEmpty = (_flags & kRemoved) || _id.getId() == -1 || !_data;
	bool otherEmpty = (other._flags & kRemoved) || other._id.getId() == -1 || !other._data;
	if (thisEmpty || otherEmpty)
		return thisEmpty && otherEmpty;

	return _id.getId() == other._id.getId() && _id.getTable() == other._id.getTable();
}

void TVisionaireObject::Init(TVisionaireObject *parent, int field) {
	_parentField = (short)field;
	if (!parent)
		return;

	_parentId = parent->_id;
	if (!parent->isValid())
		return;
	parent->_data->SetParentLink(field, _id, false);
}

TVisionaireObject *TVisionaireObject::GetReference() {
	_refCount++;
	return this;
}

void TVisionaireObject::Release() {
	x_assert(_refCount - 1 >= 0 && _refCount - 1 <= 0xBB6, kRefCountAssert, kSourceFile, 0x142);
	if (--_refCount == 0)
		delete this;
}

void TVisionaireObject::Remove(bool fromVisionaire, bool unlink) {
	if (fromVisionaire)
		_visionaire->RemoveObject(this);

	if (_luaObject) {
		LuaObjectUnref(_id, _luaObject);
		_luaObject = 0;
	}

	if (unlink || fromVisionaire) {
		if (_visionaire && !_visionaire->IsLinkRemovalSuppressed())
			unlinkFromObjectsLinkedTo();

		delete _data;
		_data = nullptr;
		_id = TId(-1, -1);
		_parentId = TId(-1, -1);
		_parentField = -1;
	}

	_flags |= kRemoved;
	Release();
}

const TTypeGroup *TVisionaireObject::GetTypeGroup() {
	return _data->GetTypeGroupPtr();
}

TVisionaireObject *TVisionaireObject::GetParent() const {
	if (!isValid())
		return nullptr;
	return _visionaire->GetObjectById(_parentId);
}

bool TVisionaireObject::IsEmpty() const {
	if (_flags & kRemoved)
		return true;
	if (_id.getId() == -1)
		return true;
	return _data == nullptr;
}

bool TVisionaireObject::IsTemporary() const {
	return isValid() && _data->IsTemporary();
}

void TVisionaireObject::SetTemporary(bool temporary) {
	if (isValid())
		_data->SetTemporary(temporary);
}

bool TVisionaireObject::ChangeOrder(TMoveOrderEnum move) {
	TVisObjRef self(*this);
	return _visionaire->ChangeOrder(self, move);
}

int TVisionaireObject::GetTypeLink(int field) const {
	if (!isValid())
		return -2;
	return _data->GetTypeGroupPtr()->GetTypeLink(field);
}

int TVisionaireObject::GetTypeField(int field) const {
	if (!isValid())
		return -1;
	return (int)_data->GetTypeGroupPtr()->GetType(field, true);
}

// Renaming also tells the object's table, which keeps its objects in name order.
bool TVisionaireObject::SetName(const TCharHolder &name) {
	if (!isValid())
		return false;

	TTable *table = nullptr;
	int position = -1;
	if (_visionaire->GetTable(_id.getTable() > 127 ? _id.getTable() - 256 : _id.getTable(), &table)) {
		x_assert(table != nullptr, "pTable != NULL", kSourceFile, 0);
		unsigned long found = 0;
		if (table && table->GetObjectPosition(wxString(_data->GetName()), _id, found))
			position = (int)found;
	}

	if (!_data->SetName(name))
		return false;

	if (table)
		table->ObjectNameChanged(this, position);
	_visionaire->SetModified(true);
	return true;
}

const TCharHolder &TVisionaireObject::GetName() const {
	if (!isValid())
		return emptyName();
	return _data->GetName();
}

wxString TVisionaireObject::GetNameWithParents(int depth) const {
	wxString result(GetName());
	if (!isValid())
		return result;

	const TVisionaireObject *current = this;
	for (int level = 0; level < depth; level++) {
		if (!current->isValid())
			break;
		TVisionaireObject *parent = _visionaire->GetObjectById(current->_parentId);
		if (!parent || !parent->isValid() || parent->_id.getTable() == 0xFF)
			break;

		result = wxString(parent->_data->GetName()) + wxString(": ") + result;
		current = parent;
	}
	return result;
}

const wxString &TVisionaireObject::GetNameInList() const {
	static wxString name;

	if (isValid() && _data->GetTypeGroupPtr()->GetNameInList(this, name))
		return name;
	name = wxString(GetName());
	return name;
}

long TVisionaireObject::GetLastModified() const {
	if (!isValid())
		return -1;
	return _data->GetLastModified();
}

void TVisionaireObject::SetLastModified(long stamp) {
	if (!isValid())
		return;
	_data->Serialize(_id.getId(), _order, (int)stamp, _data->GetName());
}

void TVisionaireObject::SetLastModified() {
	SetLastModified(_visionaire->GetModifiedStamp());
}

bool TVisionaireObject::SetValue(int field, const void *value, eTypeData type, TSendEventEnum event) {
	if (!isValid())
		return false;

	if (type == eTypeData::kLinkList)
		UnrefLuaFieldsCache(_data->GetId(), field);

	if (!_data->SetValue(field, value, type, event))
		return false;
	_visionaire->SetModified(true);
	return true;
}

bool TVisionaireObject::IsFieldEmpty(int field) const {
	if (!isValid())
		return true;
	return GetRefVPoint(_data->GetValue(field, eTypeData::kPointList)).empty();
}

void *TVisionaireObject::GetValue(int field, eTypeData type) const {
	if (!isValid())
		return nullptr;
	return _data->GetValue(field, type);
}

void TVisionaireObject::GetTexts(int field, Std::vector<TTextLanguage> **out) const {
	static Std::vector<TTextLanguage> empty;

	if (!isValid()) {
		*out = &empty;
		return;
	}
	*out = &GetRefVText(_data->GetValue(field, eTypeData::kTextList));
}

void TVisionaireObject::GetPaths(int field, Std::vector<TCharHolder> **out) const {
	if (!isValid())
		return;
	*out = &GetRefVPath(_data->GetValue(field, eTypeData::kPathList));
}

// The simple getters all follow one shape.
int TVisionaireObject::GetInt(int field) const {
	if (!isValid())
		return -1;
	return GetRefInt(_data->GetValue(field, eTypeData::kInt));
}

float TVisionaireObject::GetFloat(int field) const {
	if (!isValid())
		return 0.0f;
	return GetRefFloat(_data->GetValue(field, eTypeData::kFloat));
}

bool TVisionaireObject::GetBool(int field) const {
	if (!isValid())
		return false;
	return GetRefBool(_data->GetValue(field, eTypeData::kBool));
}

wxString TVisionaireObject::GetStr(int field) const {
	if (!isValid())
		return wxString();
	return wxString(GetRefString(_data->GetValue(field, eTypeData::kString)));
}

const TCharHolder &TVisionaireObject::GetStrHolder(int field) const {
	static TCharHolder empty;

	if (!isValid())
		return empty;
	return GetRefString(_data->GetValue(field, eTypeData::kString));
}

wxFileName TVisionaireObject::GetPath(int field) const {
	static wxFileName empty;

	if (!isValid())
		return empty;
	return GetRefPath(_data->GetValue(field, eTypeData::kPath));
}

const wxPoint *TVisionaireObject::GetPoint(int field) const {
	static wxPoint empty;

	if (!isValid())
		return &empty;
	return &GetRefPoint(_data->GetValue(field, eTypeData::kPoint));
}

const wxRect *TVisionaireObject::GetRect(int field) const {
	static wxRect empty;

	if (!isValid())
		return &empty;
	return &GetRefRect(_data->GetValue(field, eTypeData::kRect));
}

const TSprite &TVisionaireObject::GetSprite(int field) const {
	static TSprite empty;

	if (!isValid())
		return empty;
	return GetRefSprite(_data->GetValue(field, eTypeData::kSprite));
}

TVisionaireObject *TVisionaireObject::GetLink(int field) const {
	if (!isValid())
		return nullptr;

	const TLink &link = GetRefLink(_data->GetValue(field, eTypeData::kLink));
	// (an "any object" link is the object of the game that stands for any)
	if (link.IsAnyLink())
		return _visionaire->GetAnyObject().GetObjectPointer();
	if (link.GetId().getId() == -1 && link.GetId().getTable() == 0xFF)
		return nullptr;
	return _visionaire->GetObjectById(link.GetId());
}

// The fallback is an "any" link.
const TLink &TVisionaireObject::GetLinkId(int field) const {
	static TLink empty(true);

	if (!isValid())
		return empty;
	return GetRefLink(_data->GetValue(field, eTypeData::kLink));
}

TVisionaireObject *TVisionaireObject::GetLinkByNameIgnoreCase(const wxString &name, int field) {
	if (!isValid())
		return nullptr;

	TCharHolder wanted(name);
	for (const TLink &link : GetRefLinks(_data->GetValue(field, eTypeData::kLinkList))) {
		TVisionaireObject *object = _visionaire->GetObjectById(link.GetId());
		if (object && object->GetName().CmpNoCase(wanted) == 0)
			return object;
	}
	return nullptr;
}

TVisionaireObject *TVisionaireObject::GetLinkByName(const wxString &name, int field) {
	if (!isValid())
		return nullptr;

	TCharHolder wanted(name);
	for (const TLink &link : GetRefLinks(_data->GetValue(field, eTypeData::kLinkList))) {
		TVisionaireObject *object = _visionaire->GetObjectById(link.GetId());
		if (object && object->GetName().Cmp(wanted) == 0)
			return object;
	}
	return nullptr;
}

bool TVisionaireObject::GetList(int field, TVList &out) const {
	if (!isValid())
		return false;

	out.clear();
	return _data->GetList(field, out);
}

bool TVisionaireObject::GetLinks(int field, TypeOrder order, TVList &out) const {
	if (!isValid())
		return false;

	out.clear();
	for (const TLink &link : GetRefLinks(_data->GetValue(field, eTypeData::kLinkList))) {
		TVisionaireObject *object = _visionaire->GetObjectById(link.GetId());
		if (object)
			out.push_back(object);
	}

	if (order == TypeOrder::kValue1)
		stableSort(out.begin(), out.end(), cmpOrder);
	return !out.empty();
}

// The number of elements of any list kind.
unsigned long TVisionaireObject::GetLinksListSize(int field) const {
	if (!isValid())
		return 0;

	switch (_data->GetTypeGroupPtr()->GetType(field, true)) {
	case eTypeData::kRectList:
		return GetRefVRect(_data->GetValue(field, eTypeData::kRectList)).size();
	case eTypeData::kSpriteList:
		return GetRefVSprite(_data->GetValue(field, eTypeData::kSpriteList)).size();
	case eTypeData::kPointList:
		return GetRefVPoint(_data->GetValue(field, eTypeData::kPointList)).size();
	case eTypeData::kStringList:
		return GetRefVString(_data->GetValue(field, eTypeData::kStringList)).size();
	case eTypeData::kIntList:
		return GetRefVInt(_data->GetValue(field, eTypeData::kIntList)).size();
	case eTypeData::kFloatList:
		return GetRefVFloat(_data->GetValue(field, eTypeData::kFloatList)).size();
	case eTypeData::kLinkList:
		return GetRefLinks(_data->GetValue(field, eTypeData::kLinkList)).size();
	default:
		return 0;
	}
}

// The highest order among the linked objects, -1 if there are none.
int TVisionaireObject::GetLinksHighestOrder(int field) const {
	if (!isValid())
		return -1;

	int highest = -1;
	for (const TLink &link : GetRefLinks(_data->GetValue(field, eTypeData::kLinkList))) {
		TVisionaireObject *object = _visionaire->GetObjectById(link.GetId());
		if (object && object->GetOrder() > highest)
			highest = object->GetOrder();
	}
	return highest;
}

// The typed setters all forward to SetValue() with the value's address and its kind.
bool TVisionaireObject::SetValue(int field, bool value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kBool, event);
}

bool TVisionaireObject::SetValue(int field, int value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kInt, event);
}

bool TVisionaireObject::SetValue(int field, float value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kFloat, event);
}

bool TVisionaireObject::SetValue(int field, const TCharHolder &value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kString, event);
}

bool TVisionaireObject::SetValue(int field, const wxPoint &value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kPoint, event);
}

bool TVisionaireObject::SetValue(int field, const wxRect &value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kRect, event);
}

bool TVisionaireObject::SetValue(int field, const wxFileName &value, TSendEventEnum event) {
	TCharHolder holder(value);
	return SetValue(field, &holder, eTypeData::kPath, event);
}

bool TVisionaireObject::SetValue(int field, const wxString &value, TSendEventEnum event) {
	TCharHolder holder(value);
	return SetValue(field, &holder, eTypeData::kString, event);
}

bool TVisionaireObject::SetValue(int field, const TSprite &value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kSprite, event);
}

bool TVisionaireObject::SetValue(int field, const Std::vector<wxRect> &value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kRectList, event);
}

bool TVisionaireObject::SetValue(int field, const Std::vector<TSprite> &value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kSpriteList, event);
}

bool TVisionaireObject::SetValue(int field, const Std::vector<wxPoint> &value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kPointList, event);
}

bool TVisionaireObject::SetValue(int field, const Std::vector<TCharHolder> &value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kStringList, event);
}

bool TVisionaireObject::SetPathList(int field, const Std::vector<TCharHolder> &value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kPathList, event);
}

bool TVisionaireObject::SetValue(int field, const Std::vector<int> &value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kIntList, event);
}

bool TVisionaireObject::SetValue(int field, const Std::vector<bool> &value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kBoolList, event);
}

bool TVisionaireObject::SetValue(int field, const Std::vector<float> &value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kFloatList, event);
}

bool TVisionaireObject::SetValue(int field, const Std::vector<TTextLanguage> &value, TSendEventEnum event) {
	return SetValue(field, &value, eTypeData::kTextList, event);
}

bool TVisionaireObject::SetValue(int field, const TVList &objects, bool notify) {
	if (!isValid())
		return false;

	UnrefLuaFieldsCache(_data->GetId(), field);
	_data->ClearLinks(field, false);
	for (const TVisionaireObject *object : objects) {
		if (object->isValid())
			_data->SetLink(field, object->_id, false);
	}
	if (notify)
		_data->NotifyEvent(field, TEventEnum::kChanged, nullptr);
	return true;
}

// Forwards to the record - an object that was removed (it has no record) answers false.
bool TVisionaireObject::ClearLink(int field, bool notify) {
	if (!isValid())
		return false;

	return _data->ClearLink(field, notify);
}

bool TVisionaireObject::SetLinkAnyObject(int field, bool notify) {
	if (!isValid())
		return false;

	return _data->SetLinkAnyObject(field, notify);
}

bool TVisionaireObject::SetLink(int field, const TId &id, bool notify) {
	if (!isValid())
		return false;

	return _data->SetLink(field, id, notify);
}

bool TVisionaireObject::RemoveLink(int field, const TId &id, bool notify) {
	if (!isValid())
		return false;

	return _data->RemoveLink(field, id, notify);
}

bool TVisionaireObject::IsLinked(int field, const TVisionaireObject *other) const {
	x_assert(other != nullptr, "other != NULL", kSourceFile, 0x47E);
	if (!isValid() || !other || !other->isValid())
		return false;

	switch (_data->GetTypeGroupPtr()->GetType(field, true)) {
	case eTypeData::kLink: {
		const TId &id = GetRefLink(_data->GetValue(field, eTypeData::kLink)).GetId();
		return id.getId() == other->_id.getId() && id.getTable() == other->_id.getTable();
	}
	case eTypeData::kLinkList:
		for (const TLink &link : GetRefLinks(_data->GetValue(field, eTypeData::kLinkList))) {
			if (link.GetId().getId() == other->_id.getId() && link.GetId().getTable() == other->_id.getTable())
				return true;
		}
		return false;
	default:
		return false;
	}
}

// Copies the record, then the name through SetName() so the table notices.
void TVisionaireObject::CopyContent(const TVisionaireObject *source, bool copyParents, Std::vector<int> *skip) {
	x_assert(source != nullptr, "srcObject != NULL", kSourceFile, 0x49D);
	if (!isValid() || !source || !source->isValid())
		return;

	_data->CopyContent(*source->_data, copyParents, skip);
	SetName(_data->GetName());
}

unsigned long TVisionaireObject::GetSizeMemory(bool deep, bool /*unused*/) const {
	if (!isValid())
		return 0;
	return _data->GetSizeMemory(deep);
}

unsigned long TVisionaireObject::GetLinksSizeMemory(int field) const {
	unsigned long size = 0;

	if (!isValid())
		return 0;
	for (const TLink &link : GetRefLinks(_data->GetValue(field, eTypeData::kLinkList))) {
		TVisionaireObject *object = _visionaire->GetObjectById(link.GetId());
		if (object && object->isValid())
			size += object->_data->GetSizeMemory(false);
	}
	return size;
}

void TVisionaireObject::RegisterEventHandler(TEventHandlerInterface *handler, TEventEnum event) {
	if (isValid())
		_data->RegisterEventHandler(handler, event);
}

void TVisionaireObject::UnRegisterEventHandler(TEventHandlerInterface *handler) {
	if (isValid())
		_data->UnRegisterEventHandler(handler);
}

// The "copy a list out" getters leave the output alone for an invalid object.
void TVisionaireObject::GetRects(int field, Std::vector<wxRect> &out) const {
	if (isValid())
		out = GetRefVRect(_data->GetValue(field, eTypeData::kRectList));
}

void TVisionaireObject::GetPoints(int field, Std::vector<wxPoint> &out) const {
	if (isValid())
		out = GetRefVPoint(_data->GetValue(field, eTypeData::kPointList));
}

void TVisionaireObject::GetSprites(int field, Std::vector<TSprite> &out) const {
	if (isValid())
		out = GetRefVSprite(_data->GetValue(field, eTypeData::kSpriteList));
}

void TVisionaireObject::GetPaths(int field, Std::vector<TCharHolder> &out) const {
	if (isValid())
		out = GetRefVPath(_data->GetValue(field, eTypeData::kPathList));
}

void TVisionaireObject::GetStrings(int field, Std::vector<TCharHolder> &out) const {
	if (isValid())
		out = GetRefVString(_data->GetValue(field, eTypeData::kStringList));
}

void TVisionaireObject::GetInts(int field, Std::vector<int> &out) const {
	if (isValid())
		out = GetRefVInt(_data->GetValue(field, eTypeData::kIntList));
}

void TVisionaireObject::GetBools(int field, Std::vector<bool> &out) const {
	if (isValid())
		out = GetRefVBool(_data->GetValue(field, eTypeData::kBoolList));
}

void TVisionaireObject::GetFloats(int field, Std::vector<float> &out) const {
	if (isValid())
		out = GetRefVFloat(_data->GetValue(field, eTypeData::kFloatList));
}

void TVisionaireObject::GetTextsCopy(int field, Std::vector<TTextLanguage> &out) const {
	if (isValid())
		out = GetRefVText(_data->GetValue(field, eTypeData::kTextList));
}

void TVisionaireObject::GetObjectsLinkedTo(TVList &out, Std::vector<int> &fields) const {
	out.clear();
	if (!isValid())
		return;

	Std::vector<TLinkRef> linked;
	_visionaire->GetObjectsLinkedTo(_id, linked);
	for (const TLinkRef &ref : linked) {
		TVisionaireObject *object = _visionaire->GetObjectById(ref.from);
		if (!object)
			continue;
		out.push_back(object);
		fields.push_back(ref.field);
	}
}

// The objects behind the parent links.
void TVisionaireObject::GetChildren(TVList &out) const {
	if (!isValid())
		return;

	for (const TTypeData *type : _data->GetTypeGroupPtr()->GetTypes()) {
		int field = type->GetDescription();

		if (type->GetType() == eTypeData::kLink) {
			const TLink &link = GetRefLink(_data->GetValue(field, eTypeData::kLink));
			if (!link.IsParentLink() || (link.GetId().getId() == -1 && link.GetId().getTable() == 0xFF))
				continue;

			TVisionaireObject *object = _visionaire->GetObjectById(link.GetId());
			if (object)
				out.push_back(object);
		} else if (type->GetType() == eTypeData::kLinkList) {
			const Std::vector<TLink> &links = GetRefLinks(_data->GetValue(field, eTypeData::kLinkList));
			if (links.empty() || !links.front().IsParentLink())
				continue;

			for (const TLink &link : links) {
				TVisionaireObject *object = _visionaire->GetObjectById(link.GetId());
				if (object)
					out.push_back(object);
			}
		}
	}
}

bool TVisionaireObject::ContainsLinkTo(const TVisionaireObject &other, Std::vector<int> &fields,
                                       Std::vector<bool> &isList, Std::vector<bool> &isParent) {
	if (!isValid())
		return false;

	bool found = false;
	for (const TTypeData *type : _data->GetTypeGroupPtr()->GetTypes()) {
		int field = type->GetDescription();

		if (type->GetType() == eTypeData::kLink) {
			const TLink &link = GetRefLink(_data->GetValue(field, eTypeData::kLink));
			if (link.GetId().getId() != other._id.getId() || link.GetId().getTable() != other._id.getTable())
				continue;

			fields.push_back(field);
			isList.push_back(false);
			isParent.push_back(link.IsParentLink());
			found = true;
		} else if (type->GetType() == eTypeData::kLinkList) {
			const Std::vector<TLink> &links = GetRefLinks(_data->GetValue(field, eTypeData::kLinkList));
			for (const TLink &link : links) {
				if (link.GetId().getId() != other._id.getId() || link.GetId().getTable() != other._id.getTable())
					continue;

				fields.push_back(field);
				isList.push_back(true);
				isParent.push_back(link.IsParentLink());
				found = true;
			}
		}
	}
	return found;
}

bool cmpOrder(const TVisionaireObject *a, const TVisionaireObject *b) {
	return a->GetOrder() < b->GetOrder();
}

bool cmpId(const TVisionaireObject *a, const TVisionaireObject *b) {
	return a->GetId24() < b->GetId24();
}

} // End of namespace Visionnaire

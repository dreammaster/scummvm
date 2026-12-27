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

#ifndef VISIONNAIRE_DATASTRUCT_VISIONAIRE_OBJECT_H
#define VISIONNAIRE_DATASTRUCT_VISIONAIRE_OBJECT_H

#include <cstdint>
#include <vector>

#include "visionnaire/baselib/t_char_holder.h"
#include "visionnaire/baselib/t_text_language.h"
#include "visionnaire/datastruct/data.h"
#include "visionnaire/datastruct/data_grp.h"
#include "visionnaire/datastruct/event_handler.h"
#include "visionnaire/datastruct/type_grp.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/vscommon/scripting/id.h"

namespace Visionnaire {

inline int PackVisId(const std::uint8_t *id) {
	return id[0] | (id[1] << 8) | (static_cast<int>(static_cast<std::int8_t>(id[2])) << 16);
}

class TVisionaire;
class TTable;

class TVisionaireObject {
public:
	explicit TVisionaireObject(TVisionaire *visionaire);
	TVisionaireObject(bool anyObject, TVisionaire *visionaire);
	TVisionaireObject(int id, int order, int table, TVisionaire *visionaire, const TTypeGroup *typeGroup,
	                  bool inPlace);
	virtual ~TVisionaireObject();

	TVisionaireObject(const TVisionaireObject &) = delete;
	TVisionaireObject &operator=(const TVisionaireObject &other);
	TVisionaireObject &operator=(const TVisionaireObject *other);
	bool operator==(const TVisionaireObject &other) const;

	/** What new objects are called until they are named (shared by all). */
	static void SetNameNewObject(const TCharHolder &name);
	static TCharHolder &GetNameNewObject();

	/** Records the object's parent and the field it hangs under, and links the
	 *  parent to it with a parent link. */
	void Init(TVisionaireObject *parent, int field);

	void SetLuaObject(int handle) {
		_luaObject = handle;
	}
	int GetLuaObject() const {
		return _luaObject;
	}

	/** Reference counting: the object starts with one reference. */
	TVisionaireObject *GetReference();
	void Release();

	/** Detaches the object: optionally from its visionaire, unlinks it from the
	 *  objects linking to it, drops its record and marks it removed; then
	 *  releases the caller's reference. */
	void Remove(bool fromVisionaire, bool unlink);

	TVisionaire *GetVisionaire() const {
		return _visionaire;
	}
	const TTypeGroup *GetTypeGroup();
	TVisionaireObject *GetParent() const;
	/** Sets the parent id and field directly (used when an object is pasted). */
	void SetParent(const TId &parentId, int field) {
		_parentId = parentId;
		_parentField = (short)field;
	}
	TId GetParentId() const {
		return _parentId;
	}
	int GetParentField() const {
		return _parentField;
	}
	bool IsMemoryBlocked() const {
		return (_flags & kMemoryBlocked) != 0;
	}
	bool IsAnyObject() const {
		return (_flags & kAnyObject) != 0;
	}
	/** True for a removed object, one without an id, or one without a record. */
	bool IsEmpty() const;
	bool IsTemporary() const;
	void SetTemporary(bool temporary);

	/** The id as its 4 raw bytes (the same shape as TVisObjRef::GetId()). */
	const std::uint8_t *GetId() const {
		return reinterpret_cast<const std::uint8_t *>(&_id);
	}
	TId GetTId() const {
		return _id;
	}
	/** The 24-bit id and order. */
	void SetId24(int id) {
		_id = TId(id, _id.getTable());
	}
	int GetId24() const {
		return _id.getId();
	}
	void SetOrder(int order) {
		_order = order & 0xFFFFFF;
		if (_order & 0x800000)
			_order -= 0x1000000;
	}
	void SetOrder24(int order) {
		SetOrder(order);
	}
	int GetOrder() const {
		return _order;
	}
	int GetOrder24() const {
		return _order;
	}
	bool ChangeOrder(TMoveOrderEnum move);

	int GetTypeLink(int field) const;
	int GetTypeField(int field) const;

	bool SetName(const TCharHolder &name);
	const TCharHolder &GetName() const;
	/** The name preceded by those of up to `depth` parents ("parent: name"). */
	wxString GetNameWithParents(int depth) const;
	/** The name the editor lists the object under. */
	const wxString &GetNameInList() const;

	long GetLastModified() const;
	void SetLastModified(long stamp);
	void SetLastModified();

	// Field access. Getters answer a default (-1, 0, false, empty...) when the
	// object isn't valid or the field isn't there.
	bool SetValue(int field, const void *value, eTypeData type, TSendEventEnum event);
	bool IsFieldEmpty(int field) const;
	void *GetValue(int field, eTypeData type) const;
	void GetTexts(int field, std::vector<TTextLanguage> **out) const;
	void GetPaths(int field, std::vector<TCharHolder> **out) const;
	int GetInt(int field) const;
	float GetFloat(int field) const;
	bool GetBool(int field) const;
	wxString GetStr(int field) const;
	const TCharHolder &GetStrHolder(int field) const;
	wxFileName GetPath(int field) const;
	const wxPoint *GetPoint(int field) const;
	const wxRect *GetRect(int field) const;
	const TSprite &GetSprite(int field) const;
	/** The object a link field points to, or null (also for an "any" link). */
	TVisionaireObject *GetLink(int field) const;
	const TLink &GetLinkId(int field) const;
	TVisionaireObject *GetLinkByNameIgnoreCase(const wxString &name, int field);
	TVisionaireObject *GetLinkByName(const wxString &name, int field);
	/** Fills `out` with the objects a link-list field points to. */
	bool GetList(int field, TVList &out) const;
	/** The objects of a link-list field; sorted by order if `order` is 1. */
	bool GetLinks(int field, TypeOrder order, TVList &out) const;
	unsigned long GetLinksListSize(int field) const;
	int GetLinksHighestOrder(int field) const;

	bool SetValue(int field, bool value, TSendEventEnum event);
	bool SetValue(int field, int value, TSendEventEnum event);
	bool SetValue(int field, float value, TSendEventEnum event);
	bool SetValue(int field, const TCharHolder &value, TSendEventEnum event);
	bool SetValue(int field, const wxPoint &value, TSendEventEnum event);
	bool SetValue(int field, const wxRect &value, TSendEventEnum event);
	bool SetValue(int field, const wxFileName &value, TSendEventEnum event);
	bool SetValue(int field, const wxString &value, TSendEventEnum event);
	bool SetValue(int field, const TSprite &value, TSendEventEnum event);
	bool SetValue(int field, const std::vector<wxRect> &value, TSendEventEnum event);
	bool SetValue(int field, const std::vector<TSprite> &value, TSendEventEnum event);
	bool SetValue(int field, const std::vector<wxPoint> &value, TSendEventEnum event);
	bool SetValue(int field, const std::vector<TCharHolder> &value, TSendEventEnum event);
	bool SetPathList(int field, const std::vector<TCharHolder> &value, TSendEventEnum event);
	bool SetValue(int field, const std::vector<int> &value, TSendEventEnum event);
	bool SetValue(int field, const std::vector<bool> &value, TSendEventEnum event);
	bool SetValue(int field, const std::vector<float> &value, TSendEventEnum event);
	bool SetValue(int field, const std::vector<TTextLanguage> &value, TSendEventEnum event);
	/** Replaces a link-list field by the objects of the list. */
	bool SetValue(int field, const TVList &objects, bool notify);

	bool ClearLink(int field, bool notify);
	bool SetLinkAnyObject(int field, bool notify);
	bool SetLink(int field, const TId &id, bool notify);
	bool RemoveLink(int field, const TId &id, bool notify);
	/** Whether a link or link-list field points to `other`. */
	bool IsLinked(int field, const TVisionaireObject *other) const;

	void CopyContent(const TVisionaireObject *source, bool copyParents, std::vector<int> *skip);
	unsigned long GetSizeMemory(bool deep, bool unused) const;
	unsigned long GetLinksSizeMemory(int field) const;

	void RegisterEventHandler(TEventHandlerInterface *handler, TEventEnum event);
	void UnRegisterEventHandler(TEventHandlerInterface *handler);

	void GetRects(int field, std::vector<wxRect> &out) const;
	void GetPoints(int field, std::vector<wxPoint> &out) const;
	void GetSprites(int field, std::vector<TSprite> &out) const;
	void GetPaths(int field, std::vector<TCharHolder> &out) const;
	void GetStrings(int field, std::vector<TCharHolder> &out) const;
	void GetInts(int field, std::vector<int> &out) const;
	void GetBools(int field, std::vector<bool> &out) const;
	void GetFloats(int field, std::vector<float> &out) const;
	void GetTextsCopy(int field, std::vector<TTextLanguage> &out) const;

	/** The objects linking to this one and the fields they do it through. */
	void GetObjectsLinkedTo(TVList &out, std::vector<int> &fields) const;
	/** The objects hanging under this one (through its parent-link fields). */
	void GetChildren(TVList &out) const;
	/** The fields of this object that link to `other`, and for each whether
	 *  it is a link list and whether it is a parent link. */
	bool ContainsLinkTo(const TVisionaireObject &other, std::vector<int> &fields, std::vector<bool> &isList,
	                    std::vector<bool> &isParent);

	/** The record, or null. */
	TDataGroup *GetData() const {
		return _data;
	}

private:
	enum {
		kAnyObject = 1,
		kMemoryBlocked = 2,
		kRemoved = 4
	};

	/** The "valid" test every forwarding method starts with. */
	bool isValid() const {
		return !(_flags & kRemoved) && _id.getId() != -1 && _data != nullptr;
	}
	/** The unlinking part of Remove() and the destructor. */
	void unlinkFromObjectsLinkedTo();

	TId _id;
	TId _parentId;
	int _order;
	unsigned char _flags;
	TDataGroup *_data;
	TVisionaire *_visionaire;
	int _refCount;
	short _parentField;
	int _luaObject;
};

/** Ordering by object order / by id. */
bool cmpOrder(const TVisionaireObject *a, const TVisionaireObject *b);
bool cmpId(const TVisionaireObject *a, const TVisionaireObject *b);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_VISIONAIRE_OBJECT_H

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

#ifndef VISIONNAIRE_DATASTRUCT_TABLE_H
#define VISIONNAIRE_DATASTRUCT_TABLE_H

#include "common/std/map.h"
#include "common/std/vector.h"
#include "visionnaire/datastruct/compare_info.h"
#include "visionnaire/datastruct/type_grp.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vscommon/scripting/id.h"

namespace Visionnaire {

class TProjectFileWriter;
class TVisionaire;
class TVisionaireObject;

class TTable {
public:
	/**
	 * `description` is the XML name id of the table's elements, `identifier` the table number objects carry in
	 * their ids; `activeLinkField` is the field of an active object that points back to the object it was made
	 * from (-1 if the table isn't an active one).
	 */
	TTable(TVisionaire *visionaire, int description, int identifier, const wxString &name, int unknown,
	       TTypeGroup *typeGroup, int activeLinkField, bool flag);
	~TTable();

	int GetIdentifier() const {
		return _identifier;
	}
	int GetDescription() const {
		return _description;
	}
	const wxString &GetTableName() const {
		return _name;
	}
	bool GetTypeGroup(int &description, const TTypeGroup **typeGroup) const {
		description = _description;
		*typeGroup = _typeGroup;
		return true;
	}
	TTypeGroup *GetTypeGroup() {
		return _typeGroup;
	}
	unsigned long GetCount() const {
		return _objects.size();
	}
	/** All the objects, ordered by id (the references are the table's own). */
	const Std::vector<TVisionaireObject *> &GetObjects() const {
		return _objects;
	}
	/** The object at a position of the id-ordered list. */
	bool GetObjectAtPosition(TVisionaireObject **object, int position) const;

	TVisionaireObject *GetObject(const TId &id) const;
	bool GetObject(const TId &id, TVisObjRef &out, bool quiet) const;
	TVisionaireObject *GetObject(const wxString &name) const;
	bool GetObjectPosition(const TId &id, unsigned long &position) const;
	bool GetObjectPosition(const wxString &name, const TId &id, unsigned long &position) const;
	bool GetByName(const wxString &name, TVisObjRef &out);
	/** All the objects (references), by order if `sortByOrder`. */
	bool GetList(TVList &out, bool sortByOrder) const;
	/** The active object made from the object with the given id (null if
	 *  none; logged if this isn't an active table). */
	TVisionaireObject *GetActiveObject(const TId &id);
	TVisionaireObject *CreateActiveObject(const TId &id);

	/** Creates the object while a project or savegame is read. */
	TVisionaireObject *CreateObjectLoad(int id);
	/** Creates a new object with the next id, placed after the last sibling
	 *  under `parent`'s list `field`. */
	TVisionaireObject *CreateObject(TVisionaireObject *parent, int field, bool flag);
	/** Creates an object with a given id (which must not exist). */
	TVisionaireObject *CreateObjectWithId(const TId &id, int order);
	/** Copies an object into this table under a new id. */
	TVisionaireObject *PasteObject(const TVisionaireObject *source, const TId &parentId, int parentField);
	void BeginPaste();
	/** (Night of the Rabbit: EndPaste(bool)) `notify` is passed on to the parent when a pasted object is linked into its list. */
	void EndPaste(bool notify = false);

	/** Removes an object from the table (dropping the table's reference). */
	bool RemoveObject(TVisionaireObject *object);
	void Clear();
	/** Called when an object was renamed; `oldPosition` is its position in the
	 *  name-ordered list before. */
	void ObjectNameChanged(const TVisionaireObject *object, int oldPosition);
	/** Reports (logs) objects whose parent doesn't exist. */
	void ValidateParentLinks();

	/** The order moves swap the orders of an object and its sibling(s) in the
	 *  parent's list; false if the object has no parent or is already there. */
	bool MoveOrderFirst(const TVisionaireObject *object);
	bool MoveOrderLast(const TVisionaireObject *object);
	bool MoveOrderUp(const TVisionaireObject *object);
	bool MoveOrderDown(const TVisionaireObject *object);

	unsigned long GetSizeMemory() const;
	unsigned long GetSizeMemory(const TVisionaireObject &object, bool deep) const;
	bool Serialize(TProjectFileWriter &writer);

	/** Tables of the savegame type 1 hold active objects. */
	bool IsActiveTable() const;
	void ResetActiveData();
	void CreateTempData();
	void RemoveTempData();

	/** Keeps the next-id counter ahead of every id in use. */
	void NotifyNewId(int id);
	void InitVersionedId();
	void SetVersionedId(long id) {
		_versionedId = (int)id;
	}

	void GetNewObjects(TVList &out) const;
	void GetDeletedObjects(const TTable *other, TVList &out) const;
	void GetChangedObjects(TVList &out) const;
	int GetConflictedObjectsCount(const TTable *other) const;
	void ImportNewObjects(const TVisionaire &source, TTable *sourceTable);
	void MergeObjects(const TTable *other, TVisObjectCompareInfo &info);
	void FixOrderOfImportedObject(TVisionaireObject *object);

private:
	/** Adds a created object to the lists and indexes. */
	void addObject(TVisionaireObject *object, bool atEnd);
	void rebuildIndex();
	void ensureNameIndex() const;
	int nameInsertPosition(const wxString &name) const;
	int allocateId();

	int _description;
	int _identifier;
	wxString _name;
	TTypeGroup *_typeGroup;
	Std::vector<TVisionaireObject *> _objects;
	Std::unordered_map<int, int> _index;
	mutable Std::vector<TVisionaireObject *> _byName;
	mutable bool _nameIndexBuilt;
	int _activeLinkField;
	bool _flag;
	int _unknown;
	int _versionedId;
	int _pasteBase;
	int _nextId;
	TVisionaire *_visionaire;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_TABLE_H

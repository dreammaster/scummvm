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

#ifndef VISIONNAIRE_DATASTRUCT_VISIONAIRE_H
#define VISIONNAIRE_DATASTRUCT_VISIONAIRE_H

#include "common/std/map.h"
#include "common/std/vector.h"
#include "common/ustr.h"
#include "visionnaire/baselib/xml_writer.h"
#include "visionnaire/datastruct/compare_info.h"
#include "visionnaire/datastruct/type_grp.h"
#include "visionnaire/datastruct/vis_enums.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/utils/t_signal_slot.h"
#include "visionnaire/vscommon/scripting/id.h"

namespace Visionnaire {

class EventHandler;
class TLink;
class TTable;
class TVedFile;
class TVisionaireObject;

// One entry of the link table (12 bytes): the object `from` links to the
// object `to` through its field `field`. Also the shape of the temporary
// parent links the loader collects (from = parent, to = child).
struct TLinkRef {
	TId from;
	TId to;
	int field = -1;
};

// An id remapping from an import: the id in the source project and the id the
// object got here.
struct TMappedId {
	TId from;
	TId to;
};

// The three names a table is known by in the data files.
struct TTableNamesEntry {
	wxString visName;
	wxString singular;
	wxString plural;
};

class TVisionaire {
public:
	TVisionaire(const TTypeGroup &gameTypeGroup, int projectType);
	virtual ~TVisionaire();

	/** Builds the record types for a file-version range (TVisionaireGame
	 *  does; the first virtual of the original). */
	virtual void InitWithVersion(int /*versionLow*/) {
	}

	TVisionaire(const TVisionaire &) = delete;
	TVisionaire &operator=(const TVisionaire &) = delete;

	/** Frees the global name table and field lookup table. */
	static void CleanUp();
	/** Empties every table and the main object. */
	void Clear();
	/** Clears and makes sure there is a main object. */
	bool NewGame();

	void SetModified(bool modified) {
		_modified = modified;
	}
	bool IsModified() const {
		return _modified;
	}
	bool IsLinkRemovalSuppressed() const {
		return _shuttingDown;
	}
	void SetLinkRemovalSuppressed(bool suppressed) {
		_shuttingDown = suppressed;
	}
	void SetDirty() {
		_modified = true;
	}
	bool HasIdMapping() const {
		return _hasIdMapping;
	}
	int GetGameId() const {
		return _gameId;
	}

	/** The main (game) object. */
	TVisObjRef GetGame() const;
	TVisObjRef GetEmptyObject() const;
	TVisObjRef GetAnyObject() const;

	// Tables.
	/** Sizes the table registry (tables are numbered 0..count-1). */
	void CreateTables(int count);
	/** Registers table number `identifier`. False (and logged) if it exists. */
	bool AddTable(int description, int identifier, const wxString &visName, const wxString &singular,
	              const wxString &plural, const TTypeGroup &typeGroup, int activeLinkField, bool flag);
	bool GetTable(int identifier, TTable **outTable) const;
	bool GetTableConst(int identifier, const TTable **outTable) const;
	const TTypeGroup *GetTypeGroup(int identifier, int &description) const;
	/** All the tables exist. */
	void CompleteTables() const;
	const wxString &GetVisTableName(int identifier, bool warn) const;
	const wxString &GetTableNameSingular(int identifier, bool warn) const;
	const wxString &GetTableNamePlural(int identifier, bool warn) const;
	/** The table number for a name (-1 for the game itself, -2 if unknown). */
	int GetTableIdentifierByVisName(const wxString &name, bool warn) const;
	int GetTableIdentifierBySingularName(const wxString &name, bool warn) const;
	int GetTableIdentifierByPluralName(const wxString &name, bool warn) const;
	int GetTableIdentifierByDescription(int description, bool warn) const;

	// Objects.
	TVisionaireObject *GetObjectById(const TId &id) const;
	bool GetObjectById(const TId &id, TVisObjRef &out, bool warn) const;
	bool GetObjectByName(const wxString &name, int table, TVisObjRef &out);
	TVisObjRef CreateObject(int table, TVisObjRef &parent, int field);
	TVisionaireObject *CreateObjectWithId(int table, const TId &id, int order);
	TVisObjRef CloneObject(const TVisObjRef &source, bool flag);
	TVisionaireObject *CopyObject(const TVisionaireObject *source, TVisionaireObject *parent, int field, bool flag);
	TVisObjRef CopyObject(const TVisObjRef &source, TVisObjRef &parent, int field);
	TVisObjRef CreateActiveObject(int table, const TVisObjRef &source);
	TVisObjRef GetActiveObject(int table, const TId &id);
	void ResetActiveData();
	void ResetActiveData(eVisionaireTable table);
	bool RemoveObjectWithoutChildren(TVisObjRef &object);
	/** Removes an object and, recursively, the objects hanging under it. */
	bool RemoveObjectByParent(TVisionaireObject *object);
	bool RemoveObject(TVisionaireObject *object);
	bool RemoveParentLinkedObject(const TLink &link);
	bool GetList(int table, TVList &out, bool sortByOrder) const;
	long GetListSize(int table) const;
	bool ChangeOrder(const TVisObjRef &object, TMoveOrderEnum move);
	unsigned long GetSizeMemory(int table) const;
	void RemoveTempData();
	void CreateTempData();
	/** Reserves memory for `count` objects (a pool in the original; objects
	 *  are allocated individually here, so these only keep the numbers). */
	void InitMemory(int count);
	void *Reserve();

	// Project kind and versioning.
	bool IsMasterProject() const {
		return _projectType == 0;
	}
	bool IsSlaveProject() const {
		return _projectType == 1;
	}
	bool InitAsMasterProject();
	void InitAsSlaveProject();
	int GetRevision() const {
		return _revision;
	}
	/** The "Game" object (the main object of the project). */
	TVisionaireObject *GetMainObject() const {
		return _mainObject;
	}
	void SetRevision(int revision) {
		_revision = revision;
	}
	void SetProjectType(int type) {
		_projectType = type;
	}
	void IncreaseRevision();
	void InitVersionedIds();
	/** The value TVisionaireObject::SetLastModified() stamps. */
	int GetModifiedStamp() const {
		return _revision;
	}
	bool HasPath() const;
	const wxFileName &GetPath() const {
		return _path;
	}

	// Links between objects (kept only outside player mode).
	void AddLink(const TId &from, const TId &to, int field, bool sorted);
	bool RemoveLink(const TId &from, const TId &to, int field);
	void AddParentLink(const TId &parent, const TId &child, int field);
	void GetObjectsLinkedTo(const TId &id, Std::vector<TLinkRef> &out) const;
	void StoreLinksCount();
	/** Gives the loaded objects the parents the temporary links recorded. */
	void SetupParents();
	void SortLinks();

	// Pasting and merging objects from another project.
	void BeginPaste();
	void EndPaste(bool notify = false);
	void EndMerge();
	/** The id an imported object got, or the empty id. */
	TId GetMappedId(const TId &id) const;
	TVisionaireObject *PasteObject(const TVisionaireObject *source, const TId &parentId, int parentField);
	TVisObjRef PasteObject(const TVisObjRef &source, const TId &parentId, int parentField);
	void GetNewObjects(TVList &out) const;
	void GetDeletedObjects(const TVisionaire &other, TVList &out) const;
	void GetChangedObjects(TVList &out) const;
	int GetConflictedObjectsCount(const TVisionaire &other) const;
	void ImportNewObjects(const TVisionaire &source);
	void MergeObjects(const TVisionaire &other, TVisObjectCompareInfo &info);

	/** Whether the program is the player (no link table, no editing). */
	static void SetVisPlayerMode(bool playerMode);
	static bool IsVisPlayerMode;
	static int ActiveInstances;
	static wxString *s_tableNameInvalid;

	// Loading and saving.
	/** Writes the project or a savegame to `writer` (`forceXml`: also a savegame as XML). */
	bool SaveData(TProjectFileWriter &writer, EventHandler *handler, bool forceXml);
	bool SaveSaveGame(TProjectFileWriter &writer);
	/** Puts the tables and the fields in the scrambled order (see SaveData()). */
	void SetScrambled();
	/** Called before the game data are saved (the editor's TVisionaireGame sorts things); false stops the saving. */
	virtual bool BeforeSave();
	/** The game data as XML text. */
	wxString SaveDataGameToString();

	bool Load(const wxFileName &file, const wxString &extra, eSaveGame saveGame, TLoadingTypeEnum type,
	          int *outFlag, TSignalSlot *slot, EventHandler *handler);
	/** Reads a binary (VBIN) project or savegame (datastruct/binary_project_reader.cpp). */
	bool BinaryLoad(TVedFile &file, TLoadingTypeEnum type, TSignalSlot *slot, int *outVersion,
	                EventHandler *handler);
	/**
	 * With `writer` (the savegame writer of the game) the file goes into its buffer, else into `file`
	 * (compressed).
	 */
	bool BinarySave(const wxFileName &file, EventHandler *handler, bool saveGame, TProjectFileWriter *writer);

protected:
	int tableIndex(const TId &id) const;

	int _gameId;
	int _version;
	int _projectType;
	int _revision;
	Std::vector<TLinkRef> _tempParentLinks;
	Std::vector<TLinkRef> _links;
	long _linksCount;
	Std::vector<TMappedId> _mappedIds;
	bool _hasIdMapping;
	wxFileName _loadedFile;
	wxFileName _path;
	bool _modified;
	bool _shuttingDown;
	bool _destroying;
	Std::vector<TTable *> _tables;
	Std::vector<TTable *> _tableList;
	TVisionaireObject *_mainObject;
	const TTypeGroup *_gameTypeGroup;
	TVisionaireObject *_emptyObject;
	TVisionaireObject *_anyObject;
	Std::unordered_map<Common::U32String, int> _visNameIds;
	Std::unordered_map<Common::U32String, int> _singularIds;
	Std::unordered_map<Common::U32String, int> _pluralIds;
	Std::vector<TTableNamesEntry *> _tableNames;
	int _poolSize;

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_VISIONAIRE_H

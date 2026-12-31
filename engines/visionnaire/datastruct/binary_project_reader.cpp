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

#include "visionnaire/datastruct/binary_project_reader.h"

#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/utils/event_handler.h"
#include "visionnaire/datastruct/load_save_progress_event.h"
#include "visionnaire/baselib/t_char_holder.h"
#include "visionnaire/datastruct/t_sprite.h"
#include "visionnaire/baselib/xml_common.h"
#include "visionnaire/baselib/xml_writer.h"
#include "visionnaire/baselib/t_text_language.h"
#include "visionnaire/datastruct/data.h"
#include "visionnaire/datastruct/data_grp.h"
#include "visionnaire/datastruct/link.h"
#include "visionnaire/datastruct/table.h"
#include "visionnaire/datastruct/type_grp.h"
#include "visionnaire/datastruct/ved_file.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/datastruct/binaryProjectReader.cpp";

// Engine 5.3: the value that precedes the project type (and a table's versioned id) in a stream that has them.
static const int kProjectMarker = 0x06054AB6;

TMemoryBuffer *membuf = nullptr;
static unsigned long offset = 0;
bool g_binaryReadOverrun = false;
float X_LoadProgress = 0.0f;

// Reads `size` bytes at the cursor (zeros, and the overrun flag, if the buffer
// is too short - the original reads whatever is there).
static bool readBytes(void *dest, unsigned long size) {
	if (offset + size > membuf->GetLen() || !membuf->GetData()) {
		memset(dest, 0, size);
		g_binaryReadOverrun = true;
		offset += size;
		return false;
	}

	memcpy(dest, membuf->GetData() + offset, size);
	offset += size;
	return true;
}

static int readInt() {
	byte value[4];
	readBytes(value, 4);
	return (int32)READ_LE_UINT32(value);
}

static unsigned short readUShort() {
	byte value[2];
	readBytes(value, 2);
	return READ_LE_UINT16(value);
}

static float readFloat() {
	byte value[4];
	readBytes(value, 4);
	return READ_LE_FLOAT32(value);
}

static unsigned char readByte() {
	unsigned char value = 0;
	readBytes(&value, 1);
	return value;
}

// u16 id (at most 0x3B7 in engine 5.3.2, 0x3AB in 5.3, 0x371 in Night of the Rabbit, 0x347 in Deponia 1), u16
// count (at most 999), then `count` children.
bool make_structure(bin_structure &out) {
	out.id = readUShort();
	if (out.id > kMaxFieldId)
		return false;

	int count = (short)readUShort();
	if (count > 0x3E7)
		return false;

	for (int i = 0; i < count; i++) {
		bin_structure child;
		if (!make_structure(child) || g_binaryReadOverrun)
			return false;
		out.children.push_back(child);
	}
	return true;
}

void load(int &value) {
	value = readInt();
}

// Only skips 8 bytes, the value is left alone.
void load(long & /*value*/) {
	offset += 8;
}

void load(bool &value) {
	value = readByte() != 0;
}

void load(char &value) {
	value = (char)readByte();
}

void load(float &value) {
	value = readFloat();
}

// Int length, then that many bytes (the length includes the terminator).
void load(TCharHolder &value) {
	long length = readInt();
	if (length < 0 || offset + length > membuf->GetLen()) {
		g_binaryReadOverrun = true;
		value.resize(0);
		return;
	}

	value.resize(length);
	if (length > 0)
		readBytes(const_cast<char *>(value.mb_str()), length);
}

void load(wxPoint &value) {
	value.x = readInt();
	value.y = readInt();
}

void load(wxRect &value) {
	value.x = readInt();
	value.y = readInt();
	value.width = readInt();
	value.height = readInt();
}

// path, pause, name, position, then the transparency mode and colour.
void load(TSprite &value) {
	load(value.GetPathNonConst());
	int pause = readInt();
	load(value.GetNameNonConst());

	wxPoint position;
	position.x = readInt();
	position.y = readInt();
	int mode = readInt();
	int color = readInt();

	value.SetPosition(position, -1.0f);
	value.SetPause(pause);
	value.SetTransparency(static_cast<eTransparencyMode>(mode), (unsigned int)color);
}

// id, table, then the two flag bytes (the first is the "any" flag, the second the "parent" flag); `field` is the
// description of the field the link is stored in.
void load(TLink &value, int field) {
	int id = readInt();
	int table = readInt();
	bool any = readByte() != 0;
	bool parent = readByte() != 0;

	value.Serialize(id, table, field, parent, any);
}

// The vector loaders: an int count, then that many elements.
static unsigned long readCount() {
	int count = readInt();
	if (count < 0 || (unsigned long)count > membuf->GetLen() - (offset < membuf->GetLen() ? offset : membuf->GetLen())) {
		// every element is at least a byte: more than that is certainly corrupt
		g_binaryReadOverrun = true;
		return 0;
	}
	return (unsigned long)count;
}

void load(Std::vector<TLink> &values, int field) {
	unsigned long count = readCount();

	values.clear();
	values.resize(count);
	for (unsigned long i = 0; i < count; i++)
		load(values[i], field);
}

void load(Std::vector<wxRect> &values) {
	unsigned long count = readCount();

	values.clear();
	values.resize(count);
	for (unsigned long i = 0; i < count; i++)
		load(values[i]);
}

void load(Std::vector<wxPoint> &values) {
	unsigned long count = readCount();

	values.clear();
	values.resize(count);
	for (unsigned long i = 0; i < count; i++)
		load(values[i]);
}

void load(Std::vector<TSprite> &values) {
	unsigned long count = readCount();

	values.clear();
	values.resize(count);
	for (unsigned long i = 0; i < count; i++)
		load(values[i]);
}

void load(Std::vector<TCharHolder> &values) {
	unsigned long count = readCount();

	values.clear();
	values.resize(count);
	for (unsigned long i = 0; i < count; i++)
		load(values[i]);
}

void load(Std::vector<float> &values) {
	unsigned long count = readCount();

	values.clear();
	values.resize(count);
	for (unsigned long i = 0; i < count; i++)
		load(values[i]);
}

void load(Std::vector<bool> &values) {
	unsigned long count = readCount();

	values.clear();
	values.resize(count);
	for (unsigned long i = 0; i < count; i++)
		values[i] = readByte() != 0;
}

void load(Std::vector<int> &values) {
	unsigned long count = readCount();

	values.clear();
	values.resize(count);
	for (unsigned long i = 0; i < count; i++)
		load(values[i]);
}

// text, audio file, language id.
void load(Std::vector<TTextLanguage> &values) {
	unsigned long count = readCount();

	values.clear();
	values.resize(count);
	for (unsigned long i = 0; i < count; i++) {
		load(values[i].text);
		load(values[i].audioFile);
		values[i].languageId = readInt();
	}
}

// A switch over the 19 kinds; kind 5 (and anything above 18) is asserted against.
void loadObject(void *data, int type, int field) {
	switch (type) {
	case 0:
		GetRefBool(data) = readByte() != 0;
		break;
	case 1:
		GetRefInt(data) = readInt();
		break;
	case 2:
		load(GetRefString(data));
		break;
	case 3:
		load(GetRefPath(data));
		break;
	case 4:
		GetRefFloat(data) = readFloat();
		break;
	case 6:
		load(GetRefVRect(data));
		break;
	case 7:
		load(GetRefVSprite(data));
		break;
	case 8:
		load(GetRefVPoint(data));
		break;
	case 9:
		load(GetRefVString(data));
		break;
	case 10:
		load(GetRefVInt(data));
		break;
	case 11:
		load(GetRefVPath(data));
		break;
	case 12:
		load(GetRefVFloat(data));
		break;
	case 20:
		load(GetRefVBool(data));
		break;
	case 13:
		load(GetRefPoint(data));
		break;
	case 14:
		load(GetRefRect(data));
		break;
	case 15:
		load(GetRefSprite(data));
		break;
	case 16:
		load(GetRefLink(data), field);
		break;
	case 17:
		load(GetRefLinks(data), field);
		break;
	case 18:
		load(GetRefVText(data));
		break;
	default:
		x_assert(false, "false", kSourceFile, 0x24F);
		break;
	}
}

static bool isEmptyId(const TId &id) {
	return id.getId() == -1 && id.getTable() == 0xFF;
}

// What has to happen to the link table around reading one link / link list
// into an object that may already hold values (a savegame is loaded over an
// existing project): the old links are dropped from the table first ...
static void removeOldLinks(TVisionaire *visionaire, TVisionaireObject *object, int type, void *data) {
	if (type == 16) {
		TLink &link = GetRefLink(data);

		if (!isEmptyId(link.GetId()) && !link.IsParentLink())
			visionaire->RemoveLink(object->GetTId(), link.GetId(), link.GetField());
	} else if (type == 17) {
		Std::vector<TLink> &links = GetRefLinks(data);

		for (const TLink &link : links) {
			x_assert(!isEmptyId(link.GetId()), "!it->GetId().IsEmpty()", kSourceFile, 0x44C);
			if (!link.IsParentLink())
				visionaire->RemoveLink(object->GetTId(), link.GetId(), link.GetField());
		}
		links.clear();
	}
}

// ... and the new ones are entered afterwards (parent links wait in the
// temporary list until the whole file is read).
static void addNewLinks(TVisionaire *visionaire, TVisionaireObject *object, int type, void *data) {
	if (type == 16) {
		TLink &link = GetRefLink(data);

		if (link.IsAnyLink())
			return;
		if (link.IsParentLink())
			visionaire->AddParentLink(object->GetTId(), link.GetId(), link.GetField());
		else
			visionaire->AddLink(object->GetTId(), link.GetId(), link.GetField(), false);
	} else if (type == 17) {
		Std::vector<TLink> &links = GetRefLinks(data);

		for (const TLink &link : links) {
			if (link.IsParentLink())
				visionaire->AddParentLink(object->GetTId(), link.GetId(), link.GetField());
			else
				visionaire->AddLink(object->GetTId(), link.GetId(), link.GetField(), false);
		}
	}
}

// The fields every record has in its own header instead (name, id, order,
// lastModified): not read as ordinary fields.
static bool isHeaderField(int description) {
	return description == kName || description == kId || description == kOrder || description == kLastModified;
}

// Reads the fields the file stores for one record, in the file's order.
static void loadFields(TVisionaire *visionaire, TVisionaireObject *object, TTypeGroup *typeGroup,
                       const bin_structure &fileTable, bool unloadLinks, bool alwaysAddLinks) {
	float length = (float)membuf->GetLen();

	for (const bin_structure &fileField : fileTable.children) {
		X_LoadProgress = (float)offset / length;

		if (isHeaderField(fileField.id))
			continue;

		const TTypeData &typeData = typeGroup->GetTypeData(fileField.id);
		void *data = object->GetData()->GetData(typeData);
		int type = (int)typeData.GetType();

		if (unloadLinks)
			removeOldLinks(visionaire, object, type, data);

		loadObject(data, type, fileField.id);

		if (alwaysAddLinks || unloadLinks)
			addNewLinks(visionaire, object, type, data);
	}
}

// Type 0 only loads the Loading table (so a loading screen can be shown) and keeps the buffer; the other types
// free it at the end.
bool TVisionaire::BinaryLoad(TVedFile &file, TLoadingTypeEnum type, TSignalSlot * /*slot*/, int *outVersion,
                             EventHandler *handler) {
	int loadType = (int)type;
	bool readFile = loadType == 0 || loadType == 2;
	bool loadingTablePass = loadType == 0;

	g_binaryReadOverrun = false;

	if (readFile) {
		file.Seek(4, 1);

		// The number of records, then the sizes
		byte header[12] = {};

		file.ReadMem(header, 12);

		const int uncompressedSize = READ_LE_UINT32(header + 4);
		const int storedSize = READ_LE_UINT32(header + 8);

		if (storedSize < 0 || uncompressedSize < 0)
			return false;

		membuf->Init(storedSize);
		if (file.ReadMem(membuf->GetData(), storedSize) != (unsigned long)storedSize)
			return false;
		// the original only records the length if the data is compressed
		membuf->SetLen(storedSize);
		if (storedSize != uncompressedSize)
			membuf->Uncompress(uncompressedSize);
	}

	offset = 0;

	bin_structure root;
	root.id = readUShort();
	if (root.id > kMaxFieldId)
		return false;

	int tableCount = (short)readUShort();
	if (tableCount > 0x3E7)
		return false;

	for (int i = 0; i < tableCount; i++) {
		bin_structure child;
		if (!make_structure(child))
			return false;
		root.children.push_back(child);
	}

	bool saveGame = file.IsSaveGame();

	// With it the Game object has the time it was last modified before its fields, and a table has its versioned
	// id (below); without it the stream is the one of 5.0.x.
	int projectType = readInt();
	bool marker = projectType == kProjectMarker;

	if (marker)
		projectType = readInt();

	_revision = readInt();
	int version = readInt();
	if (outVersion)
		*outVersion = version;

	// (a savegame of the game's own engine can have an older version than the data are brought to: its fields are all
	// in the schema as it is, which must not be rebuilt under the loaded objects)
	if (version != currentProjectVersion() && !(saveGame && version == savegameFormat().version)) {
		InitWithVersion(version);
		CreateTempData();
	}
	SetProjectType(projectType);
	SetRevision(_revision);

	for (const bin_structure &fileTable : root.children) {
		int description = (short)fileTable.id;

		// the file's own header fields and the "Game" object are not tables
		if (description == kProjectType || description == kRevision || description == kVersion)
			continue;

		if (description == kGame) {
			if (handler)
				handler->AddPendingEvent(new LoadSaveProgressEvent(-1, true));

			TVisionaireObject *main = _mainObject;
			TTypeGroup *typeGroup = main->GetData()->GetTypeGroupPtrNonConst();
			if (!typeGroup)
				continue;

			if (marker)
				main->SetLastModified(readInt());

			// (the original tests the file-reading flag, not the savegame flag, here)
			loadFields(this, main, typeGroup, fileTable, readFile, false);
			main->GetData()->Serialize(1, 1, 0, TCharHolder());
			if (!saveGame)
				typeGroup->OnInit(main);
			continue;
		}

		int identifier = GetTableIdentifierByDescription(description, true);
		if (identifier != 0x15 && loadingTablePass)
			continue;

		if (handler)
			handler->AddPendingEvent(new LoadSaveProgressEvent(identifier, true));

		int tableMarker = readInt();
		int versionedId = tableMarker == kProjectMarker ? readInt() : -1;

		TTable *table = nullptr;
		if (!GetTable(identifier, &table))
			continue;

		// (5.0.x set -1 here for every table; 5.3 only sets what the file has)
		if (!saveGame && versionedId >= 0)
			table->SetVersionedId(versionedId);

		TTypeGroup *typeGroup = table->GetTypeGroup();
		x_assert(typeGroup != nullptr, "false", kSourceFile, 0x3F7);
		if (!typeGroup)
			continue;

		int elements = readInt();
		for (int element = 0; element < elements && !g_binaryReadOverrun; element++) {
			TCharHolder name;
			load(name);

			int id = readInt();
			int order = readInt();
			int lastModified = readInt();

			TVisionaireObject *object = nullptr;
			if (saveGame && !table->IsActiveTable())
				object = GetObjectById(TId(id, table->GetIdentifier()));

			if (!object) {
				static TCharHolder emptyName;

				object = table->CreateObjectLoad(id);
				object->GetData()->Serialize(id, order, lastModified, emptyName);
				object->GetData()->GetNameNonConst().exchange(name);
			}

			// (the fields of a table are the children of its first child, the node of the type; the "Game" object
			// has them directly)
			if (!fileTable.children.empty())
				loadFields(this, object, typeGroup, fileTable.children[0], saveGame, true);

			if (!saveGame)
				typeGroup->OnInit(object);

			table->NotifyNewId(object->GetId24());
		}
	}

	if (loadingTablePass) {
		x_assert(_mainObject && _mainObject->GetData(), "false", kSourceFile, 0x491);
		if (_mainObject && _mainObject->GetData())
			_mainObject->GetData()->RemoveTempData();
	} else {
		membuf->ReleaseMemory();
	}

	return !g_binaryReadOverrun;
}

// ---------------------------------------------------------------------------------------------------------------------
// The writing side.

static void append(const void *data, unsigned long size) {
	membuf->AppendData(data, size);
	offset += size;
}

static void appendUShort(unsigned short value) {
	byte data[2];

	WRITE_LE_UINT16(data, value);
	append(data, 2);
}

static void appendInt(int value) {
	byte data[4];

	WRITE_LE_UINT32(data, value);
	append(data, 4);
}

// The id, the number of children and the children.
void writeStructure(bin_structure &structure) {
	unsigned short id = structure.id;
	unsigned short count = static_cast<unsigned short>(structure.children.size());

	appendUShort(id);
	appendUShort(count);

	for (bin_structure &child : structure.children)
		writeStructure(child);
}

// The bytes of the string, without a length.
void savec(const wxString &value) {
	Common::String text(value.mb_str());

	append(text.c_str(), text.size());
}

void save(int value) {
	appendInt(value);
}

void save(long value) {
	byte data[8];

	WRITE_LE_UINT64(data, (int64)value);
	append(data, 8);
}

void save(char value) {
	append(&value, 1);
}

void save(bool value) {
	char byte = value ? 1 : 0;

	append(&byte, 1);
}

void save(float value) {
	byte data[4];

	WRITE_LE_FLOAT32(data, value);
	append(data, 4);
}

// The length of the narrow string (without a terminator), then its bytes.
void save(const wxString &value) {
	Common::String text(value.mb_str());
	int length = static_cast<int>(text.size());

	appendInt(length);
	append(text.c_str(), text.size());
}

// The size (it includes the terminator) and the bytes.
void save(TCharHolder &value) {
	int length = static_cast<int>(value.size());

	appendInt(length);

	if (length > 0)
		append(value.mb_str(), static_cast<unsigned long>(length));
}

// The full path as a string.
void save(wxFileName &value) {
	save(value.GetFullPath());
}

void save(wxFileName value, int /*byValue*/) {
	save(value.GetFullPath());
}

void save(const wxPoint &value) {
	appendInt(value.x);
	appendInt(value.y);
}

void save(wxRect &value) {
	appendInt(value.x);
	appendInt(value.y);
	appendInt(value.width);
	appendInt(value.height);
}

// path, pause, name, position, transparency mode and colour (as load()).
void save(TSprite &value) {
	save(value.GetPathNonConst());
	save(value.GetPause());
	save(value.GetNameNonConst());

	wxPoint position = value.GetPosition();

	save(position.x);
	save(position.y);
	save(static_cast<int>(value.GetTransparency()));
	save(static_cast<int>(value.GetTransparentColor()));
}

// Id (24 bits, signed), table (a signed byte), the "any" and "parent" flags.
void save(TLink &value) {
	const TId &id = value.GetId();

	save(id.getId());
	save(static_cast<int>(static_cast<signed char>(id.getTable())));
	save(value.IsAnyLink());
	save(value.IsParentLink());
}

// The vector savers: an int count, then the elements.
void save(Std::vector<TLink> &values) {
	save(static_cast<int>(values.size()));

	for (TLink &link : values)
		save(link);
}

void save(Std::vector<wxRect> &values) {
	save(static_cast<int>(values.size()));

	for (wxRect &rect : values)
		save(rect);
}

void save(Std::vector<wxPoint> &values) {
	save(static_cast<int>(values.size()));

	for (wxPoint &point : values)
		save(point);
}

void save(Std::vector<TSprite> &values) {
	save(static_cast<int>(values.size()));

	for (TSprite &sprite : values)
		save(sprite);
}

void save(Std::vector<TCharHolder> &values) {
	save(static_cast<int>(values.size()));

	for (TCharHolder &text : values)
		save(text);
}

void save(Std::vector<float> &values) {
	save(static_cast<int>(values.size()));

	for (float value : values)
		save(value);
}

void save(Std::vector<bool> &values) {
	save(static_cast<int>(values.size()));

	for (bool value : values)
		save(value);
}

void save(Std::vector<int> &values) {
	save(static_cast<int>(values.size()));

	for (int value : values)
		save(value);
}

void save(Std::vector<wxString> &values) {
	save(static_cast<int>(values.size()));

	for (wxString &text : values)
		save(text);
}

// text, audio file, language id (as load()).
void save(Std::vector<TTextLanguage> &values) {
	save(static_cast<int>(values.size()));

	for (TTextLanguage &entry : values) {
		save(entry.text);
		save(entry.audioFile);
		save(entry.languageId);
	}
}

// As loadObject(); a path is normalised (the slashes) before it is written; the kind 5 and anything above 18 are
// asserted against.
void saveObject(void *data, int type) {
	switch (type) {
	case 0:
		save(GetRefBool(data));
		break;
	case 1:
		save(GetRefInt(data));
		break;
	case 2:
		save(GetRefString(data));
		break;
	case 3:
		if (GetRefPath(data).size() != 0)
			normalizepath(const_cast<char *>(GetRefPath(data).mb_str()));

		save(GetRefPath(data));
		break;
	case 4:
		save(GetRefFloat(data));
		break;
	case 6:
		save(GetRefVRect(data));
		break;
	case 7:
		save(GetRefVSprite(data));
		break;
	case 8:
		save(GetRefVPoint(data));
		break;
	case 9:
		save(GetRefVString(data));
		break;
	case 10:
		save(GetRefVInt(data));
		break;
	case 11:
		save(GetRefVPath(data));
		break;
	case 12:
		save(GetRefVFloat(data));
		break;
	case 20:
		save(GetRefVBool(data));
		break;
	case 13:
		save(GetRefPoint(data));
		break;
	case 14:
		save(GetRefRect(data));
		break;
	case 15:
		save(GetRefSprite(data));
		break;
	case 16:
		save(GetRefLink(data));
		break;
	case 17:
		save(GetRefLinks(data));
		break;
	case 18:
		save(GetRefVText(data));
		break;
	default:
		x_assert(false, "false", kSourceFile, 0x226);
		break;
	}
}

/** A schema node with these children. */
static bin_structure makeNode(unsigned short id) {
	bin_structure node;

	node.id = id;
	return node;
}

/** The sign-extended 24 bits (what the original writes of an id, an order and a time stamp). */
static int signExtend24(int value) {
	value &= 0xFFFFFF;

	if (value & 0x800000)
		value -= 0x1000000;

	return value;
}

// The buffer is then the stored file.
bool TVisionaire::BinarySave(const wxFileName &file, EventHandler *handler, bool saveGame, TProjectFileWriter *writer) {
	InitWithVersion(_version);
	membuf->Init(0x1E00000);
	offset = 0;

	int recordCount = 0;

	// A savegame holds only what the game's own engine knows; game data are written whole
	const SavegameFormat format = savegameFormat();
	const int numIds = saveGame ? format.numFieldIds : kVisionaireAdventureMax;
	const int version = saveGame ? format.version : _version;

	x_assert(!_mainObject->IsEmpty(), "MainObject->IsEmpty() == false", kSourceFile, 0x26C);

	bin_structure root = makeNode(kVisionaireAdventure);

	root.children.push_back(makeNode(kProjectType));
	root.children.push_back(makeNode(kRevision));
	root.children.push_back(makeNode(kVersion));

	if (_mainObject->IsEmpty()) {
		x_assert(false, "false", kSourceFile, 0x285);
		return false;
	}

	TTypeGroup *gameTypeGroup = _mainObject->GetData()->GetTypeGroupPtrNonConst();

	if (!gameTypeGroup) {
		x_assert(false, "false", kSourceFile, 0x285);
		return false;
	}

	if (handler)
		handler->AddPendingEvent(new LoadSaveProgressEvent(-1, true));

	gameTypeGroup->SetupNeededTypes(saveGame, false, true);

	bin_structure game = makeNode(kGame);

	for (TTypeData *type : gameTypeGroup->GetNeededTypes()) {
		if (type->GetDescription() < numIds)
			game.children.push_back(makeNode(static_cast<unsigned short>(type->GetDescription())));
	}

	root.children.push_back(game);

	for (TTable *table : _tableList) {
		TTypeGroup *typeGroup = table->GetTypeGroup();

		if (!typeGroup) {
			x_assert(false, "false", kSourceFile, 0x352);
			continue;
		}

		typeGroup->SetupNeededTypes(saveGame, false, true);

		if (!typeGroup->IsFittingSaveGameType(saveGame) || table->GetDescription() >= numIds)
			continue;

		bin_structure type = makeNode(static_cast<unsigned short>(typeGroup->GetDescription()));

		type.children.push_back(makeNode(kName));
		type.children.push_back(makeNode(kId));
		type.children.push_back(makeNode(kOrder));
		type.children.push_back(makeNode(kLastModified));

		for (TTypeData *field : typeGroup->GetNeededTypes()) {
			if (field->GetDescription() < numIds)
				type.children.push_back(makeNode(static_cast<unsigned short>(field->GetDescription())));
		}

		bin_structure tableNode = makeNode(static_cast<unsigned short>(table->GetDescription()));

		tableNode.children.push_back(type);
		root.children.push_back(tableNode);
	}

	writeStructure(root);

	save(_projectType);
	save(_revision);
	save(version);

	// the Game object
	if (!_mainObject->IsEmpty()) {
		TTypeGroup *typeGroup = _mainObject->GetData()->GetTypeGroupPtrNonConst();

		if (typeGroup) {
			typeGroup->SetupNeededTypes(saveGame, false, true);

			for (TTypeData *field : typeGroup->GetNeededTypes()) {
				if (field->GetDescription() < numIds)
					saveObject(_mainObject->GetData()->GetData(*field), static_cast<int>(field->GetType()));
			}
		}
	}

	// the tables
	for (TTable *table : _tableList) {
		if (handler)
			handler->AddPendingEvent(new LoadSaveProgressEvent(table->GetIdentifier(), true));

		TTypeGroup *typeGroup = table->GetTypeGroup();

		if (!typeGroup) {
			x_assert(false, "false", kSourceFile, 0x352);
			continue;
		}

		typeGroup->SetupNeededTypes(saveGame, false, true);

		if (!typeGroup->IsFittingSaveGameType(saveGame) || table->GetDescription() >= numIds)
			continue;

		save(0x06054AB5);

		int count = 0;

		for (TVisionaireObject *object : table->GetObjects()) {
			if (!object->IsTemporary() && object->GetData()) {
				recordCount++;
				count++;
			}
		}

		save(count);

		for (TVisionaireObject *object : table->GetObjects()) {
			if (object->IsTemporary() || !object->GetData())
				continue;

			TDataGroup *record = object->GetData();

			save(record->GetNameNonConst());
			save(signExtend24(object->GetId24()));
			save(signExtend24(object->GetOrder()));
			save(signExtend24(static_cast<int>(record->GetLastModified())));

			for (TTypeData *field : typeGroup->GetNeededTypes()) {
				if (field->GetDescription() < numIds)
					saveObject(record->GetData(*field), static_cast<int>(field->GetType()));
			}
		}

		if (handler)
			handler->AddPendingEvent(new LoadSaveProgressEvent(table->GetIdentifier(), true));
	}

	if (handler)
		handler->AddPendingEvent(new LoadSaveProgressEvent(wxString("Saving")));

	if (writer) {
		// The savegame: into the buffer of the writer.
		TBufferedProjectFileWriter *buffered = dynamic_cast<TBufferedProjectFileWriter *>(writer);

		if (buffered) {
			unsigned long length = membuf->GetLen();
			TMemoryBuffer &out = buffered->GetBufferNonConst();

			out.ClearMemory();
			byte header[16];

			memcpy(header, "VBIN", 4);
			WRITE_LE_UINT32(header + 4, recordCount);
			WRITE_LE_UINT32(header + 8, length);
			WRITE_LE_UINT32(header + 12, length);
			out.AppendData(header, 16);
			out.AppendData(membuf->GetData(), length);
		}
	} else {
		wxFile output;

		if (output.Open(file.GetFullPath(), wxString("wb"))) {
			byte header[16];

			memcpy(header, "VBIN", 4);
			WRITE_LE_UINT32(header + 4, recordCount);
			WRITE_LE_UINT32(header + 8, membuf->GetLen());
			membuf->Compress();
			WRITE_LE_UINT32(header + 12, membuf->GetLen());
			output.Write(header, 16);
			output.Write(membuf->GetData(), membuf->GetLen());
			output.Close();
		} else if (wxLog::loglevel >= 0) {
			wxLog::logexpanded("can't open %s", file.GetFullPath().mb_str().c_str());
		}
	}

	membuf->ClearMemory();
	membuf->ReleaseMemory();
	return true;
}

void initBinaryProjectReaderStatics() {
	membuf = new TMemoryBuffer();
}

void deinitBinaryProjectReaderStatics() {
	delete membuf;
	membuf = nullptr;
}

} // End of namespace Visionnaire

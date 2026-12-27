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

#ifndef VISIONNAIRE_DATASTRUCT_XML_PROJECT_READER_H
#define VISIONNAIRE_DATASTRUCT_XML_PROJECT_READER_H

// The original parses with rapidxml; baselib/xml_dom.h stands in for it.

#include "common/std/vector.h"
#include "visionnaire/baselib/t_char_holder.h"
#include "visionnaire/baselib/t_text_language.h"
#include "visionnaire/baselib/xml_dom.h"
#include "visionnaire/datastruct/t_sprite.h"
#include "visionnaire/datastruct/link.h"
#include "visionnaire/datastruct/vis_enums.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class EventHandler;
class TSignalSlot;
class TTable;
class TTypeGroup;
class TVedFile;
class TVisionaire;
class TVisionaireObject;

/** What parseNodes() carries from element to element (the original's class of the same name). */
class UserData {
public:
	UserData(TVisionaire *visionaire, bool saveGame, int rootTag, TLoadingTypeEnum loadingType, int *outVersion,
	         TSignalSlot *slot, EventHandler *handler, int tableCount);

	int state = 0;
	TVisionaire *visionaire;
	bool saveGame;
	int rootTag;
	int loadingType;
	bool loadingDone = false;
	int *outVersion;
	TVisionaireObject *object = nullptr;
	TTable *table = nullptr;
	TTypeGroup *typeGroup = nullptr;
	bool skip = false;
	int tableCount;
	int tablesRead = -1;
	int tableTag = -1;
	int objectTag = -1;
	int fieldTag = -1;
	int fieldType = -1;
	void *fieldData = nullptr;
	int itemTag = -1;
	bool error = false;
	const char *text = nullptr;
	size_t textLength = 0;
	// The lists of the field that is read: they keep their elements from field to field (index counts the ones in use).
	Std::vector<TTextLanguage> texts;
	Std::vector<int> ints;
	Std::vector<float> floats;
	Std::vector<bool> bools;                // (Night of the Rabbit: the booleans of a kBoolList field)
	Std::vector<wxPoint> points;
	Std::vector<wxRect> rects;
	Std::vector<TCharHolder> strings;
	Std::vector<TSprite> sprites;
	Std::vector<TCharHolder> paths;
	Std::vector<TLink> links;
	int index = 0;
	TSprite *sprite = nullptr;
	TSignalSlot *slot;
	EventHandler *handler;
};

class TXMLProjectReader {
public:
	explicit TXMLProjectReader(TVisionaire *visionaire) : _visionaire(visionaire) {
	}
	~TXMLProjectReader() = default;

	void Clear() {
	}

	/** Reads the elements from `node` on (the next ones as well) into the data. An error is noted in
	 *  `ud->error`. */
	static void parseNodes(XmlNode *node, UserData *ud);

	/** Reads XML text (a clipboard) as game data in one go. False if something was wrong. */
	bool ReadXMLDoc(const wxString &text);
	/** Reads a project or savegame file (decompressed and decrypted as its flags say). The loading type 0 keeps the
	 *  document for the type 1 that follows; `tableCount` is the number of tables of the project. */
	bool ReadXMLDoc(TVedFile &file, const wxString &password, int rootTag, TLoadingTypeEnum type, int *outVersion,
	                TSignalSlot *slot, EventHandler *handler, int tableCount);

private:
	TVisionaire *_visionaire;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_XML_PROJECT_READER_H

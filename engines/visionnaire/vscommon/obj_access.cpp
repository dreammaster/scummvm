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

#include "visionnaire/vscommon/obj_access.h"

#include "visionnaire/baselib/t_xml_names.h"
#include "visionnaire/datastruct/type_grp.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vstables/ts_text.h"
#include "visionnaire/vstables/tt_action.h"
#include "visionnaire/vstables/tt_button.h"
#include "visionnaire/vstables/tt_scene.h"
#include "visionnaire/vstables/tt_text.h"
#include "visionnaire/vstables/records.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/vscommon/objAccess.cpp";

static TVisionaireGame *s_game = nullptr;

void InitObjectAccess(TVisionaireGame *game) {
	s_game = game;
}

// The type group of the table (the order of the tables of TVisionaireGame::TVisionaireGame()).
TTypeGroup *GetTypeGroup(int table) {
	switch (table) {
	case -1:
		return &TTGame::GetTypeGroup();
	case 0:
		return &TTCharacter::GetTypeGroup();
	case 1:
		return &TTInterface::GetTypeGroup();
	case 2:
		return &TTButton::GetTypeGroup();
	case 3:
		return &TTFont::GetTypeGroup();
	case 4:
		return &TTScene::GetTypeGroup();
	case 5:
		return &TTPoint::GetTypeGroup();
	case 6:
		return &TTObject::GetTypeGroup();
	case 7:
		return &TTAction::GetTypeGroup();
	case 8:
		return &TTActionPart::GetTypeGroup();
	case 9:
		return &TTAnimation::GetTypeGroup();
	case 10:
		return &TTCondition::GetTypeGroup();
	case 11:
		return &TTDialog::GetTypeGroup();
	case 12:
		return &TTDialogPart::GetTypeGroup();
	case 13:
		return &TTSprite::GetTypeGroup();
	case 14:
		return &TTText::GetTypeGroup();
	case 15:
		return &TTCursor::GetTypeGroup();
	case 16:
		return &TTCommentSet::GetTypeGroup();
	case 17:
		return &TTOutfit::GetTypeGroup();
	case 18:
		return &TTLanguage::GetTypeGroup();
	case 19:
		return &TTTextLanguage::GetTypeGroup();
	case 20:
		return &TTValue::GetTypeGroup();
	case 21:
		return &TTLoading::GetTypeGroup();
	case 22:
		return &TTParticles::GetTypeGroup();
	case 23:
		return &TTParticleContainer::GetTypeGroup();
	case 24:
		return &TSText::GetTypeGroup();
	case 25:
		return &TSAction::GetTypeGroup();
	case 26:
		return &TSAnimation::GetTypeGroup();
	case 27:
		return &TTCommentSetEntry::GetTypeGroup();
	case 28:
		return &TTAnimationFrame::GetTypeGroup();
	case 29:
		return &TTWaySystem::GetTypeGroup();
	case 30:
		return &TTScript::GetTypeGroup();
	case 31:
		return &TTInterfaceClass::GetTypeGroup();
	case 32:
		return &TTActionArea::GetTypeGroup();
	case 33:
		return &TTAreaAction::GetTypeGroup();
	case 34:
		return &TTScriptVariable::GetTypeGroup();
	case 35:
		return &TTModel::GetTypeGroup();
	case 36:
		return &TTShader::GetTypeGroup();
	case 37:
		return &TTAudioBus::GetTypeGroup();
	case 38:
		return &TTEvent::GetTypeGroup();
	default:
		x_assert(false, "0", kSourceFile, 0x73);
		return nullptr;
	}
}

// "(%d,%d)" with the table and the id. (The original keeps the last 8 strings it made in a ring and gives out a
// pointer into it.)
static Common::U32String idString(int table, int id) {
	return Common::U32String::format("(%d,%d)", table, id);
}

Common::String IdStrStd(const TId &id) {
	Common::U32String text = idString(static_cast<signed char>(id.getTable()), id.getId());

	return Common::String(wxString(text).mb_str());
}

Common::String IdStrStd(const uint8 *id) {
	int value = id[0] + (id[1] << 8) + (static_cast<signed char>(id[2]) << 16);

	return Common::String(wxString(idString(static_cast<signed char>(id[3]), value)).mb_str());
}

wxString IdStr(const TId &id) {
	return wxString(idString(static_cast<signed char>(id.getTable()), id.getId()));
}

// The "any object" has its own id.
wxString IdStr(const TVisionaireObject &object) {
	if (object.IsAnyObject())
		return IdStr(*AnyId);

	const uint8 *id = object.GetId();

	return IdStr(TId(id[0] + (id[1] << 8) + (static_cast<signed char>(id[2]) << 16), id[3]));
}

wxString IdStr(const TVisObjRef &object) {
	if (object.IsAnyObject())
		return IdStr(*AnyId);

	const uint8 *id = object.GetId();

	return IdStr(TId(id[0] + (id[1] << 8) + (static_cast<signed char>(id[2]) << 16), id[3]));
}

/** The character at `index` of the text (0 at its end). */
static uint32 charAt(const Common::U32String &text, size_t index) {
	return index < text.size() ? text[index] : 0;
}

/** A piece of the text, as it is with the characters cut to a byte (what the original's narrow string
 *  from the range does). */
static Common::String narrow(const Common::U32String &text, size_t first, size_t last) {
	Common::String result;

	for (size_t i = first; i < last; i++)
		result += static_cast<char>(text[i]);

	return result;
}

bool FindObjectByNameRelative(const wxString &path, TVisObjRef &object, bool warn) {
	const Common::U32String text = path.ToU32String();
	size_t pos = 0;

	for (;;) {
		if (charAt(text, pos) == 0)
			return true;

		const uint8 *id = object.GetId();
		int table = static_cast<signed char>(id[3]);
		TTypeGroup *group = GetTypeGroup(table);

		if (charAt(text, pos) != '.') {
			if (wxLog::loglevel >= 0)
				wxLog::logexpanded("Expecting '.' before next field-name in path.");
			return false;
		}

		// the name of the field: after a `V` that is followed by a capital it is the name
		// without the V; it goes to the next '.' or '[' (or the end)
		size_t first = pos + 1;
		size_t last = first;

		if (charAt(text, first) == 'V') {
			uint32 next = charAt(text, first + 1);

			if (next > '@' && next <= 'Z')
				first++;
		}

		if (charAt(text, last) != '[' && charAt(text, last) != 0 && charAt(text, last) != '.') {
			last++;

			while (charAt(text, last) != '[' && charAt(text, last) != 0 && charAt(text, last) != '.')
				last++;
		}

		Common::String name = narrow(text, first, last);
		Common::U32String wideName = text.substr(first, last - first);

		// the field is first looked for with the name of the table before it (`SceneName`)
		Common::String withTable = Common::String(object.GetVisionaire()->GetTableNameSingular(table, true).mb_str()) + name;
		int field = TXMLNames::GetNrByUtf8Name(withTable.c_str());

		if (field == -1 || group->GetType(field, false) == static_cast<eTypeData>(-1))
			field = TXMLNames::GetNrByUtf8Name(name.c_str());

		TTypeData *typeData = group->GetTypeDataPtr(field);

		if (!typeData) {
			if (wxLog::loglevel >= 0)
				wxLog::logexpanded("Unknown data-field \"%s\".", wideName.encode().c_str());
			return false;
		}

		switch (typeData->GetType()) {
		case eTypeData::kLink:
			if (charAt(text, last) == '[') {
				if (wxLog::loglevel >= 0)
					wxLog::logexpanded("Field \"%s\" must not be indexed.", wideName.encode().c_str());
				return false;
			}

			object = object.GetLink(field);
			pos = last;
			break;
		case eTypeData::kLinkList: {
			if (charAt(text, last) != '[') {
				if (wxLog::loglevel >= 0)
					wxLog::logexpanded("Field is missing \"index\". You must give an object-name or a number in square-brackets.");
				return false;
			}

			size_t indexFirst = last + 1;
			size_t indexLast = indexFirst;

			while (charAt(text, indexLast) != ']' && charAt(text, indexLast) != 0)
				indexLast++;

			if (charAt(text, indexLast) != ']') {
				if (wxLog::loglevel >= 0)
					wxLog::logexpanded("Missing closing bracket.");
				return false;
			}

			wxString index(text.substr(indexFirst, indexLast - indexFirst));
			TVisObjRef from(object);

			if (!from.GetLinkByName(index, field, object)) {
				if (warn && wxLog::loglevel > 0)
					wxLog::logexpanded("Can't find object \"%s\" in field \"%s\".", index.mb_str().c_str(), wideName.encode().c_str());
				return false;
			}

			pos = indexLast + 1;
			break;
		}
		default:
			if (wxLog::loglevel >= 0)
				wxLog::logexpanded("Field \"%s\" is not a link-field.", wideName.encode().c_str());
			return false;
		}
	}
}

bool FindObjectByName(const wxString &path, TVisObjRef &object, bool warn) {
	const Common::U32String text = path.ToU32String();

	// the name of the table: up to the first '[' or '.'
	size_t end = 0;

	if (charAt(text, 0) != '[' && charAt(text, 0) != 0 && charAt(text, 0) != '.') {
		end = 1;

		while (charAt(text, end) != '[' && charAt(text, end) != 0 && charAt(text, end) != '.')
			end++;
	}

	wxString tableName(text.substr(0, end));
	int table = s_game->GetTableIdentifierByPluralName(tableName, true);

	if (table == -2) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("Path must start with a valid table-name.");
		return false;
	}

	if (table == -1) {
		if (charAt(text, end) == '[') {
			if (wxLog::loglevel >= 0)
				wxLog::logexpanded("Table \"Game\" must not be indexed. There is only one game-object.");
			return false;
		}

		object = s_game->GetGame();
	} else {
		if (charAt(text, end) != '[') {
			if (wxLog::loglevel >= 0)
				wxLog::logexpanded("Table is missing \"index\". You must give an object-name or a number in square-brackets.");
			return false;
		}

		size_t nameFirst = end + 1;

		end = nameFirst;

		while (charAt(text, end) != ']' && charAt(text, end) != 0)
			end++;

		if (charAt(text, end) != ']') {
			if (wxLog::loglevel >= 0)
				wxLog::logexpanded("Missing closing bracket.");
			return false;
		}

		wxString name(text.substr(nameFirst, end - nameFirst));

		if (!s_game->GetObjectByName(name, table, object)) {
			if (warn && wxLog::loglevel > 0)
				wxLog::logexpanded("Can't find object \"%s\" in table \"%s\".", name.mb_str().c_str(), tableName.mb_str().c_str());
			return false;
		}

		end++;
	}

	return FindObjectByNameRelative(wxString(text.substr(end)), object, warn);
}

// "(table,id)" is an id (a table of -1 is the game itself), anything else is a path.
bool FindObjectByNameOrId(const wxString &path, TVisObjRef &object, bool warn) {
	if (path.IsEmpty())
		return false;

	const Common::U32String text = path.ToU32String();

	if (text.firstChar() == '(' && text.lastChar() == ')') {
		int table = -1;
		int id = -1;

		sscanf(path.mb_str().c_str(), "(%d,%d)", &table, &id);

		TId objectId(id, table);
		bool isGame = static_cast<byte>(table) == 0xFF;

		// (-1,-1) is no object at all: it is found, and the reference is left as it is
		if (isGame && objectId.getId() == -1)
			return true;

		if (isGame) {
			object = s_game->GetGame();
			return true;
		}

		if (!s_game->GetObjectById(objectId, object, warn)) {
			object.Clear();
			return false;
		}

		return true;
	}

	if (!FindObjectByName(path, object, warn)) {
		object.Clear();
		return false;
	}

	return true;
}

int GetFieldId(const wxString &name) {
	Common::U32String text = name.ToU32String();

	return TXMLNames::GetNr(wxString(text.size() > 1 ? text.substr(1) : Common::U32String()));
}

} // End of namespace Visionnaire

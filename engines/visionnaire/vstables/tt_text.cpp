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

#include "visionnaire/vstables/tt_text.h"

#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/vstables/TTText.cpp";

// The two language ids: -1 until a language is set.
int TTText::s_languageId = -1;
int TTText::s_speechLanguageId = -1;
wxString *TTText::s_comment = nullptr;
bool TTText::s_showIdInTextNames = false;

// The id of a Languages-table (table number 0x12) object, -1 for anything else.
static bool languageIdOf(const TVisObjRef &language, int &id) {
	if (language.IsEmpty())
		return false;
	if (language.GetId()[3] != 0x12)
		return false;

	id = language.GetObjectPointer()->GetId24();
	return true;
}

void TTText::SetLanguage(const TVisObjRef &language) {
	int id;

	if (languageIdOf(language, id))
		s_languageId = id;
}

void TTText::SetSpeechLanguage(const TVisObjRef &language) {
	int id;

	if (languageIdOf(language, id))
		s_speechLanguageId = id;
}

static const TTextLanguage &findLanguage(const TTText &text, int languageId) {
	static TTextLanguage empty;

	Std::vector<TTextLanguage> *texts = nullptr;
	text.GetTexts(kTextTextLanguages, &texts);

	for (const TTextLanguage &entry : *texts) {
		if (entry.languageId == languageId)
			return entry;
	}
	return empty;
}

const TTextLanguage &TTText::GetTextLanguage() const {
	static TTextLanguage empty;

	if (IsEmpty()) {
		x_assert(false, "false", kSourceFile, 0x72);
		return empty;
	}
	return findLanguage(*this, s_languageId);
}

const TTextLanguage &TTText::GetTextLanguage(int languageId) const {
	static TTextLanguage empty;

	if (IsEmpty()) {
		x_assert(false, "false", kSourceFile, 0x87);
		return empty;
	}
	return findLanguage(*this, languageId);
}

TTextLanguage &TTText::GetTextLanguageOrCreate(int languageId) {
	static TTextLanguage empty;

	if (IsEmpty()) {
		x_assert(false, "false", kSourceFile, 0x9C);
		return empty;
	}

	Std::vector<TTextLanguage> *texts = nullptr;
	GetTexts(kTextTextLanguages, &texts);

	for (TTextLanguage &entry : *texts) {
		if (entry.languageId == languageId)
			return entry;
	}

	TTextLanguage created;
	created.languageId = languageId;
	texts->push_back(created);
	return texts->back();
}

wxString TTText::GetTextString() const {
	return wxString(GetTextLanguage().text);
}

void TTText::GetTextProperties(wxString &text, wxFileName &audioFile) const {
	const TTextLanguage &entry = GetTextLanguage();

	text = wxString(entry.text);
	if (s_speechLanguageId != -1)
		audioFile = GetTextLanguage(s_speechLanguageId).audioFile;
	else
		audioFile = entry.audioFile;
}

bool TTText::ReplaceValues(wxString &text, TVisionaire *visionaire) {
	Common::U32String string = text.ToU32String();

	for (;;) {
		size_t begin = string.find(Common::U32String("<v"));
		if (begin == Common::U32String::npos)
			break;

		size_t end = string.find('>', begin);
		if (end == Common::U32String::npos) {
			text = wxString(string);
			return false;
		}

		// <v=name> or <vi=name> (an integer), <vs=name> (a string)
		bool isInteger = true;
		size_t nameStart;
		if (string.size() > begin + 2 && string[begin + 2] == '=') {
			nameStart = begin + 3;
		} else if (string.size() - begin > 5 && string[begin + 3] == '=' &&
		           (string[begin + 2] == 'i' || string[begin + 2] == 's')) {
			isInteger = string[begin + 2] == 'i';
			nameStart = begin + 4;
		} else {
			text = wxString(string);
			return false;
		}

		wxString name(string.substr(nameStart, end - nameStart));
		TVisObjRef value;
		Common::U32String replacement;

		if (!visionaire->GetObjectByName(name, 0x14, value))
			replacement = "'?'";
		else if (isInteger)
			replacement = CONVTOSTR(value.GetInt(kValueInt)).ToU32String();
		else
			replacement = value.GetStr(kValueString).ToU32String();

		string.replace(begin, end - begin + 1, replacement);
	}

	text = wxString(string);
	return true;
}

void TTText::SetStaticTexts(const wxString &comment) {
	*s_comment = comment;
}

void TTText::initStatics() {
	TTText::s_comment = new wxString();
}

void TTText::deinitStatics() {
	delete TTText::s_comment;
	TTText::s_comment = nullptr;
}

} // End of namespace Visionnaire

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

#include "visionnaire/baselib/t_xml_names.h"

#include "visionnaire/baselib/xml_common.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vstables/xml_names_data.h"

namespace Visionnaire {

namespace {
bool g_xmlNamesScrambled = false;
Std::vector<wxString> *g_xmlNames = nullptr;
Std::vector<const char *> *g_xmlNamesUtf8 = nullptr;
Common::HashMap<Common::String, int> *g_xmlNamesMap = nullptr;
}

bool TXMLNames::IsScrambled() {
	return g_xmlNamesScrambled;
}

void TXMLNames::SetScrambled(bool scrambled) {
	g_xmlNamesScrambled = scrambled;
}

void TXMLNames::CleanUp() {
	for (const char *name : *g_xmlNamesUtf8)
		free(const_cast<char *>(name));
	g_xmlNamesUtf8->clear();
	g_xmlNames->clear();
	g_xmlNamesMap->clear();
	g_xmlNamesScrambled = false;
}

bool TXMLNames::IsEmpty() {
	return g_xmlNames->empty();
}

const wxString &TXMLNames::GetString(int id) {
	static const wxString emptyString;

	if (id > 0 && id <= (int)g_xmlNames->size())
		return (*g_xmlNames)[id - 1];
	return emptyString;
}

const char *TXMLNames::GetStringUtf8(int id) {
	if (id > 0 && id <= (int)g_xmlNamesUtf8->size())
		return (*g_xmlNamesUtf8)[id - 1];
	return "";
}

int TXMLNames::GetNr(const wxString &name) {
	Common::String narrow((const char *)name.mb_str());
	auto it = g_xmlNamesMap->find(narrow);
	return (it == g_xmlNamesMap->end()) ? -1 : it->_value;
}

int TXMLNames::GetNrByUtf8Name(const char *name) {
	if (name[0] == 'T' && name[1] >= '0' && name[1] <= '9') {
		int id = (int)dtol(name + 1);

		// The names of the data of 2009 are T<id> with the ids of that build, which has 48 ids less than the later engines from 52 on (the
		// later ones put 48 names (the savegame, the clipboard) before the first of the project's own).
		if (g_engineVersion == EngineVersion::k2009 && id >= 52)
			id += 48;

		return id;
	}

	auto it = g_xmlNamesMap->find(name);
	return (it == g_xmlNamesMap->end()) ? -1 : it->_value;
}

// The third argument is never read.
bool TXMLNames::AddXMLName(const wxString &name, int id, bool /*readable*/) {
	if (id - 1 != (int)g_xmlNames->size()) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("AddXMLName failed: %s", name.mb_str().c_str());
		return false;
	}

	g_xmlNames->push_back(name);
	const char *narrow = scumm_strdup(name.mb_str());
	g_xmlNamesUtf8->push_back(narrow);
	(*g_xmlNamesMap)[narrow] = id;
	return true;
}

// Ids 1-58 by name, then ids 59-99 all as "DSunused" (a loop).
void TXMLNames::InitXMLNamesIntern() {
	if (!g_xmlNames->empty())
		return;

	int id = 1;
	for (const char *name : kInternXMLNames) {
		// field 3 (kTop) is named "t" before 5.3
		if (id == 3 && g_engineVersion < EngineVersion::k53)
			name = "t";

		AddXMLName(wxString(name), id++, false);
	}
	for (; id < 100; id++)
		AddXMLName(wxString("DSunused"), id, false);
}

void initTXmlNamesStatics() {
	g_xmlNames = new Std::vector<wxString>();
	g_xmlNamesMap = new Common::HashMap<Common::String, int>();
	g_xmlNamesUtf8 = new Std::vector<const char *>();
}

void deinitTXmlNamesStatics() {
	delete g_xmlNamesUtf8;
	g_xmlNamesUtf8 = nullptr;
	delete g_xmlNamesMap;
	g_xmlNamesMap = nullptr;
	delete g_xmlNames;
	g_xmlNames = nullptr;
}

} // End of namespace Visionnaire

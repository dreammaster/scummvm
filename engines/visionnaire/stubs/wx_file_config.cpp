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

#include "visionnaire/stubs/wx_file_config.h"

namespace Visionnaire {

wxFileConfig::wxFileConfig(const wxFileName &file, bool /*useUtf8*/) {
	wxFile input(file.GetFullPath());
	Common::Array<char> data(input.Length());

	if (!data.empty())
		parse(Common::String(data.data(), input.Read(data.data(), data.size())));
}

bool wxFileConfig::Read(const wxString &key, wxString *value, const char *def) const {
	Entries::const_iterator found = _entries.find(key.ToU32String());

	if (found == _entries.end()) {
		// a key that the file keeps in a group is found by its own name too (the first such one)
		const wxString tail = wxString("/") + key;

		for (found = _entries.begin(); found != _entries.end(); ++found) {
			const wxString name(found->_key);

			if (name.Length() > tail.Length() && name.Mid(name.Length() - tail.Length()).Cmp(tail) == 0)
				break;
		}
	}

	if (found != _entries.end()) {
		*value = wxString(found->_value);
		return true;
	}

	if (def)
		*value = wxString(def);
	return false;
}

void wxFileConfig::parse(const Common::String &text) {
	wxString group;
	size_t start = 0;

	while (start < text.size()) {
		size_t end = text.find('\n', start);

		if (end == Common::String::npos)
			end = text.size();

		Common::String line(text.c_str() + start, end - start);

		start = end + 1;
		line.trim();
		if (line.empty() || line[0] == ';' || line[0] == '#')
			continue;

		if (line[0] == '[') {
			const size_t close = line.find(']');

			group = wxString(close == Common::String::npos ? line.substr(1) : line.substr(1, close - 1));
			if (!group.IsEmpty())
				group += "/";
			continue;
		}

		const size_t equals = line.find('=');

		if (equals == Common::String::npos)
			continue;

		Common::String key = line.substr(0, equals);
		Common::String value = line.substr(equals + 1);

		key.trim();
		value.trim();
		if (value.size() >= 2 && value.firstChar() == '"' && value.lastChar() == '"')
			value = value.substr(1, value.size() - 2);

		_entries[(group + wxString(key)).ToU32String()] = wxString(value).ToU32String();
	}
}

} // End of namespace Visionnaire

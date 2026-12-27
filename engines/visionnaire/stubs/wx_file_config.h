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

#ifndef VISIONNAIRE_STUBS_WX_FILE_CONFIG_H
#define VISIONNAIRE_STUBS_WX_FILE_CONFIG_H

// The part of wxFileConfig that the plugin loader uses: a configuration file of lines `key=value`, with groups in
// [brackets].

#include "common/std/map.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class wxFileConfig {
public:
	wxFileConfig() {}

	/** The bytes of a file. */
	wxFileConfig(const char *buffer, size_t size, bool /*useUtf8*/) {
		if (buffer)
			parse(Common::String(buffer, size));
	}

	/** A file by its name (an unreadable one gives no keys). */
	wxFileConfig(const wxFileName &file, bool /*useUtf8*/);

	/** The value of `key` (in the group of its path: "Group/Key"), or `def` and false when there is none. */
	bool Read(const wxString &key, wxString *value, const char *def = nullptr) const;

private:
	typedef Std::map<Common::U32String, Common::U32String> Entries;

	Entries _entries;

	void parse(const Common::String &text);
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_STUBS_WX_FILE_CONFIG_H

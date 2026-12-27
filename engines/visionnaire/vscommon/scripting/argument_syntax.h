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

#ifndef VISIONNAIRE_VSCOMMON_SCRIPTING_ARGUMENT_SYNTAX_H
#define VISIONNAIRE_VSCOMMON_SCRIPTING_ARGUMENT_SYNTAX_H

// What a command of the scripts takes.

#include "common/std/map.h"
#include "common/std/vector.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vscommon/scripting/argument.h"

namespace Visionnaire {

/** A flag of a command. */
struct TArgFlagSyntax {
	/** The number of the flag in the order they were added. */
	int index = 0;
	wxString shortName;
	wxString longName;
	bool mandatory = false;
	TArgType type = TArgType::kNone;
};

class TArgSyntax {
public:
	/** Adds an argument. A mandatory argument can only come before the optional ones (else it is added as an
	 *  optional one, and logged). */
	bool AddArg(TArgType type, bool mandatory);
	/** Adds a flag: the names must be of 1 to 3 and of 4 or more letters, the short name must be new. */
	bool AddFlag(const wxString &shortName, const wxString &longName, TArgType type, bool mandatory);

	/** Gives the long name of the flag whose short name is `name` (and puts it in `name`), or false. */
	bool GetLongFlagName(wxString &name) const;
	/** Gives the short name of the flag whose long name is `name`. */
	bool GetShortFlagName(wxString &name) const;

	/** The number of the mandatory arguments (the first ones). */
	int GetMinArgs() const {
		return _minArgs;
	}
	const Std::vector<TArgType> &GetArgTypes() const {
		return _args;
	}
	const Std::vector<TArgFlagSyntax> &GetFlags() const {
		return _flags;
	}
	/** The oldest version of the editor that has the command (kept as it is given; nothing uses it). */
	void SetMinVersion(const wxString &version) {
		_minVersion = version;
	}

private:
	Std::vector<TArgType> _args;
	int _minArgs = 0;
	Std::vector<TArgFlagSyntax> _flags;
	Std::unordered_map<Common::U32String, size_t> _byShortName;
	Std::unordered_map<Common::U32String, size_t> _byLongName;
	wxString _minVersion;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_SCRIPTING_ARGUMENT_SYNTAX_H

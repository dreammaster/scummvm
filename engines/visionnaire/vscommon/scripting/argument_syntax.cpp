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

#include "visionnaire/vscommon/scripting/argument_syntax.h"

#include "visionnaire/utils/diagnostics.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/vscommon/scripting/argumentSyntax.cpp";

bool TArgSyntax::AddArg(TArgType type, bool mandatory) {
	x_assert(type != TArgType::kNone, "arg != A_NONE", kSourceFile, 0x83);

	_args.push_back(type);

	if (mandatory) {
		if (_minArgs + 1 >= static_cast<int>(_args.size())) {
			_minArgs++;
		} else if (wxLog::loglevel >= 0) {
			wxLog::logexpanded("Can't add mandatory argument after optional argument (argument added as optional).");
		}
	}

	return true;
}

bool TArgSyntax::AddFlag(const wxString &shortName, const wxString &longName, TArgType type, bool mandatory) {
	x_assert(type != TArgType::kNone, "argType != A_NONE", kSourceFile, 0x60);

	if (shortName.IsEmpty() || longName.IsEmpty()) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("You must specify both short and long name for the flag.");
		return false;
	}

	// (the message of the original is in German: the short name has to be at most 3 letters, the long name at least 4)
	if (shortName.Length() > 3 || longName.Length() <= 3) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("Der Kurzname darf max. 3 Zeichen, der Langname muss mind. 4 Zeichen lang sein.");
		return false;
	}

	if (_byShortName.contains(shortName.ToU32String())) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("The flag \"%s\" already exists.", shortName.mb_str().c_str());
		return false;
	}

	TArgFlagSyntax flag;

	flag.index = static_cast<int>(_flags.size());
	flag.shortName = shortName;
	flag.longName = longName;
	flag.mandatory = mandatory;
	flag.type = type;
	_flags.push_back(flag);
	_byShortName[shortName.ToU32String()] = _flags.size() - 1;
	_byLongName[longName.ToU32String()] = _flags.size() - 1;
	return true;
}

bool TArgSyntax::GetLongFlagName(wxString &name) const {
	auto found = _byShortName.find(name.ToU32String());

	if (found == _byShortName.end())
		return false;

	name = _flags[found->_value].longName;
	return true;
}

bool TArgSyntax::GetShortFlagName(wxString &name) const {
	auto found = _byLongName.find(name.ToU32String());

	if (found == _byLongName.end())
		return false;

	name = _flags[found->_value].shortName;
	return true;
}

} // End of namespace Visionnaire

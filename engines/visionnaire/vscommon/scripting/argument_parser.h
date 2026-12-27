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

#ifndef VISIONNAIRE_VSCOMMON_SCRIPTING_ARGUMENT_PARSER_H
#define VISIONNAIRE_VSCOMMON_SCRIPTING_ARGUMENT_PARSER_H

// Reads the arguments of a call of a command from the Lua stack, as its syntax (TArgSyntax) says.

#include "common/std/map.h"
#include "common/std/vector.h"
#include "common/ustr.h"
#include "visionnaire/vscommon/scripting/argument.h"
#include "visionnaire/vscommon/scripting/argument_syntax.h"

namespace Visionnaire {

// The type of the Lua value at `index` (the stack of the game's Lua state) for ConvertArgumentFromLua() with
// kAny.
bool IsPointArgument(int index);
bool IsRectArgument(int index);
bool IsSpriteArgument(int index);
bool IsTextArgument(int index);
TArgType GetArgumentType(int index);
/** Whether the table at `index` has the key `flags`. */
bool IsArgumentFlags(int index);
/** Reads the Lua value at `index` as `type`; false when it is not one (or cannot be converted). */
bool ConvertArgumentFromLua(TArgument &argument, TArgType type, int index);

/** The names of the types for the messages of the parser. (The original has none for text and the list of texts, so
 *  the names after `rect` are of the type before: kept.) */
const char *ArgTypeName(TArgType type);

class TArgParser {
public:
	~TArgParser();

	/** Drops the arguments. */
	void Clear();
	/** Reads the call on the Lua stack; false (with a message) when it does not fit the syntax. */
	bool ParseArguments(const TArgSyntax &syntax);

	/** The argument of a flag, from its short or long name (a name of up to 3 letters is a short one); null if not
	 *  given. */
	const TArgument *FindFlagArgument(wxString name) const;
	/** Whether the flag `e` (edit) is given and true. */
	bool IsEdit() const;
	/** The long name of the flag at `position` (in the order they were given). */
	bool GetFlagName(size_t position, wxString &name) const;
	bool GetFlagArgument(const wxString &name, const TArgument **argument) const;
	bool GetArgument(size_t position, const TArgument **argument) const;
	/** The number of positional arguments given. */
	size_t GetArgumentCount() const {
		return _arguments.size();
	}

private:
	const TArgSyntax *_syntax = nullptr;
	Std::unordered_map<Common::U32String, TArgument *> _flags;
	Std::vector<Common::U32String> _flagOrder;
	Std::vector<TArgument *> _arguments;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_SCRIPTING_ARGUMENT_PARSER_H

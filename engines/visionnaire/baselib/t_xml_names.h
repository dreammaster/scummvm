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

#ifndef VISIONNAIRE_BASELIB_T_XML_NAMES_H
#define VISIONNAIRE_BASELIB_T_XML_NAMES_H

#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TXMLNames {
public:
	static bool IsScrambled();
	static void SetScrambled(bool scrambled);

	/** Frees the name tables (the hash map itself is left alone, as in the
	 *  original). */
	static void CleanUp();

	/** The wide name for a 1-based id, or an empty string if out of range. */
	static const wxString &GetString(int id);
	/** The narrow UTF-8 name for a 1-based id, or "" if out of range. */
	static const char *GetStringUtf8(int id);

	/** The id registered for a name, or -1. */
	static int GetNr(const wxString &name);
	/** Like GetNr(), but for a narrow name; a name of the form "T<digit>..."
	 *  is not looked up and is instead read as the number after the "T". */
	static int GetNrByUtf8Name(const char *name);

	/** Registers the next name; `id` must be the current name count + 1,
	 *  otherwise "AddXMLName failed: <name>" is logged and false returned. */
	static bool AddXMLName(const wxString &name, int id, bool readable);

	/** Registers ids 1-99 (once). */
	static void InitXMLNamesIntern();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_T_XML_NAMES_H

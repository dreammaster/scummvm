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

#ifndef VISIONNAIRE_BASELIB_T_TEMP_FILE_H
#define VISIONNAIRE_BASELIB_T_TEMP_FILE_H

#include "common/std/vector.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TTempFile {
public:
	// The name is the temp directory plus `name` plus `ext`, concatenated with
	// nothing between them (so callers choose what the pieces contain), made
	// absolute/normalized. The file itself isn't created.
	static wxFileName AddTempFile(const wxString &name, const wxString &ext);
	// Removes every file AddTempFile() recorded (ignoring failures).
	static void DeleteTempFiles();

private:
	static Std::vector<Common::U32String> *s_tempFiles;

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_T_TEMP_FILE_H

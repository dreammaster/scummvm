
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

#ifndef VISIONNAIRE_CONSOLE_H
#define VISIONNAIRE_CONSOLE_H

#include "gui/debugger.h"

namespace Visionnaire {

class TComposedFile;
class TMemoryBuffer;
class wxString;

class Console : public GUI::Debugger {
private:
	/** Lists the archives of the game. */
	bool Cmd_archives(int argc, const char **argv);
	/** Lists the files in an archive. */
	bool Cmd_files(int argc, const char **argv);
	/** Writes files of an archive to the "dumps" folder. */
	bool Cmd_extract(int argc, const char **argv);
	/** Shows a picture of an archive on the screen. */
	bool Cmd_picture(int argc, const char **argv);

	bool openArchive(TComposedFile &archive, const char *path);
	/** Reads a file of an archive, decrypted and unpacked. */
	bool readEntry(TComposedFile &archive, int index, const wxString &name, TMemoryBuffer &data);

public:
	Console();
	~Console() override;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_CONSOLE_H

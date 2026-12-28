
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

#include "common/std/vector.h"
#include "gui/debugger.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vsplayer/t_paint_control.h"

namespace Visionnaire {

class TCAnimation;
class TComposedFile;
class TFile;
class TFontManager;
class TMemoryBuffer;
class TSoundManager;
class TTable;
class TVisionaireGame;
class TVisionaireObject;

class Console : public GUI::Debugger {
private:
	TVisionaireGame *_project = nullptr;
	bool _luaOpened = false;
	TFontManager *_fonts = nullptr;
	TPaintControl _control;
	// What drawFrame() shows
	int _shownFont = -1;
	wxString _shownText;
	TCAnimation *_animation = nullptr;
	TSoundManager *_sounds = nullptr;
	Std::vector<wxString> _soundFiles;

	/** Lists the archives of the game. */
	bool Cmd_archives(int argc, const char **argv);
	/** Lists the files in an archive. */
	bool Cmd_files(int argc, const char **argv);
	/** Writes files of an archive to the "dumps" folder. */
	bool Cmd_extract(int argc, const char **argv);
	/** Shows a picture of an archive on the screen. */
	bool Cmd_picture(int argc, const char **argv);
	/** Loads the project of the game and lists its tables. */
	bool Cmd_project(int argc, const char **argv);
	/** Lists the objects of a table of the project. */
	bool Cmd_objects(int argc, const char **argv);
	/** Shows the fields of an object of the project. */
	bool Cmd_object(int argc, const char **argv);
	/** Loads the scripts of the project without running them, and lists the errors. */
	bool Cmd_scripts(int argc, const char **argv);
	/** Runs a piece of Lua with the project loaded, and shows its results. */
	bool Cmd_lua(int argc, const char **argv);

	/** Lists the fonts of the project. */
	bool Cmd_fonts(int argc, const char **argv);
	/** Shows a text in a font of the project. */
	bool Cmd_text(int argc, const char **argv);
	/** Plays an animation of the project. */
	bool Cmd_animation(int argc, const char **argv);

	/** Lists the sound files that the project names. */
	bool Cmd_sounds(int argc, const char **argv);
	/** Plays or stops a sound of the list, or shows the sounds that play. */
	bool Cmd_sound(int argc, const char **argv);

	bool loadProject();
	/** Opens the archives of the scenes, characters and interfaces that the project names. */
	void openArchives(const wxString &password);
	/** Loads the project and makes the Lua state for it. */
	bool openLua();
	/** Loads the project, sets the screen to its size and makes its fonts. */
	bool openGraphics();
	/** Loads the project, makes the sound manager and finds the sounds. */
	bool openSounds();
	/** Loads the script in a field of the object; false (and the error is shown) when it is not right. */
	bool checkScript(const TVisionaireObject &object, int field);
	/** The table with the number or name `text`, null if there is none. */
	TTable *findTable(const char *text);
	/** The object of the table with the id, null (and that is shown) if there is none. */
	TVisionaireObject *findObject(int table, int id);

	bool openArchive(TComposedFile &archive, const char *path);
	/** Opens a file of an archive, in its volume if the game has them. */
	bool openEntry(TFile &file, TComposedFile &archive, int index, const wxString &name);
	/** Reads a file of an archive, decrypted and unpacked. */
	bool readEntry(TComposedFile &archive, int index, const wxString &name, TMemoryBuffer &data);

public:
	Console();
	~Console() override;

	/** Lets go of the project and of everything made from it. */
	void close();
	/** Draws the text or animation that the commands show; false when there is none. */
	bool drawFrame();
	/** Ends the showing of a text or an animation. */
	void clearFrame();
	/** Lets the sound manager go on; called for each frame. */
	void updateSounds();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_CONSOLE_H

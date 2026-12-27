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

#ifndef VISIONNAIRE_VSTABLES_VISIONAIRE_GAME_H
#define VISIONNAIRE_VSTABLES_VISIONAIRE_GAME_H

// Heap-allocated and owned by TGameControl; exposed via GetVisionaire()/GetGameSystem().

#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/vis_obj_ref.h"

namespace Visionnaire {

class TVisionaireGame : public TVisionaire {
public:
	TVisionaireGame();

	// Registers the data-field XML names (ids 100 up) with TXMLNames, after TXMLNames:: InitXMLNamesIntern() has
	// registered ids 1-99; runs once. Called by the constructor.
	static void InitXMLNames();
	/** Builds the field lookup table and every record type. */
	void InitWithVersion(int versionLow) override;
	/** Creates the main object and runs its default-value callback. */
	bool NewGame();

	/**
	 * Loads the game data (a project file); the file is looked up by name in the current directory, or
	 * `relativeToFile` makes that directory the file's own.
	 */
	bool LoadDataGame(const wxFileName &file, const wxString &extra, TLoadingTypeEnum type,
	                  bool relativeToFile, TSignalSlot *slot, EventHandler *handler);
	/** Loads a savegame's data over the loaded game. */
	bool LoadSaveGame(const wxFileName &file, const wxString &extra);

	/** Brings game data of an older file version up to date (`allAtOnce`: the file
	 *  was loaded in one go, type 2). */
	bool UpdateVersion(int version, bool allAtOnce);
	/** The same for a savegame's data. */
	bool UpdateVersionGame(int version);
};

void SaveGlobalScriptVariables(TVisionaireGame &game);
void LoadGlobalScriptVariables(TVisionaireGame &game);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSTABLES_VISIONAIRE_GAME_H

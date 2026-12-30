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

#ifndef VISIONNAIRE_VSPLAYER_MANAGED_TM_SAVEGAME_H
#define VISIONNAIRE_VSPLAYER_MANAGED_TM_SAVEGAME_H

#include "common/std/vector.h"
#include "visionnaire/vsplayer/managed/t_managed_object.h"
#include "visionnaire/baselib/xml_writer.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/graphicslib/picture.h"

namespace Visionnaire {

class TVisionaireGame;

class TMSavegame : public TManagedObject {
public:
	TMSavegame(bool isBookmark, int slot, int width, int height, TVisionaireGame *game);
	~TMSavegame() override;

	void GetActionList(TVList &/*outActions*/) const override {
	}
	void ExecuteEvent(TGEventInfo &/*info*/) override {
	}

	void SetActive(bool active) override;
	void Draw() override;

	// Places this slot's screenshot and title: the screenshot at the rect's
	// top-left, the title at the rect's left edge (plus the centring offset)
	// and bottom.
	void SetScreenshotRect(const wxRect &rect);
	void DrawText();

	static void InitSaveGamePath();

	wxString GetSavegameComposedFile() const;
	void SetSaveDataOnline(bool /*online*/) {
	}
	int GetSavegameNr() const;
	/** The title of the save, as CheckVisPaths() read it. */
	const wxString &GetName() const {
		return _displayName;
	}
	// "<savegame dir>/savegame" or "/bookmark", then the slot number (zero
	// padded to two digits) and ".dat".
	wxString GetFileName() const;

	// Taking the scene to be named: the scene's language-specific name followed by the current local date and
	// time, "name 3.10.2026, 14:05h".
	static wxString MakeSaveGameName(const TVisObjRef &scene);
	// Takes a screenshot of the current frame, scaled to this slot's size,
	// and saves it to `file`.
	bool SaveSnapShot(const wxFileName &file);
	// Re-reads this slot's title and composed file name from its savegame.
	void CheckVisPaths();

	bool Delete();
	bool Exists() const;
	// True if the savegame directory holds at least one "savegame*.*" file.
	static bool SavegameExists();
	/** Writes ScummVM's description and thumbnail after the archive. */
	void AppendTrailer(const wxString &description) const;
	// Writes this slot out: the writer's data (plus, for a real savegame, its
	// screenshot) into a composed file under the savegame directory.
	bool SaveGame(const TBufferedProjectFileWriter &writer);
	// The slot numbers of every savegame file on disk, ascending; false if
	// there are none.
	static bool GetExistingSaveGames(Std::vector<int> &outSlots);

	static void ClearSaveGamePath() {
		*s_strSaveGamePath = wxString();
	}

private:
	static wxString *s_strSaveGamePath;

	TPictureIO _picture;
	bool _screenshotUnavailable = false;
	wxString _displayName;
	wxString _composedFile;
	wxPoint _textPos;
	int _fontId = -1;
	int _textOffsetX = -1;
	int _slot;
	int _width;
	int _height;
	TVisionaireGame *_game;
	bool _isBookmark;

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_MANAGED_TM_SAVEGAME_H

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

#include "common/algorithm.h"
#include "common/savefile.h"
#include "engines/metaengine.h"
#include "visionnaire/visionnaire.h"
#include "visionnaire/vsplayer/managed/tm_savegame.h"

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vscommon/font_manager.h"
#include "visionnaire/baselib/t_composed_file_manager.h"
#include "visionnaire/vsplayer/t_game_client_sdk.h"
#include "visionnaire/vsplayer/tg_scene.h"
#include "visionnaire/baselib/t_standard_paths.h"
#include "visionnaire/vstables/tt_scene.h"
#include "visionnaire/baselib/t_temp_file.h"
#include "visionnaire/baselib/composed_file.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vstables/visionaire_game.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

static wxString slotText(int number) {
	return wxString(Common::String::format("%d", number));
}

static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

wxString *TMSavegame::s_strSaveGamePath = nullptr;

// The screenshot is addressed by a sprite path that names a file inside the slot's composed savegame file
// ("vtp_savepic<slot>.webp"; the "#g#-01#00001#" suffix is the sprite path's own embedded settings, parsed by
// TSprite); the slot starts out inactive.
TMSavegame::TMSavegame(bool isBookmark, int slot, int width, int height, TVisionaireGame *game)
	: _slot(slot), _width(width), _height(height), _game(game), _isBookmark(isBookmark) {
	_active = false;

	wxString name = wxString("vtp_savepic") + slotText(_slot) + wxString(".webp#g#-01#00001#");
	wxFileName path;
	path.SetFullName(name);
	_picture.SetPath(TCharHolder(path.GetFullPath()));
	_picture.SetTransparency(static_cast<eTransparencyMode>(0), 0);
}

TMSavegame::~TMSavegame() {
	graphics->RemoveFromCache(_picture.GetSpriteName());
}

void TMSavegame::InitSaveGamePath() {
	TStandardPaths paths;
	*s_strSaveGamePath = wxString(paths.GetSavegamePath());

	if (!wxDir::Exists(*s_strSaveGamePath))
		wxFileName::Mkdir(*s_strSaveGamePath, 0777, 1);
}

wxString TMSavegame::GetSavegameComposedFile() const {
	return _composedFile;
}

int TMSavegame::GetSavegameNr() const {
	return _slot;
}

wxString TMSavegame::GetFileName() const {
	wxString name = *s_strSaveGamePath;
	name += _isBookmark ? wxString("/bookmark") : wxString("/savegame");
	if (_slot <= 9)
		name += wxString("0");
	name += slotText(_slot);
	name += wxString(".dat");
	return name;
}

// Draws the slot's screenshot.
void TMSavegame::Draw() {
	// only tried once: a save may have no screenshot
	if (!_picture.RefreshSprite(false) && !_screenshotUnavailable) {
		wxString pictureName = wxString("vtp_savepic") + slotText(_slot) + wxString(".webp#g#-01#00001#");
		wxFileName pictureFile(pictureName.ToU32String());
		pictureFile.NormalizePath();
		_picture.SetPath(TCharHolder(pictureFile.GetFullPath()));

		wxFileName saveFile(GetFileName().ToU32String());
		saveFile.NormalizePath();
		if (TComposedFileManager::SetSavegameFile(saveFile, wxString("SAVEGAMEPWD30"))) {
			_picture.LoadPicture(_picture.GetPath(), TPictureIO::eLoadSetting::Normal);
		} else {
			wxFileName saveFileNoPassword(GetFileName().ToU32String());
			saveFileNoPassword.NormalizePath();
			if (TComposedFileManager::SetSavegameFile(saveFileNoPassword, wxString()))
				_picture.LoadPicture(_picture.GetPath(), TPictureIO::eLoadSetting::Normal);
			else
				_screenshotUnavailable = true;
		}

		if (!_picture.RefreshSprite(false))
			_screenshotUnavailable = true;
	}
	_picture.Draw(1.0f, 0xFFFFFFFF);
}

// A slot only changes state when the request differs from its current one, and a bookmark never does.
// Deactivating releases the screenshot (sprite, cache entry and path).
void TMSavegame::SetActive(bool active) {
	if (_active == active)
		return;
	if (_isBookmark)
		return;

	if (!active) {
		_picture.RemoveSprite();
		graphics->RemoveFromCache(_picture.GetSpriteName());
		_picture.SetPath(TCharHolder(""));
		_screenshotUnavailable = false;
		_active = active;
		return;
	}

	wxFileName saveFile(GetFileName().ToU32String());
	saveFile.NormalizePath();
	if (TComposedFileManager::SetSavegameFile(saveFile, *passwd)) {
		TVisObjRef font = gameControl()->GetScene()->GetRef().GetLink(kSceneSavegameFont);
		if (!font.IsEmpty()) {
			TVisionaireGame game;
			wxString dataName = wxString("vtp_savedata") + slotText(_slot) + wxString(".xml#g#-01#00000#");
			wxFileName dataPath;
			dataPath.SetFullName(dataName);
			wxFileName dataFile(dataPath.GetFullPath().ToU32String());
			dataFile.NormalizePath();
			game.LoadSaveGame(dataFile, *passwd);

			_displayName = game.GetGame().GetStr(kGameSaveGameName);
			_composedFile = wxFileName(game.GetGame().GetPath(kGameComposedFile)).GetFullName();
			TVisObjRef fontLink = game.GetGame().GetLink(kGameCurrentScene);
			_fontId = *reinterpret_cast<const int *>(fontLink.GetId());

			TFontManager *fonts = gameControl()->GetFontManager();
			fonts->SetCurrentFont(font);
			wxPoint textSize;
			fonts->GetTextDimension(_displayName, textSize);
			_textOffsetX = (_width >> 1) - (textSize.x >> 1);
		}
		_picture.RefreshSprite(false);
	}
	_active = active;
}

wxString TMSavegame::MakeSaveGameName(const TVisObjRef &scene) {
	wxString name = TTScene(scene).GetNameLanguage();

	const TimeDate now = wxDateTime::GetTmNow();

	name += wxString(" ");
	name += slotText(now.tm_mday);
	name += wxString(".");
	name += slotText(now.tm_mon + 1);
	name += wxString(".");
	name += slotText(now.tm_year + 1900);
	name += wxString(", ");
	name += slotText(now.tm_hour);
	name += (now.tm_min > 9) ? wxString(":") : wxString(":0");
	name += slotText(now.tm_min);
	name += wxString("h");
	return name;
}

// The captured frame (if there is one with a real size) is rescaled to this slot's size and saved to `file`.
bool TMSavegame::SaveSnapShot(const wxFileName &file) {
	TPictureIO snapshot;
	TPictureMEM *frame = graphics->GetSnapshotForSavegame();
	if (!frame || frame->GetWidth() <= 0 || frame->GetHeight() <= 0)
		return false;

	snapshot.SetMemoryBlock(graphics->GetMainMemBlock());
	snapshot.ResizeImage(*frame, wxPoint{_width, _height}, false, true);
	return snapshot.SavePicture(file, true);
}

// The same data load as SetActive()'s, without the font handling, run when a savegame's file paths need
// refreshing (TGameControl::LoadGame()).
void TMSavegame::CheckVisPaths() {
	wxFileName saveFile(GetFileName().ToU32String());
	saveFile.NormalizePath();
	if (!TComposedFileManager::SetSavegameFile(saveFile, *passwd))
		return;

	wxString dataName = wxString("vtp_savedata") + slotText(_slot) + wxString(".xml#g#-01#00000#");
	wxFileName dataPath;
	dataPath.SetFullName(dataName);
	TVisionaireGame game;
	wxFileName dataFile(dataPath.GetFullPath().ToU32String());
	dataFile.NormalizePath();
	game.LoadSaveGame(dataFile, *passwd);

	_displayName = game.GetGame().GetStr(kGameSaveGameName);
	_composedFile = wxFileName(game.GetGame().GetPath(kGameComposedFile)).GetFullName();
}

// The screenshot goes at the rect's top-left; the title's anchor is the rect's left edge (plus the centring
// offset SetActive() worked out) and its bottom.
void TMSavegame::SetScreenshotRect(const wxRect &rect) {
	_picture.SetPosition(wxPoint{rect.GetLeft(), rect.GetTop()}, 100.0f);
	_textPos.x = rect.GetLeft() + _textOffsetX;
	_textPos.y = rect.GetBottom();
}

// The title, in the menu scene's font, at the position SetScreenshotRect() worked out - nothing if the scene
// names no font.
void TMSavegame::DrawText() {
	TVisObjRef font = gameControl()->GetScene()->GetRef().GetLink(kSceneSavegameFont);
	if (font.IsEmpty())
		return;

	TFontManager *fonts = gameControl()->GetFontManager();
	fonts->SetCurrentFont(font);
	gameControl()->GetFontManager()->PrintText(_displayName, TextAlignmentEnum::kLeft, _textPos, 1.0f, nullptr);
}

// Removes the savegame file, telling Steam's cloud to drop it first when Steam is active.
bool TMSavegame::Delete() {
	wxString fileName = GetFileName();
	TSteamSDK *steam = gameControl()->GetGameClientSDK()->GetSteam();
	if (steam->GetStatus())
		steam->DeleteCloudSavegame(fileName);
	return wxRemoveFile(fileName);
}

bool TMSavegame::Exists() const {
	return wxFile::Exists(GetFileName());
}

bool TMSavegame::SavegameExists() {
	wxDir dir;
	if (!dir.Open(*s_strSaveGamePath))
		return false;

	wxString name;
	return dir.GetFirst(&name, wxString("savegame*.*"), 0);
}

// Adds what ScummVM keeps about a save after the archive, which the archive's readers do not look at
static void appendTrailer(const wxString &path, const wxString &description) {
	Common::SaveFileManager *saves = g_system->getSavefileManager();
	const Common::String name = wxFile::GetSaveFileName(path);
	Common::ScopedPtr<Common::InSaveFile> in(saves->openForLoading(name));

	if (!in)
		return;

	Common::Array<byte> data(in->size());
	in->read(data.data(), data.size());
	in.reset();

	Common::ScopedPtr<Common::OutSaveFile> out(saves->openForSaving(name, false));

	if (!out)
		return;

	out->write(data.data(), data.size());
	g_engine->getMetaEngine()->appendExtendedSave(out.get(), g_engine->getTotalPlayTime(),
	        wxString::encodeUtf8(description.ToU32String()), false);
}

void TMSavegame::AppendTrailer(const wxString &description) const {
	appendTrailer(GetFileName(), description);
}

// A real savegame first saves its screenshot to a temp file; without one (there is no WebP encoder yet) the
// save has only the game data.
bool TMSavegame::SaveGame(const TBufferedProjectFileWriter &writer) {
	wxFileName snapshotFile;
	bool hasSnapshot = false;
	if (!_isBookmark) {
		wxString name = wxString("vtp_savepic") + slotText(_slot);
		snapshotFile = TTempFile::AddTempFile(name, wxString("webp"));
		hasSnapshot = SaveSnapShot(snapshotFile);
		if (!hasSnapshot && wxLog::loglevel > 0)
			wxLog::logexpanded("SaveGame: Saving snapshot failed");
	}

	TComposedFile composed;
	composed.InitForWrite(-1, static_cast<TContainerTypeEnum>(4), true);

	wxFileName emptyName;
	wxFileName dataName(writer.GetFilePath());
	dataName.NormalizePath();
	composed.AddData(writer.GetBuffer(), dataName, emptyName, 0);

	if (hasSnapshot) {
		wxFileName snapshot = snapshotFile;
		snapshot.NormalizePath();
		StringHashMap names;
		composed.AddFile(snapshot, emptyName, names, 0);
	}

	wxString password = "SAVEGAMEPWD30";
	if (!wxDir::Exists(*s_strSaveGamePath))
		wxFileName::Mkdir(*s_strSaveGamePath, 0x1FF, 0);

	wxFileName outFile(GetFileName().ToU32String());
	outFile.NormalizePath();
	bool written = composed.WriteToDisk(outFile, password, nullptr, nullptr);
	if (!written && wxLog::loglevel > 0)
		wxLog::logexpanded("SaveGame: Write to disk failed");

	TTempFile::DeleteTempFiles();

	if (written && !_isBookmark)
		AppendTrailer(_game->GetGame().GetStr(kGameSaveGameName));

	if (written) {
		graphics->RemoveFromCache(_picture.GetSpriteName());
		SetActive(false);
		SetActive(true);
	}
	return written;
}

// Every "savegame*.*" file in the savegame directory contributes its slot number (the digits after the
// 8-character "savegame" prefix, up to the first "."); names whose number doesn't parse are skipped.
bool TMSavegame::GetExistingSaveGames(Std::vector<int> &outSlots) {
	outSlots.clear();

	wxDir dir;
	if (wxDir::Exists(*s_strSaveGamePath) && dir.Open(*s_strSaveGamePath)) {
		wxString name;
		bool more = dir.GetFirst(&name, wxString("savegame*.*"), 0);
		while (more) {
			Common::U32String full = name.ToU32String();
			size_t dot = full.find('.');
			wxString number(full.substr(8, dot == Common::U32String::npos ? Common::U32String::npos : dot - 8));

			long value;
			if (!number.IsEmpty() && number.ToLong(&value, 10))
				outSlots.push_back(static_cast<int>(value));
			more = dir.GetNext(&name);
		}
	}

	Common::sort(outSlots.begin(), outSlots.end());
	return !outSlots.empty();
}

void TMSavegame::initStatics() {
	TMSavegame::s_strSaveGamePath = new wxString();
}

void TMSavegame::deinitStatics() {
	delete TMSavegame::s_strSaveGamePath;
	TMSavegame::s_strSaveGamePath = nullptr;
}

} // End of namespace Visionnaire

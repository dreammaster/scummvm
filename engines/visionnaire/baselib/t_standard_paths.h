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

#ifndef VISIONNAIRE_BASELIB_T_STANDARD_PATHS_H
#define VISIONNAIRE_BASELIB_T_STANDARD_PATHS_H

#include <string>

#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TStandardPaths {
public:
	TStandardPaths();
	virtual ~TStandardPaths();

	static void SetEditor(bool isEditor);
	static void SetUseLocalDir(bool useLocalDir);
	static void InitGameAndCompanyName(const wxString &companyName, const wxString &gameName,
	                                   const wxString &projectName);

	// These build a path from scratch (wx dir + company/game/project name
	// subfolders) and create the directory if it doesn't exist yet, so they
	// return std::wstring rather than forwarding a wxString from wx.
	std::wstring GetLogFileDir() const;
	std::wstring GetConfigDir() const;

	// Appends "Savegames" straight onto GetConfigDir() with no separator.
	std::wstring GetSavegamePath() const;

	// Thin forwarders to the underlying wxStandardPathsBase.
	wxString GetTempDir() const;
	wxString GetExecutablePath() const;
	wxString GetUserDataDir() const;

	// `checkCompiled` argument's return value is discarded in the original
	// (TComposedFileManager::IsGameCompiled() is called but not tested) - both branches return
	// wxFileName::GetCwd().
	wxString GetResourcesDir(bool checkCompiled) const;

private:
	// GetLogFileDir and GetConfigDir are ~95% identical in the original (same
	// wx-dir/company/game/project-name/editor-mode logic, differing only in three literals); factored into one
	// helper rather than reproducing that duplication.
	std::wstring BuildDir(const wchar_t *editorSuffix, const wchar_t *fallbackPrefix,
	                      const wchar_t *cannotCreateMsg) const;

	wxStandardPathsBase *_wxPaths;

	static bool s_isEditorApp;
	static bool s_useLocalDir;
	static wxString s_companyName;
	static wxString s_gameName;
	static wxString s_projectName;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_T_STANDARD_PATHS_H

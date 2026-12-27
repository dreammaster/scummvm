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

#include "visionnaire/baselib/t_standard_paths.h"

#include "visionnaire/baselib/t_composed_file_manager.h"

namespace Visionnaire {

bool TStandardPaths::s_isEditorApp = false;
bool TStandardPaths::s_useLocalDir = false;
wxString TStandardPaths::s_companyName;
wxString TStandardPaths::s_gameName;
wxString TStandardPaths::s_projectName;

TStandardPaths::TStandardPaths() : _wxPaths(&wxGetAppTraitsStandardPaths()) {
}

TStandardPaths::~TStandardPaths() = default;

void TStandardPaths::SetEditor(bool isEditor) {
	s_isEditorApp = isEditor;
}

void TStandardPaths::SetUseLocalDir(bool useLocalDir) {
	s_useLocalDir = useLocalDir;
}

void TStandardPaths::InitGameAndCompanyName(const wxString &companyName, const wxString &gameName,
        const wxString &projectName) {
	s_companyName = companyName;
	s_gameName = gameName;
	s_projectName = projectName;
}

std::wstring TStandardPaths::BuildDir(const wchar_t *editorSuffix, const wchar_t *fallbackPrefix,
                                      const wchar_t *cannotCreateMsg) const {
	std::wstring dir = (s_useLocalDir ? _wxPaths->GetUserLocalDataDir() : _wxPaths->GetUserDataDir())
	                   .ToStdWstring();

	if (s_isEditorApp) {
		dir += editorSuffix;
	} else if (s_companyName.IsEmpty() && s_gameName.IsEmpty()) {
		// Neither company nor game name configured: fall back to a fixed
		// "VisionaireStudio/<projectName>/" subfolder.
		dir += fallbackPrefix;
		dir += s_projectName.ToStdWstring();
		dir += L"/";
	} else {
		if (!s_companyName.IsEmpty())
			dir += s_companyName.ToStdWstring() + L"/";
		if (!s_gameName.IsEmpty())
			dir += s_gameName.ToStdWstring() + L"/";
	}

	if (!wxDir::Exists(wxString(dir))) {
		if (!wxFileName::Mkdir(wxString(dir), 0777, 1) && wxLog::loglevel >= 0) {
			wxLog::logexpanded(cannotCreateMsg, dir.c_str());
		}
	}
	return dir;
}

std::wstring TStandardPaths::GetLogFileDir() const {
	return BuildDir(L"V/", L"VisionaireStudio/", L"cannot create directory (%s) for logfile");
}

std::wstring TStandardPaths::GetConfigDir() const {
	return BuildDir(L"/Visionaire Editor", L"VisionaireStudio/", L"cannot create directory (%s) for config");
}

std::wstring TStandardPaths::GetSavegamePath() const {
	std::wstring dir = GetConfigDir();
	dir += L"Savegames";
	return dir;
}

wxString TStandardPaths::GetTempDir() const {
	return _wxPaths->GetTempDir();
}

wxString TStandardPaths::GetExecutablePath() const {
	return _wxPaths->GetExecutablePath();
}

wxString TStandardPaths::GetUserDataDir() const {
	return _wxPaths->GetUserDataDir();
}

wxString TStandardPaths::GetResourcesDir(bool checkCompiled) const {
	if (checkCompiled) {
		TComposedFileManager::IsGameCompiled();
	}
	return wxFileName::GetCwd();
}

} // End of namespace Visionnaire

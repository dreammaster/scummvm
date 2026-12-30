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
wxString *TStandardPaths::s_companyName = nullptr;
wxString *TStandardPaths::s_gameName = nullptr;
wxString *TStandardPaths::s_projectName = nullptr;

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
	*s_companyName = companyName;
	*s_gameName = gameName;
	*s_projectName = projectName;
}

Common::U32String TStandardPaths::BuildDir(const char *editorSuffix, const char *fallbackPrefix,
                                      const char *cannotCreateMsg) const {
	Common::U32String dir = (s_useLocalDir ? _wxPaths->GetUserLocalDataDir() : _wxPaths->GetUserDataDir())
	                   .ToU32String();

	if (s_isEditorApp) {
		dir += Common::U32String(editorSuffix);
	} else if (s_companyName->IsEmpty() && s_gameName->IsEmpty()) {
		// Neither company nor game name configured: fall back to a fixed
		// "VisionaireStudio/<projectName>/" subfolder.
		dir += Common::U32String(fallbackPrefix);
		dir += s_projectName->ToU32String();
		dir += Common::u32char_type_t('/');
	} else {
		if (!s_companyName->IsEmpty())
			dir += (*s_companyName + "/").ToU32String();
		if (!s_gameName->IsEmpty())
			dir += (*s_gameName + "/").ToU32String();
	}

	if (!wxDir::Exists(wxString(dir))) {
		if (!wxFileName::Mkdir(wxString(dir), 0777, 1) && wxLog::loglevel >= 0) {
			wxLog::logexpanded(cannotCreateMsg, wxString(dir).mb_str().c_str());
		}
	}
	return dir;
}

Common::U32String TStandardPaths::GetLogFileDir() const {
	return BuildDir("V/", "VisionaireStudio/", "cannot create directory (%s) for logfile");
}

Common::U32String TStandardPaths::GetConfigDir() const {
	return BuildDir("/Visionaire Editor", "VisionaireStudio/", "cannot create directory (%s) for config");
}

Common::U32String TStandardPaths::GetSavegamePath() const {
	Common::U32String dir = GetConfigDir();
	dir += Common::U32String("Savegames");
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

void TStandardPaths::initStatics() {
	TStandardPaths::s_companyName = new wxString();
	TStandardPaths::s_gameName = new wxString();
	TStandardPaths::s_projectName = new wxString();
}

void TStandardPaths::deinitStatics() {
	delete TStandardPaths::s_projectName;
	TStandardPaths::s_projectName = nullptr;
	delete TStandardPaths::s_gameName;
	TStandardPaths::s_gameName = nullptr;
	delete TStandardPaths::s_companyName;
	TStandardPaths::s_companyName = nullptr;
}

} // End of namespace Visionnaire

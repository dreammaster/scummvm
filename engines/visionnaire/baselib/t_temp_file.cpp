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

#include "visionnaire/baselib/t_temp_file.h"

#include "visionnaire/baselib/t_standard_paths.h"

namespace Visionnaire {

Std::vector<Common::U32String> *TTempFile::s_tempFiles = nullptr;

// The original concatenates the temp directory straight onto the name; wxWidgets' GetTempDir() has no trailing
// separator, so one is added here when it's missing (the real binary's files evidently land inside the temp
// directory, not beside it).
wxFileName TTempFile::AddTempFile(const wxString &name, const wxString &ext) {
	TStandardPaths paths;
	Common::U32String path = paths.GetTempDir().ToU32String();
	if (!path.empty() && path.lastChar() != '/' && path.lastChar() != '\\')
		path += Common::u32char_type_t('/');
	path += name.ToU32String();
	path += ext.ToU32String();

	wxFileName file(path);
	file.NormalizePath();
	s_tempFiles->push_back(file.GetFullPath().ToU32String());
	return file;
}

void TTempFile::DeleteTempFiles() {
	for (const Common::U32String &path : *s_tempFiles)
		wxRemoveFile(wxString(path));
	s_tempFiles->clear();
}

void TTempFile::initStatics() {
	TTempFile::s_tempFiles = new Std::vector<Common::U32String>();
}

void TTempFile::deinitStatics() {
	delete TTempFile::s_tempFiles;
	TTempFile::s_tempFiles = nullptr;
}

} // End of namespace Visionnaire

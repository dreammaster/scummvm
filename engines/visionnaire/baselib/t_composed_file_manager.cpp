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

#include "visionnaire/baselib/t_composed_file_manager.h"

#include "visionnaire/baselib/file.h"
#include "visionnaire/baselib/mem_file.h"

namespace Visionnaire {

bool TComposedFileManager::s_bCompiledGame = false;
Std::vector<TComposedFile> *TComposedFileManager::s_manualContainers = nullptr;
TComposedFile *TComposedFileManager::s_mainContainer = nullptr;
TComposedFile *TComposedFileManager::s_savegameContainer = nullptr;
TComposedFile *TComposedFileManager::s_gameContainer = nullptr;
Std::vector<TComposedFile> *TComposedFileManager::s_sceneContainers = nullptr;
Std::vector<TComposedFile> *TComposedFileManager::s_characterContainers = nullptr;
Std::vector<TComposedFile> *TComposedFileManager::s_interfaceContainers = nullptr;
Common::U32String *TComposedFileManager::s_movieComposedFile = nullptr;

bool TComposedFileManager::IsGameCompiled() {
	return s_bCompiledGame;
}

bool TComposedFileManager::IsSavegameContainer(const TComposedFile *container) {
	return container == s_savegameContainer;
}

void TComposedFileManager::Init(const wxFileName &/*file*/, const wxString &password,
                                const Std::vector<TCharHolder> &strings) {
	if (!s_bCompiledGame)
		return;

	s_manualContainers->clear();
	s_manualContainers->resize(strings.size());
	for (size_t i = 0; i < strings.size(); i++) {
		wxFileName path = strings[i];
		(*s_manualContainers)[i].Init(path, password, -2);
	}
}

void TComposedFileManager::Init(const wxFileName &/*file*/, const wxString &password, int size1,
                                const wxFileName &path1, int size2, const wxFileName &path2, int size3,
                                const wxFileName &path3, int size4, const wxFileName &path4, int size5,
                                const wxFileName &path5) {
	if (!s_bCompiledGame)
		return;

	if (size1 > 0)
		s_gameContainer->Init(path1, password, -1);

	s_sceneContainers->clear();
	s_sceneContainers->resize(size2 > 0 ? static_cast<size_t>(size2) : 0);
	if (s_sceneContainers->size() == 1) {
		(*s_sceneContainers)[0].Init(path2, password, -1);
	} else {
		for (size_t i = 0; i < s_sceneContainers->size(); i++)
			(*s_sceneContainers)[i].Init(path2, password, static_cast<long>(i));
	}

	s_characterContainers->clear();
	s_characterContainers->resize(size3 > 0 ? static_cast<size_t>(size3) : 0);
	if (s_characterContainers->size() == 1) {
		(*s_characterContainers)[0].Init(path3, password, -1);
	} else {
		for (size_t i = 0; i < s_characterContainers->size(); i++)
			(*s_characterContainers)[i].Init(path3, password, static_cast<long>(i));
	}

	s_interfaceContainers->clear();
	s_interfaceContainers->resize(size4 > 0 ? static_cast<size_t>(size4) : 0);
	if (s_interfaceContainers->size() == 1) {
		(*s_interfaceContainers)[0].Init(path4, password, -1);
	} else {
		for (size_t i = 0; i < s_interfaceContainers->size(); i++)
			(*s_interfaceContainers)[i].Init(path4, password, static_cast<long>(i));
	}

	if (size5 > 0)
		*s_movieComposedFile = path5.GetFullPath().ToU32String();
}

void TComposedFileManager::CleanUp() {
	s_bCompiledGame = false;
	s_manualContainers->clear();
	*s_mainContainer = TComposedFile();
	*s_savegameContainer = TComposedFile();
	*s_gameContainer = TComposedFile();
	s_movieComposedFile->clear();
	TComposedFile::ClearSharedEntries();
	s_sceneContainers->clear();
	s_characterContainers->clear();
	s_interfaceContainers->clear();
}

TComposedFile *TComposedFileManager::GetMainContainer() {
	return s_mainContainer;
}

bool TComposedFileManager::InitMainContainer(const wxFileName &file, const wxString &password) {
	s_bCompiledGame = IsComposedFile(file);
	TComposedFile::ClearSharedEntries();
	return s_mainContainer->Init(file, password, -1);
}

bool TComposedFileManager::SetSavegameFile(const wxFileName &file, const wxString &name) {
	return s_savegameContainer->Init(file, name, -1);
}

bool TComposedFileManager::IsComposedFile(const wxFileName &file) {
	TFile reader;
	if (!reader.OpenRead(file))
		return false;

	TMemoryBuffer buffer;
	reader.ReadToBuf(buffer, 4);
	bool isComposed = buffer.GetLen() == 4 && memcmp(buffer.GetData(), "VIS", 3) == 0 && (buffer.GetData()[3] == '3' || buffer.GetData()[3] == '5');
	reader.Close();
	return isComposed;
}

// The reference to a file in a container is a suffix of its extension, ending in '#' (the editor writes them:
// "x.png#g#-01#00001#"). The forms
static bool parseReference(const wxFileName &file, TComposedFileInfo &outInfo);

bool TComposedFileManager::GetComposedFileInfo(const wxFileName &file, TComposedFileInfo &outInfo) {
	if (parseReference(file, outInfo))
		return true;

	if (TComposedFile::GetNumberOfSharedEntries() == 0)
		return false;

	// the name of a file of a compiled VIS5 game: the hash of its path, without the suffix of a reference if it has one (a name that
	// ends in '#' and has another 12 or 13 characters before: "#g#-01#00001#", "#-01#000001#")
	Common::U32String path = file.GetFullPath().ToU32String();
	const size_t length = path.size();

	if (length > 12 && path[length - 1] == '#') {
		if (path[length - 12] == '#')
			path = wxString(path).Mid(0, length - 12).ToU32String();
		else if (path[length - 13] == '#')
			path = wxString(path).Mid(0, length - 13).ToU32String();
	}

	int found = TComposedFile::FindSharedEntry(TComposedFile::HashName(path));

	if (found < 0)
		return false;

	outInfo.entryIndex = found;
	outInfo.volume = TComposedFile::GetSharedEntry(found)->container;
	outInfo.containerType = TContainerTypeEnum::kEmbeddedInExecutable;
	return true;
}

static bool parseReference(const wxFileName &file, TComposedFileInfo &outInfo) {
	Common::U32String ext = file.GetExt().ToU32String();
	const long length = static_cast<long>(ext.size());

	auto at = [&](long i) {
		return (i >= 0 && i < length) ? ext[static_cast<size_t>(i)] : 0;
	};
	auto part = [&](long first, long count) {
		return wxString(ext).Mid(static_cast<int>(first), static_cast<int>(count));
	};

	if (length <= 12)
		return false;

	bool formA = false;

	if (at(length - 1) == '#') {
		if (at(length - 12) == '#')
			formA = true;
		else if (at(length - 13) == '#' && at(length - 11) != '#')
			formA = true;
	}

	if (formA) {
		wxString entry = part(length - 7, 6);
		wxString volume = part(length - 11, 3);

		if (at(length - 13) == '#')
			volume = part(length - 12, 4);

		long number;

		if (entry.GetChar(0) == 'm' && volume.ToLong(&outInfo.volume, 10)) {
			outInfo.containerType = TContainerTypeEnum::kEmbeddedInExecutableAlt;
			return true;
		}

		if (entry.ToLong(&number, 10) && volume.ToLong(&outInfo.volume, 10)) {
			outInfo.entryIndex = number;
			outInfo.containerType = TContainerTypeEnum::kEmbeddedInExecutable;
			return true;
		}

		return false;
	}

	if (at(length - 1) != '#' || at(length - 13) != '#')
		return false;

	wxString entry = part(length - 6, 5);
	wxString volume = part(length - 10, 3);
	const uint32 letter = at(length - 12);
	long number;

	if (!entry.ToLong(&number, 10))
		return false;

	outInfo.entryIndex = number;

	if (!volume.ToLong(&outInfo.volume, 10))
		return false;

	switch (letter) {
	case 'v':
		outInfo.containerType = TContainerTypeEnum::kType0;
		return true;

	case 's':
		outInfo.containerType = TContainerTypeEnum::kType1;
		return true;

	case 'c':
		outInfo.containerType = TContainerTypeEnum::kType2;
		return true;

	case 'i':
		outInfo.containerType = TContainerTypeEnum::kType5;
		return true;

	case 'o':
		outInfo.containerType = TContainerTypeEnum::kType6;
		return true;

	case 'm':
		outInfo.containerType = TContainerTypeEnum::kType3;
		return true;

	case 'g':
		outInfo.containerType = TContainerTypeEnum::kType4;
		return true;

	default:
		return false;
	}
}

TComposedFile *TComposedFileManager::GetComposedFile(const TComposedFileInfo &info) {
	switch (info.containerType) {
	case TContainerTypeEnum::kType0:
		return s_mainContainer;
	case TContainerTypeEnum::kType1:
		if (info.volume == -1)
			return s_sceneContainers->size() == 1 ? &(*s_sceneContainers)[0] : nullptr;
		if (info.volume < 0 || static_cast<size_t>(info.volume) >= s_sceneContainers->size())
			return nullptr;
		return &(*s_sceneContainers)[static_cast<size_t>(info.volume)];
	case TContainerTypeEnum::kType2:
		if (info.volume == -1)
			return s_characterContainers->size() == 1 ? &(*s_characterContainers)[0] : nullptr;
		if (info.volume < 0 || static_cast<size_t>(info.volume) >= s_characterContainers->size())
			return nullptr;
		return &(*s_characterContainers)[static_cast<size_t>(info.volume)];
	case TContainerTypeEnum::kType4:
		return s_savegameContainer;
	case TContainerTypeEnum::kType5:
		if (info.volume == -1)
			return s_interfaceContainers->size() == 1 ? &(*s_interfaceContainers)[0] : nullptr;
		if (info.volume < 0 || static_cast<size_t>(info.volume) >= s_interfaceContainers->size())
			return nullptr;
		return &(*s_interfaceContainers)[static_cast<size_t>(info.volume)];
	case TContainerTypeEnum::kType6:
		return s_gameContainer;
	case TContainerTypeEnum::kEmbeddedInExecutable:
	case TContainerTypeEnum::kEmbeddedInExecutableAlt:
		if (s_manualContainers->empty() || info.volume <= 0 ||
		        static_cast<size_t>(info.volume) > s_manualContainers->size())
			return s_mainContainer;
		return &(*s_manualContainers)[static_cast<size_t>(info.volume) - 1];
	default:
		return nullptr;
	}
}

bool TComposedFileManager::GetMemoryFile(TMemoryFile &outFile, const wxFileName &file) {
	TComposedFileInfo info;
	if (GetComposedFileInfo(file, info)) {
		TComposedFile *composedFile = GetComposedFile(info);
		if (!composedFile) {
			if (wxLog::loglevel >= 0)
				wxLog::logexpanded("No container for '%s'", file.GetFullPath().mb_str().c_str());
			return false;
		}
		bool ok = composedFile->GetMemoryFile(outFile, file, info.entryIndex);
		if (!ok && wxLog::loglevel >= 0) {
			wxLog::logexpanded("Could not open file '%s' in container '%s'",
			                   wxString(composedFile->GetComposedFilePath()).mb_str().c_str(),
			                   file.GetFullPath().mb_str().c_str());
		}
		return ok;
	}

	wxFile reader;
	if (!reader.Open(file.GetFullPath(), 1))
		return false;
	long length = reader.Length();
	if (!outFile.Reserve(length)) {
		reader.Close();
		return false;
	}
	unsigned long got = reader.Read(reinterpret_cast<char *>(outFile.GetBuffer()), static_cast<unsigned long>(length));
	reader.Close();
	return got == static_cast<unsigned long>(length);
}

bool TComposedFileManager::Open(TFile &outFile, const wxFileName &file) {
	TComposedFileInfo info;
	if (GetComposedFileInfo(file, info)) {
		TComposedFile *composedFile = GetComposedFile(info);
		if (!composedFile)
			return false;
		return composedFile->Open(outFile, file, info.entryIndex);
	}

	if (!file.IsOk())
		return false;
	outFile.SetOriginalPath(file);
	return outFile.OpenRead(file);
}

bool TComposedFileManager::Export(const wxFileName &file, const wxFileName &/*outPath*/, wxFileName &outName) {
	TComposedFileInfo info;
	if (!GetComposedFileInfo(file, info))
		return false;
	TComposedFile *composedFile = GetComposedFile(info);
	if (!composedFile)
		return false;
	return composedFile->Export(info.entryIndex, outName, file.GetName(), file.GetExt());
}

// The extension of the file of a volume of the movies: "vv" and the number of the volume with three digits
// ("vv000"), as TComposedFile::GetComposedFileExtension() makes it for the file that holds them.
static wxString movieVolumeExtension(long volume) {
	return wxString(Common::String::format("vv%03ld", volume));
}

bool TComposedFileManager::DecryptComposedFile(const wxFileName &file, wxFileName &outFile,
        const wxString &password) {
	TComposedFileInfo info;
	if (!GetComposedFileInfo(file, info) || info.containerType != TContainerTypeEnum::kType3 || info.volume < 0)
		return false;

	outFile.Assign(wxString(*s_movieComposedFile));
	outFile.SetExt(movieVolumeExtension(info.volume));
	return TFile().DecryptHeader(outFile, password);
}

bool TComposedFileManager::EncryptComposedFile(const wxFileName &file, const wxString &password) {
	wxFileName outFile;
	return DecryptComposedFile(file, outFile, password);
}

bool TComposedFileManager::GetComposedMovieFileName(const wxFileName &file, wxFileName &outName) {
	TComposedFileInfo info;
	if (!GetComposedFileInfo(file, info))
		return false;

	if (info.containerType == TContainerTypeEnum::kEmbeddedInExecutableAlt) {
		if (info.volume <= 0 || static_cast<size_t>(info.volume) > s_manualContainers->size())
			return false;
		outName.Assign(wxString((*s_manualContainers)[static_cast<size_t>(info.volume) - 1].GetComposedFilePath()));
		return true;
	}
	if (info.containerType == TContainerTypeEnum::kType3) {
		if (info.volume < 0)
			return false;
		outName.Assign(wxString(*s_movieComposedFile));
		outName.SetExt(movieVolumeExtension(info.volume));
		return true;
	}
	return false;
}

bool TComposedFileManager::FileExists(const wxFileName &file) {
	if (!s_bCompiledGame)
		return file.Exists();

	// (5.3: a name that is in the directory exists; the heuristic of the older builds is what is left)
	TComposedFileInfo info;

	if (GetComposedFileInfo(file, info))
		return true;

	return file.GetFullPath().Contains("#");
}

void TComposedFileManager::initStatics() {
	TComposedFileManager::s_characterContainers = new Std::vector<TComposedFile>();
	TComposedFileManager::s_gameContainer = new TComposedFile();
	TComposedFileManager::s_interfaceContainers = new Std::vector<TComposedFile>();
	TComposedFileManager::s_mainContainer = new TComposedFile();
	TComposedFileManager::s_manualContainers = new Std::vector<TComposedFile>();
	TComposedFileManager::s_movieComposedFile = new Common::U32String();
	TComposedFileManager::s_savegameContainer = new TComposedFile();
	TComposedFileManager::s_sceneContainers = new Std::vector<TComposedFile>();
}

void TComposedFileManager::deinitStatics() {
	delete TComposedFileManager::s_sceneContainers;
	TComposedFileManager::s_sceneContainers = nullptr;
	delete TComposedFileManager::s_savegameContainer;
	TComposedFileManager::s_savegameContainer = nullptr;
	delete TComposedFileManager::s_movieComposedFile;
	TComposedFileManager::s_movieComposedFile = nullptr;
	delete TComposedFileManager::s_manualContainers;
	TComposedFileManager::s_manualContainers = nullptr;
	delete TComposedFileManager::s_mainContainer;
	TComposedFileManager::s_mainContainer = nullptr;
	delete TComposedFileManager::s_interfaceContainers;
	TComposedFileManager::s_interfaceContainers = nullptr;
	delete TComposedFileManager::s_gameContainer;
	TComposedFileManager::s_gameContainer = nullptr;
	delete TComposedFileManager::s_characterContainers;
	TComposedFileManager::s_characterContainers = nullptr;
}

} // End of namespace Visionnaire

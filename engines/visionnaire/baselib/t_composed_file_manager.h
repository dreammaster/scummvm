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

#ifndef VISIONNAIRE_BASELIB_T_COMPOSED_FILE_MANAGER_H
#define VISIONNAIRE_BASELIB_T_COMPOSED_FILE_MANAGER_H

#include "common/std/vector.h"
#include "visionnaire/baselib/t_char_holder.h"
#include "visionnaire/baselib/composed_file.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TFile;
class TMemoryFile;

struct TComposedFileInfo {
	long entryIndex = 0;
	long volume = 0;
	TContainerTypeEnum containerType = TContainerTypeEnum::kType0;
};

class TComposedFileManager {
public:
	static bool IsGameCompiled();
	// Whether `container` is the savegame container (the one that never keeps the shared table of a compiled game's directory).
	static bool IsSavegameContainer(const TComposedFile *container);

	// Rebuilds s_manualContainers from `strings`, each initialized with offset -2 - `file` itself is read but
	// never used (a dead parameter in the original).
	static void Init(const wxFileName &file, const wxString &password, const Std::vector<TCharHolder> &strings);
	static void Init(const wxFileName &file, const wxString &password, int size1, const wxFileName &path1, int size2,
	                 const wxFileName &path2, int size3, const wxFileName &path3, int size4, const wxFileName &path4,
	                 int size5, const wxFileName &path5);
	// Frees the scene/character/ interface container arrays only - NOT s_manualContainers, s_gameContainer,
	// s_savegameContainer, or s_movieComposedFile.
	static void CleanUp();

	static TComposedFile *GetMainContainer();
	static bool InitMainContainer(const wxFileName &file, const wxString &password);
	// A tail call to TComposedFile::Init(&s_savegameContainer, file, name, -1).
	static bool SetSavegameFile(const wxFileName &file, const wxString &name);

	// Opens `file` directly and checks the first 4 bytes for the "VIS3" magic.
	static bool IsComposedFile(const wxFileName &file);

	// The reference to a container file in the extension of `file`, see the .cpp.
	static bool GetComposedFileInfo(const wxFileName &file, TComposedFileInfo &outInfo);
	// Dispatches on info.containerType to the matching global container(s).
	static TComposedFile *GetComposedFile(const TComposedFileInfo &info);

	// Resolves `file` through GetComposedFileInfo()/GetComposedFile() first, falling back to a plain wxFile read
	// (open, get length, TMemoryFile::Reserve(), read) when GetComposedFileInfo() reports `file` isn't a
	// composed-file reference.
	static bool GetMemoryFile(TMemoryFile &outFile, const wxFileName &file);
	// Same resolve-then-fall-back shape as GetMemoryFile() above, but opening via TFile::OpenRead() in the
	// fallback case.
	static bool Open(TFile &outFile, const wxFileName &file);
	static bool Export(const wxFileName &file, const wxFileName &outPath, wxFileName &outName);

	// Only acts on a kType3 ("movie") reference with a non-negative index - builds the "<moviePath>.v<index>"
	// container file name and decrypts its header via the real TFile::DecryptHeader() cipher.
	static bool DecryptComposedFile(const wxFileName &file, wxFileName &outFile, const wxString &password);
	// A thin wrapper around DecryptComposedFile() - the cipher is its own inverse.
	static bool EncryptComposedFile(const wxFileName &file, const wxString &password);

	// For a kEmbeddedInExecutableAlt ("manual") reference, returns the matching manual container's own
	// composed-file path; for kType3 ("movie"), the same "<moviePath>.v<index>" construction
	// DecryptComposedFile() uses; false for anything else (including when GetComposedFileInfo() fails).
	static bool GetComposedMovieFileName(const wxFileName &file, wxFileName &outName);

	// When not running as a compiled/packaged game, a plain wxFileName::Exists(); when compiled, a heuristic
	// that just checks for a literal '#' in the path (the marker a composed-file-reference suffix always
	// contains) rather than actually verifying - reproduced as observed, not "fixed".
	static bool FileExists(const wxFileName &file);

private:
	static bool s_bCompiledGame;
	static Std::vector<TComposedFile> *s_manualContainers;
	static TComposedFile *s_mainContainer;
	static TComposedFile *s_savegameContainer;
	static TComposedFile *s_gameContainer;
	static Std::vector<TComposedFile> *s_sceneContainers;
	static Std::vector<TComposedFile> *s_characterContainers;
	static Std::vector<TComposedFile> *s_interfaceContainers;
	static Common::U32String *s_movieComposedFile;

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_T_COMPOSED_FILE_MANAGER_H

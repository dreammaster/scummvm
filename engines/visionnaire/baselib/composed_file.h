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

#ifndef VISIONNAIRE_BASELIB_COMPOSED_FILE_H
#define VISIONNAIRE_BASELIB_COMPOSED_FILE_H

#include "common/std/map.h"
#include "common/std/vector.h"
#include "visionnaire/baselib/t_memory_buffer.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TFile;
class TMemoryFile;
class EventHandler;

// Real enumerator names are not recoverable without the header that declares them.
enum class TContainerTypeEnum {
	kType0 = 0,
	kType1 = 1,
	kType2 = 2,
	kType3 = 3,
	kType4 = 4,
	kType5 = 5,
	kType6 = 6,
	kEmbeddedInExecutable = 7,
	kEmbeddedInExecutableAlt = 8,
};

// 48 bytes in the original (0x30): the entry's file name, a pointer to in-memory source data, the entry's byte
// offset, its stored byte size, its uncompressed length and its content flags.
struct SEntryInfo {
	Common::U32String filename;
	TMemoryBuffer *memoryData = nullptr;
	long long containerOffset = 0;
	long long byteSize = 0;
	long long uncompressedLength = 0;
	long long contentFlags = 0;
	// VIS5 (5.3): the number of the file the data is in (1: the container itself); VIS3 entries are all in it.
	long container = 1;
};

typedef Std::unordered_map<Common::U32String, Common::U32String> StringHashMap;

class TComposedFile {
public:
	TComposedFile();
	~TComposedFile();

	static void (*onRetryLoad)();
	// Registered by TGameControl's constructor with a handler that logs the failing archive's exe-filename plus
	// an error string.
	static void (*onError)(TComposedFile *file, const Common::String &message);

	void InitForWrite(long offset, TContainerTypeEnum containerType, bool flag);
	void InitForWrite(long offset, const wxFileName &exeFile, bool flag, bool useAltContainerType);
	void ClearEntries();
	void SetExeFile(const wxFileName &exeFile);

	int GetNumberOfEntries() const;
	SEntryInfo *GetEntry(int index);
	const Common::U32String &GetComposedFilePath() const {
		return _composedFilePath;
	}
	// VIS5 (engine 5.3): whether the directory read was of that kind, the hashes of the names of the entries (ascending, one for each
	// entry) and the entry of a name (-1 if there is none).
	bool IsVis5() const {
		return _vis5;
	}
	const Std::vector<unsigned int> &GetHashes() const {
		return _hashes;
	}
	int FindEntryByHash(unsigned int hash) const;
	// The table of a compiled game (TComposedFileManager::s_hashes and s_files in the original).
	static int FindSharedEntry(unsigned int hash);
	static const SEntryInfo *GetSharedEntry(long index);
	static int GetNumberOfSharedEntries();
	static void ClearSharedEntries();
	int FindEntry(const Common::U32String &path) const;
	// The hash the directory of a VIS5 container is sorted by: Jenkins' one-at-a-time hash of the characters of
	// the path with the backslashes turned into slashes, computed in 64 bits (the shifts to the right pull in
	// the bits above the 32nd; only the low 32 are kept at the end).
	static unsigned int HashName(const Common::U32String &path);
	wxString GetComposedFileExtension() const;
	wxString GetContainerFileExtension(wxString base, long index) const;

	bool Init(const wxFileName &composedFilePath, const wxString &encryptionKey, long offset);
	bool Open(TFile &outFile, const wxFileName &composedFilePath, long index);
	bool GetMemoryFile(TMemoryFile &outFile, const wxFileName &composedFilePath, long index);

	bool WriteToDisk(const wxFileName &path, const wxString &password, wxFile *log, EventHandler *handler);
	bool WriteToDisk(const wxString &password, wxFile *log, EventHandler *handler);
	// Extracts entry `index` to a new temp file (named from `a` and `b`) and
	// returns its path in `outPath`.
	bool Export(long index, wxFileName &outPath, const wxString &a, const wxString &b);
	// Appends an entry whose data is `data` (kept by pointer - the buffer must outlive WriteToDisk(); it's
	// compressed/encrypted in place there); returns true and `outName` = `name` with its extension replaced by
	// the "<ext>#<type letter>#<offset>#<index>#" reference this entry is looked up by.
	int AddData(const TMemoryBuffer &data, wxFileName name, wxFileName &outName, int flags);
	// The same for a file on disk. `names` caches the references already
	// handed out (by file path), so a file added twice is stored once.
	int AddFile(wxFileName file, wxFileName &outName, StringHashMap &names, int flags);
	// Appends the path a composed file would be written to (name + container
	// extension) to `outList`.
	bool AddComposedFile(const wxFileName &file, Std::vector<wxFileName> &outList);

private:
	bool InitEntries();
	// The entry `index` of this container: its own, or (VIS5, none of its own) the one of the shared table; null when there is none.
	const SEntryInfo *entryFor(long index) const;

	static Std::vector<unsigned int> *s_sharedHashes;
	static Std::vector<SEntryInfo> *s_sharedEntries;

	Std::vector<SEntryInfo> _entries;
	Std::vector<unsigned int> _hashes;  // VIS5: the hash of each entry's name
	bool _vis5 = false;
	Common::U32String _composedFilePath;
	Common::U32String _exeFile;
	Common::U32String _encryptionKey;
	long _offset = 0;
	TContainerTypeEnum _containerType = TContainerTypeEnum::kType0;
	bool _flag34 = false;
	bool _needsInit = false;
	bool _hadOpenError = false;
	wxCriticalSection _criticalSection;

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_COMPOSED_FILE_H

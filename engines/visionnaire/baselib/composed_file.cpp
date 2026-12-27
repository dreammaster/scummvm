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

#include "visionnaire/baselib/composed_file.h"

#include <cstdio>
#include <cstring>

#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/utils/event_handler.h"
#include "visionnaire/baselib/t_temp_file.h"
#include "visionnaire/baselib/build_progress_event.h"
#include "visionnaire/baselib/t_composed_file_manager.h"
#include "visionnaire/baselib/file.h"
#include "visionnaire/baselib/mem_file.h"

namespace Visionnaire {

std::function<void()> TComposedFile::onRetryLoad;
std::function<void(TComposedFile *, std::string)> TComposedFile::onError;

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/baselib/composedfile.cpp";

namespace {
// ByteStreamToLong/ByteStreamToULong(unsigned char*): a big-endian 32-bit value, sign-extended into the 64-bit
// result (even the "unsigned" one).
long ByteStreamToLong(const unsigned char *p) {
	return static_cast<long>(static_cast<int>((static_cast<unsigned int>(p[0]) << 24) | (p[1] << 16) |
	                                          (p[2] << 8) | p[3]));
}

// wxString::Format(L"%03ld", n) / L"%05ld".
std::wstring padded(long value, const char *format) {
	char text[32];
	std::snprintf(text, sizeof(text), format, value);
	return std::wstring(text, text + std::char_traits<char>::length(text));
}

// The one-letter code CSWTCH_289/CSWTCH_404 maps container types 1-6 to, 'v' for any other.
wchar_t containerLetter(TContainerTypeEnum type) {
	static const wchar_t kLetters[] = {L's', L'c', L'm', L'g', L'i', L'o'};
	int index = static_cast<int>(type) - 1;
	return (index >= 0 && index <= 5) ? kLetters[index] : L'v';
}
}  // namespace

TComposedFile::TComposedFile() = default;
TComposedFile::~TComposedFile() = default;

void TComposedFile::InitForWrite(long offset, TContainerTypeEnum containerType, bool flag) {
	_entries.clear();
	_offset = offset;
	_containerType = containerType;
	_flag34 = flag;
}

// Note it's the *composed file path* this stores the given file in (the embedded-exe layout writes the container
// into the exe itself) - not SetExeFile()'s separate field.
void TComposedFile::InitForWrite(long offset, const wxFileName &exeFile, bool flag, bool useAltContainerType) {
	_entries.clear();
	_composedFilePath = exeFile.GetFullPath().ToStdWstring();
	_offset = offset;
	_flag34 = flag;
	_containerType = useAltContainerType ? TContainerTypeEnum::kEmbeddedInExecutableAlt
	                 : TContainerTypeEnum::kEmbeddedInExecutable;
}

void TComposedFile::ClearEntries() {
	_entries.clear();
}

void TComposedFile::SetExeFile(const wxFileName &exeFile) {
	_exeFile = exeFile.GetFullPath().ToStdWstring();
}

int TComposedFile::GetNumberOfEntries() const {
	return static_cast<int>(_entries.size());
}

SEntryInfo *TComposedFile::GetEntry(int index) {
	return &_entries[static_cast<size_t>(index)];
}

// The container type picks the extension; the numbered ones ("v<letter>NNN") carry the container's volume number
// when it has one (>= 0), else just the bare 2-letter code.
wxString TComposedFile::GetComposedFileExtension() const {
	switch (_containerType) {
	case TContainerTypeEnum::kType0:
		return wxString(L"vis");
	case TContainerTypeEnum::kType1:
		return wxString(_offset >= 0 ? L"vs" + padded(_offset, "%03ld") : std::wstring(L"vs"));
	case TContainerTypeEnum::kType2:
		return wxString(_offset >= 0 ? L"vc" + padded(_offset, "%03ld") : std::wstring(L"vc"));
	case TContainerTypeEnum::kType3:
		return wxString(_offset >= 0 ? L"vv" + padded(_offset, "%03ld") : std::wstring(L"vv"));
	case TContainerTypeEnum::kType5:
		return wxString(_offset >= 0 ? L"vi" + padded(_offset, "%03ld") : std::wstring(L"vi"));
	case TContainerTypeEnum::kType6:
		return wxString(L"vo");
	case TContainerTypeEnum::kType4:
	case TContainerTypeEnum::kEmbeddedInExecutable:
	case TContainerTypeEnum::kEmbeddedInExecutableAlt:
		return wxString();
	default:
		x_assert(false, "false", kSourceFile, 0x21B);
		return wxString();
	}
}

// "<ext>#<type letter>#<volume>#<index>#"
wxString TComposedFile::GetContainerFileExtension(wxString base, long index) const {
	std::wstring text = base.ToStdWstring();
	text += L'#';
	text += containerLetter(_containerType);
	text += L'#' + padded(_offset, "%03ld") + L'#' + padded(index, "%05ld") + L'#';
	return wxString(text);
}

unsigned int TComposedFile::HashName(const std::wstring &path) {
	unsigned long long hash = 0;

	for (wchar_t character : path) {
		if (character == L'\\')
			character = L'/';

		hash += static_cast<unsigned long long>(static_cast<long long>(static_cast<int>(character)));
		hash += hash << 10;
		hash ^= hash >> 6;
	}

	hash *= 9;
	hash ^= hash >> 11;
	hash += hash << 15;
	return static_cast<unsigned int>(hash);
}

std::vector<unsigned int> TComposedFile::s_sharedHashes;
std::vector<SEntryInfo> TComposedFile::s_sharedEntries;

static int findHash(const std::vector<unsigned int> &hashes, unsigned int hash) {
	size_t low = 0;
	size_t high = hashes.size();

	while (low < high) {
		size_t middle = (low + high) / 2;

		if (hashes[middle] < hash)
			low = middle + 1;
		else
			high = middle;
	}

	return (low < hashes.size() && hashes[low] == hash) ? static_cast<int>(low) : -1;
}

int TComposedFile::FindEntryByHash(unsigned int hash) const {
	return findHash(_hashes, hash);
}

int TComposedFile::FindSharedEntry(unsigned int hash) {
	return findHash(s_sharedHashes, hash);
}

const SEntryInfo *TComposedFile::GetSharedEntry(long index) {
	return (index >= 0 && static_cast<size_t>(index) < s_sharedEntries.size()) ? &s_sharedEntries[static_cast<size_t>(index)] : nullptr;
}

int TComposedFile::GetNumberOfSharedEntries() {
	return static_cast<int>(s_sharedEntries.size());
}

void TComposedFile::ClearSharedEntries() {
	s_sharedHashes.clear();
	s_sharedEntries.clear();
}

const SEntryInfo *TComposedFile::entryFor(long index) const {
	if (_vis5 && _entries.empty())
		return GetSharedEntry(index);

	return (index >= 0 && static_cast<size_t>(index) < _entries.size()) ? &_entries[static_cast<size_t>(index)] : nullptr;
}

int TComposedFile::FindEntry(const std::wstring &path) const {
	return FindEntryByHash(HashName(path));
}

// Entries come out with no names and (VIS3) offsets made absolute.
bool TComposedFile::InitEntries() {
	wxCriticalSectionLocker locker(_criticalSection);

	if (!_needsInit && !_hadOpenError)
		return true;

	wxFileName path(_composedFilePath);
	TFile file;
	TMemoryBuffer buffer;

	// The "can't open" outcome - also what a too-large entry count reports.
	auto couldNotOpen = [&]() {
		_hadOpenError = true;
		if (onError)
			onError(this, "not found");
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded(L"Failed to initialize the composed file '%s'. Could not open.",
			                   path.GetFullPath().wc_str());
		_needsInit = false;
		return false;
	};
	auto notComposed = [&]() {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded(L"The file %s is not a composed file.", path.GetFullPath().wc_str());
	};
	auto invalidHeader = [&]() {
		_needsInit = false;
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded(L"Failed to initialize the composed file '%s'. Invalid header.",
			                   path.GetFullPath().wc_str());
		return false;
	};

	if (!file.OpenRead(path))
		return couldNotOpen();

	if (file.ReadToBuf(buffer, 8) != 8) {
		notComposed();
		return false;
	}
	unsigned char magic[4];
	std::memcpy(magic, buffer.GetData(), 4);
	_vis5 = magic[3] == '5';
	if (buffer.GetLen() != 8 || magic[0] != 'V' || magic[1] != 'I' || magic[2] != 'S' || (magic[3] != '3' && magic[3] != '5')) {
		notComposed();
		_needsInit = false;
		return false;
	}

	unsigned char head[4];
	std::memcpy(head, buffer.GetData() + 4, 4);

	auto invalidDirectory = [&]() {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded(L"Failed to initialize the composed file '%s'. Invalid header. Should be VIS3 or VIS5, but "
			                   L"was %s",
			                   path.GetFullPath().wc_str(), std::wstring(magic, magic + 4).c_str());
		_needsInit = false;
		return false;
	};

	unsigned long entryCount = static_cast<unsigned long>(ByteStreamToLong(head));

	// A volume of Nine Noir Lives (Character000.vc ...) is "VIS5" and the count -1: a file of data and no directory (the
	// directory of every entry is in the main container, see the shared table); it is a container that has no entries.
	if (_vis5 && static_cast<long>(entryCount) == -1) {
		_entries.clear();
		_hashes.clear();
		_needsInit = false;
		return true;
	}

	if (_vis5) {
		if (entryCount > 0xF423F)
			return couldNotOpen();

		// the hashes first, then the records {container, offset, size, flags}: the data is stored as it is, so the stored size is the
		// length too. The directory of the main container of a compiled game is kept in the shared table (the first one read, not the
		// savegame's), the others (the manual containers, the savegame container) have their own.
		unsigned long tableSize = entryCount * 20 + 6;
		buffer.Init(tableSize);

		if (file.ReadToBuf(buffer, tableSize) != tableSize || !buffer.Decrypt(wxString(_encryptionKey), nullptr, 0))
			return invalidDirectory();

		const unsigned char *data = buffer.GetData();

		if (data[0] != 'H' || data[1] != 'D' || data[2] != 'R')
			return invalidDirectory();

		const unsigned char *record = data + 3;
		const bool shared = TComposedFileManager::IsGameCompiled() && s_sharedHashes.empty() &&
		                    !TComposedFileManager::IsSavegameContainer(this);
		std::vector<unsigned int> &hashes = shared ? s_sharedHashes : _hashes;
		std::vector<SEntryInfo> &entries = shared ? s_sharedEntries : _entries;

		_entries.clear();
		_hashes.clear();
		hashes.clear();
		entries.clear();
		hashes.reserve(entryCount);

		for (unsigned long i = 0; i < entryCount; i++, record += 4)
			hashes.push_back(static_cast<unsigned int>(ByteStreamToLong(record)));

		for (unsigned long i = 0; i < entryCount; i++, record += 16) {
			SEntryInfo entry;

			entry.container = ByteStreamToLong(record);
			entry.containerOffset = ByteStreamToLong(record + 4);
			entry.byteSize = ByteStreamToLong(record + 8);
			entry.uncompressedLength = entry.byteSize;
			entry.contentFlags = ByteStreamToLong(record + 12);
			entries.push_back(entry);
		}
	} else {
		// The directory of the builds from 2015 on is big endian and its key is the MD5 of the narrow password.
		const EngineVersion savedVersion = g_engineVersion;
		// (5.3 takes 999,999 entries; the engines before it 99,999)
		const unsigned long maxCount = g_engineVersion >= EngineVersion::k53 ? 0xF423F : 0x1869F;
		bool tooMany = false;
		bool found = false;
		std::vector<SEntryInfo> entries;

		for (int attempt = 0; attempt < 2 && !found; attempt++) {
			const bool legacy = attempt == 1;

			if (legacy)
				g_engineVersion = EngineVersion::k2009;

			entryCount = legacy ? (static_cast<unsigned long>(head[0]) | (static_cast<unsigned long>(head[1]) << 8) |
			                       (static_cast<unsigned long>(head[2]) << 16) | (static_cast<unsigned long>(head[3]) << 24))
			                    : static_cast<unsigned long>(ByteStreamToLong(head));

			if (entryCount > maxCount) {
				tooMany = true;
				continue;
			}

			tooMany = false;
			unsigned long tableSize = entryCount * 16 + 6;
			file.Seek(8, 0);
			buffer.Init(tableSize);

			if (file.ReadToBuf(buffer, tableSize) != tableSize || !buffer.Decrypt(wxString(_encryptionKey), nullptr, 0))
				continue;

			const unsigned char *check = buffer.GetData();

			if (check[0] != 'H' || check[1] != 'D' || check[2] != 'R' || check[tableSize - 3] != 'E' || check[tableSize - 2] != 'N' ||
			    check[tableSize - 1] != 'D')
				continue;

			entries.clear();

			const unsigned char *record = check + 3;

			for (unsigned long i = 0; i < entryCount; i++, record += 16) {
				SEntryInfo entry;

				if (legacy) {
					auto little = [](const unsigned char *bytes) {
						return static_cast<long>(static_cast<unsigned long>(bytes[0]) | (static_cast<unsigned long>(bytes[1]) << 8) |
						                         (static_cast<unsigned long>(bytes[2]) << 16) | (static_cast<unsigned long>(bytes[3]) << 24));
					};

					entry.containerOffset = little(record);
					entry.byteSize = little(record + 4);
					entry.uncompressedLength = little(record + 8);
					entry.contentFlags = little(record + 12);
				} else {
					entry.containerOffset = ByteStreamToLong(record);
					entry.byteSize = ByteStreamToLong(record + 4);
					entry.uncompressedLength = ByteStreamToLong(record + 8);
					entry.contentFlags = ByteStreamToLong(record + 12);
				}

				entries.push_back(entry);
			}

			found = true;

			if (!legacy)
				g_engineVersion = savedVersion;
		}

		if (!found) {
			g_engineVersion = savedVersion;

			if (tooMany)
				return couldNotOpen();

			return invalidDirectory();
		}

		_hashes.clear();
		_entries = entries;
	}

	// Offsets in a VIS3 directory are relative to its own end; those of VIS5 are absolute.
	if (!_vis5) {
		long long base = file.GetCurrentPos();
		for (SEntryInfo &entry : _entries)
			entry.containerOffset += base;
	}
	file.Close();

	if (wxLog::loglevel > 2)
		wxLog::logexpanded(L"The composed file '%s' contains %ld files.", path.GetFullPath().wc_str(),
		                   static_cast<long>(entryCount));

	if (_hadOpenError && onRetryLoad) {
		onRetryLoad();
		_hadOpenError = false;
	}
	_needsInit = false;
	return true;
}

// (re)points the container at a file and loads it; with an explicit volume number the file's extension becomes
// the numbered "<ext><NNN>" form first.
bool TComposedFile::Init(const wxFileName &composedFilePath, const wxString &encryptionKey, long offset) {
	_composedFilePath = composedFilePath.GetFullPath().ToStdWstring();
	_encryptionKey = encryptionKey.ToStdWstring();
	if (offset == -1) {
		_needsInit = true;
		return InitEntries();
	}

	wxFileName file(_composedFilePath);
	std::wstring extension = file.GetExt().ToStdWstring();
	if (offset >= 0)
		extension += padded(offset, "%03ld");
	file.SetExt(wxString(extension));
	_composedFilePath = file.GetFullPath().ToStdWstring();
	_needsInit = true;
	return true;
}

// Opens `outFile` onto entry `index`'s byte range within the container, carrying the entry's content flags and
// uncompressed length (and the container's key, which the file keeps for decrypting) - and remembering the name
// it was asked for.
bool TComposedFile::Open(TFile &outFile, const wxFileName &composedFilePath, long index) {
	if (_needsInit || _hadOpenError)
		InitEntries();

	const SEntryInfo *found = entryFor(index);

	if (!found)
		return false;

	SEntryInfo entry = *found;

	wxFileName container(_composedFilePath);
	if (wxLog::loglevel > 2)
		wxLog::logexpanded(L"Loading file '%s' from composed file '%s'.", composedFilePath.GetFullPath().wc_str(),
		                   container.GetFullPath().wc_str());

	bool opened = outFile.OpenReadFromComposedFile(container, wxString(_encryptionKey),
	                                               static_cast<long>(entry.containerOffset),
	                                               static_cast<long>(entry.byteSize));
	outFile.SetContentFlags(static_cast<long>(entry.contentFlags));
	outFile.SetUncompressedLength(static_cast<long>(entry.uncompressedLength));
	outFile.SetOriginalPath(composedFilePath);
	return opened;
}

bool TComposedFile::GetMemoryFile(TMemoryFile &outFile, const wxFileName &/*composedFilePath*/, long index) {
	// Unlike Open() above, the original ignores InitEntries()'s own return value here and always falls through
	// to the bounds check below, which fails closed on its own if entries weren't actually (re)loaded.
	if (_needsInit || _hadOpenError)
		InitEntries();
	const SEntryInfo *found = entryFor(index);

	if (!found)
		return false;

	const SEntryInfo &entry = *found;
	wxFile file;
	if (!file.Open(wxFileName(_composedFilePath).GetFullPath(), 1))
		return false;

	if (!outFile.Reserve(static_cast<long>(entry.byteSize))) {
		if (wxLog::loglevel >= 0) {
			wxString fmt;
			toUTF(&fmt, "Memory for memory file %s with length %d could not be reserved");
			wxLog::logexpanded(fmt.wc_str(), wxFileName(_composedFilePath).GetFullPath().wc_str(),
			                   static_cast<int>(entry.byteSize));
		}
		return false;
	}

	unsigned char *buffer = outFile.GetBuffer();
	file.Seek(static_cast<unsigned long>(entry.containerOffset), 0);

	// The original's read loop re-issues wxFile::Read() for the *full* byteSize into the *same* buffer start on
	// every iteration rather than resuming from the current position/remaining count.
	long totalRead = static_cast<long>(
	                     file.Read(reinterpret_cast<char *>(buffer), static_cast<unsigned long>(entry.byteSize)));
	file.Close();

	if (totalRead != entry.byteSize) {
		outFile.ReleaseMemory();
		return false;
	}
	return true;
}

// File layout written.
bool TComposedFile::WriteToDisk(const wxFileName &path, const wxString &password, wxFile *log,
                                EventHandler *handler) {
	TFile out;
	wxFileName target = path;
	target.NormalizePath();
	if (!target.DirExists())
		target.Mkdir();

	wxString extension = GetComposedFileExtension();
	if (!extension.IsEmpty())
		target.SetExt(extension);

	if (log) {
		log->Write(wxString(L"C"));
		log->Write(wxString(L"-"));
	}

	if (!out.OpenWrite(target)) {
		out.Close();
		return false;
	}

	// An existing exe file is copied in verbatim first (and its length
	// recorded for the footer).
	wxFile exeFile;
	wxFileName exePath(_exeFile);
	int exeLength = 0;
	if (wxFile::Exists(exePath.GetFullPath()) && exeFile.Open(exePath.GetFullPath(), 1)) {
		exeLength = static_cast<int>(exeFile.Length());
		unsigned long copied = 0;
		out.PasteFile(exePath, password, 0, copied);
	}

	TMemoryBuffer directory;
	unsigned long directoryLength = 0;
	long directoryPosition = 0;
	if (_flag34) {
		directoryLength = static_cast<unsigned long>(_entries.size()) * 16 + 6;
		directory.Init(8);
		directory << 'V' << 'I' << 'S' << '3';
		directory << static_cast<long>(_entries.size());
		out.WriteFromBuf(directory, false);

		// Reserve the directory's space; it's overwritten below once every
		// entry's offset is known.
		directory.Init(directoryLength);
		static const unsigned char kBlank[16] = {0};
		directory.AppendData(kBlank, 3);
		for (size_t i = 0; i < _entries.size(); i++)
			directory.AppendData(kBlank, 16);
		directory.AppendData(kBlank, 3);
		out.WriteFromBuf(directory, false);
		directoryPosition = 8;
	}

	int index = 0;
	for (SEntryInfo &entry : _entries) {
		wxFileName name(entry.filename);
		name.NormalizePath();
		unsigned long storedLength = static_cast<unsigned long>(entry.byteSize);
		long long uncompressedLength = entry.byteSize;
		long long flags = entry.contentFlags;

		if (log)
			log->Write(name.GetFullPath());

		if (entry.memoryData) {
			if (!out.PasteData(*entry.memoryData, password, static_cast<long>(flags), storedLength)) {
				if (wxLog::loglevel >= 0)
					wxLog::logexpanded(L"F");
				storedLength = 0;
				uncompressedLength = 0;
			}
		} else {
			long position = out.GetCurrentPos();
			if (!out.PasteFile(name, password, static_cast<long>(flags), storedLength)) {
				if (wxLog::loglevel >= 0)
					wxLog::logexpanded(L"F");
				storedLength = 0;
				uncompressedLength = 0;
			} else if (flags & kContentPNGHeaderEncrypted) {
				long resume = out.GetCurrentPos();
				TFile source;
				if (!source.OpenRead(name)) {
					if (wxLog::loglevel >= 0)
						wxLog::logexpanded(L"F");
					flags &= ~static_cast<long long>(kContentPNGHeaderEncrypted);
				} else {
					unsigned long width = 0, height = 0;
					source.Seek(0x10, 0);
					source.ReadLong(width);
					source.Seek(0x14, 0);
					source.ReadLong(height);
					source.Close();

					TMemoryBuffer dimensions;
					dimensions << width;
					dimensions << height;
					dimensions.Encrypt(name.GetName(), nullptr, 0);
					const unsigned char *encrypted = dimensions.GetData();

					TMemoryBuffer part;
					part.AppendData(encrypted, 4);
					out.Seek(static_cast<unsigned long>(position + 0x10), 0);
					out.WriteFromBuf(part, true);
					part.ReleaseMemory();
					part.AppendData(encrypted + 4, 4);
					out.Seek(static_cast<unsigned long>(position + 0x14), 0);
					out.WriteFromBuf(part, true);
					part.ReleaseMemory();
					dimensions.ReleaseMemory();
					out.Seek(static_cast<unsigned long>(resume), 0);
				}
			}
		}

		entry.filename = name.GetFullPath().ToStdWstring();
		entry.byteSize = static_cast<long long>(storedLength);
		entry.uncompressedLength = uncompressedLength;
		entry.contentFlags = flags;

		if (handler) {
			BuildProgressEvent progress(3, index);
			handler->AddPendingEvent(&progress);
		}
		index++;
	}

	if (_flag34) {
		out.Seek(static_cast<unsigned long>(directoryPosition), 0);
		directory.Init(directoryLength);
		directory << 'H' << 'D' << 'R';
		long offset = 0;
		for (SEntryInfo &entry : _entries) {
			entry.containerOffset = offset;
			directory << static_cast<unsigned long>(offset);
			directory << static_cast<unsigned long>(entry.byteSize);
			directory << static_cast<unsigned long>(entry.uncompressedLength);
			directory << static_cast<long>(entry.contentFlags);
			offset += static_cast<long>(entry.byteSize);
		}
		directory << 'E' << 'N' << 'D';

		if (!directory.Encrypt(password, nullptr, 0)) {
			if (wxLog::loglevel >= 0)
				wxLog::logexpanded(L"F");
			out.Close();
			return false;
		}
		out.WriteFromBuf(directory, true);
	}

	if (exeLength != 0) {
		TMemoryBuffer footer;
		footer.Init(8);
		footer << static_cast<long>(exeLength);
		footer << 'C' << 'O' << 'M';
		out.WriteFromBuf(footer, false);
	}

	out.Close();
	if (log)
		log->Write(wxString(L"-"));
	return true;
}

bool TComposedFile::WriteToDisk(const wxString &password, wxFile *log, EventHandler *handler) {
	return WriteToDisk(wxFileName(_composedFilePath), password, log, handler);
}

bool TComposedFile::Export(long index, wxFileName &outPath, const wxString &a, const wxString &b) {
	if (index < 0 || index >= GetNumberOfEntries())
		return false;

	const SEntryInfo &entry = _entries[static_cast<size_t>(index)];
	TFile file;
	if (!file.OpenReadFromComposedFile(wxFileName(_composedFilePath), wxString(_encryptionKey),
	                                   static_cast<long>(entry.containerOffset), static_cast<long>(entry.byteSize)))
		return false;
	file.SetContentFlags(static_cast<long>(entry.contentFlags));

	outPath = TTempFile::AddTempFile(a, b);
	return file.WriteToFile(outPath);
}

int TComposedFile::AddData(const TMemoryBuffer &data, wxFileName name, wxFileName &outName, int flags) {
	long index = static_cast<long>(_entries.size());

	SEntryInfo entry;
	entry.filename = name.GetFullPath().ToStdWstring();
	entry.memoryData = const_cast<TMemoryBuffer *>(&data);
	entry.byteSize = static_cast<long long>(data.GetLen());
	entry.contentFlags = flags;
	_entries.push_back(entry);

	outName = name;
	outName.SetExt(GetContainerFileExtension(name.GetExt(), index));
	return 1;
}

int TComposedFile::AddFile(wxFileName file, wxFileName &outName, StringHashMap &names, int flags) {
	std::wstring key = file.GetFullPath().ToStdWstring();

	auto known = names.find(key);
	if (known != names.end()) {
		outName.Assign(wxString(known->second));
		return 1;
	}

	if (!file.IsOk() || file.GetName().IsEmpty() || !wxFile::Exists(wxString(key))) {
		if (!key.empty() && wxLog::loglevel > 0)
			wxLog::logexpanded(L"Failed to load file '%s'. File was not added.", file.GetFullPath().wc_str());
		return 0;
	}

	long index = static_cast<long>(_entries.size());
	SEntryInfo entry;
	entry.filename = key;
	entry.byteSize = wxFile(wxString(key)).Length();
	entry.contentFlags = flags;
	_entries.push_back(entry);

	std::wstring extension = file.GetExt().ToStdWstring();
	if (_containerType == TContainerTypeEnum::kEmbeddedInExecutableAlt)
		extension += L'#' + padded(_offset, "%03ld") + L"#m00000#";
	else if (_containerType == TContainerTypeEnum::kEmbeddedInExecutable)
		extension += L'#' + padded(_offset, "%03ld") + L'#' + padded(index, "%06ld") + L'#';
	else
		extension = GetContainerFileExtension(wxString(extension), index).ToStdWstring();

	outName = file;
	outName.SetExt(wxString(extension));
	names[key] = outName.GetFullPath().ToStdWstring();
	return 1;
}

bool TComposedFile::AddComposedFile(const wxFileName &file, std::vector<wxFileName> &outList) {
	if (file.GetName().IsEmpty())
		return false;

	if (!file.IsOk()) {
		if (wxLog::loglevel > 0)
			wxLog::logexpanded(L"Invalid file path '%s'. Composed file was not added.", file.GetFullPath().wc_str());
		return false;
	}

	wxFileName composed = file;
	composed.NormalizePath();
	composed.SetExt(GetComposedFileExtension());
	outList.push_back(composed);
	return true;
}

} // End of namespace Visionnaire

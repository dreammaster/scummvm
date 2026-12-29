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

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/file.h"
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/memstream.h"
#include "common/savefile.h"
#include "common/textconsole.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

static const char *const kUserDataDir = "userdata/";
static const char *const kTempDir = "tmp/";

// ---- wxString --------------------------------------------------------------------------------------------------------

bool wxString::ToLong(long *value, int base) const {
	if (_data.empty())
		return false;

	const Common::String narrow = encodeUtf8(_data);
	char *end = nullptr;
	const long parsed = strtol(narrow.c_str(), &end, base);

	if (*end != '\0')
		return false;

	*value = parsed;
	return true;
}

bool wxString::ToDouble(double *out) const {
	const Common::String narrow = encodeUtf8(_data);
	char *end = nullptr;
	const double value = strtod(narrow.c_str(), &end);

	if (end == narrow.c_str())
		return false;
	while (*end == ' ' || *end == '\t')
		++end;
	if (*end != '\0')
		return false;

	*out = value;
	return true;
}

// U32String::toLowercase() only changes ASCII letters; the games are also in German, Russian, Greek...
static Common::u32char_type_t toLower(Common::u32char_type_t c) {
	if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7) || (c >= 0x391 && c <= 0x3A9 && c != 0x3A2) ||
			(c >= 0x410 && c <= 0x42F))
		return c + 0x20;
	if (c >= 0x400 && c <= 0x40F)
		return c + 0x50;
	if ((c >= 0x100 && c <= 0x12F) || (c >= 0x132 && c <= 0x137) || (c >= 0x14A && c <= 0x177))
		return c | 1;
	if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E))
		return (c & 1) ? c + 1 : c;
	if (c == 0x178)
		return 0xFF;

	return c;
}

void wxString::MakeLower() {
	for (uint i = 0; i < _data.size(); i++)
		_data.setChar(toLower(_data[i]), i);
}

int wxString::CmpNoCase(const wxString &other) const {
	wxString a(*this), b(other);

	a.MakeLower();
	b.MakeLower();
	return a.Cmp(b);
}

int wxString::Cmp(const wxString &other) const {
	if (_data < other._data)
		return -1;
	return (_data == other._data) ? 0 : 1;
}

int wxString::Find(const wxString &sub) const {
	if (sub.IsEmpty())
		return 0;

	const uint32 pos = _data.find(sub._data);

	return pos == Common::U32String::npos ? -1 : static_cast<int>(pos);
}

int wxString::Replace(const wxString &strOld, const wxString &strNew, bool replaceAll) {
	if (strOld.IsEmpty())
		return 0;

	Common::U32String result;
	int count = 0;
	uint32 start = 0;

	while (replaceAll || count == 0) {
		const uint32 pos = _data.find(strOld._data, start);

		if (pos == Common::U32String::npos)
			break;

		result += Common::U32String(_data.c_str() + start, pos - start);
		result += strNew._data;
		start = pos + strOld._data.size();
		count++;
	}

	if (count)
		_data = result + Common::U32String(_data.c_str() + start, _data.size() - start);

	return count;
}

bool wxString::StartsWith(const wxString &prefix) const {
	return Mid(0, prefix.Length()).ToU32String() == prefix._data;
}

wxString wxString::Mid(int first, int count) const {
	if (first < 0 || static_cast<uint>(first) >= _data.size())
		return wxString();

	uint length = _data.size() - first;

	if (count >= 0)
		length = MIN<uint>(length, count);

	return wxString(Common::U32String(_data.c_str() + first, length));
}

Common::U32String wxString::decodeUtf8(const char *s, size_t length) {
	Common::U32String result;

	for (size_t i = 0; i < length;) {
		const byte c = s[i];
		uint32 code = c;
		uint extra = 0;
		bool valid = c < 0x80 || (c >= 0xC0 && c < 0xF8);

		if (c >= 0xF0) {
			extra = 3;
			code = c & 0x07;
		} else if (c >= 0xE0) {
			extra = 2;
			code = c & 0x0F;
		} else if (c >= 0xC0) {
			extra = 1;
			code = c & 0x1F;
		}

		valid = valid && i + extra < length;
		for (uint k = 1; valid && k <= extra; k++) {
			const byte next = s[i + k];

			valid = (next & 0xC0) == 0x80;
			code = (code << 6) | (next & 0x3F);
		}

		result += static_cast<Common::u32char_type_t>(valid ? code : c);
		i += valid ? extra + 1 : 1;
	}

	return result;
}

wxString wxConvertMB2WX(const char *s) {
	return wxString(s);
}

void toUTF(wxString *out, const char *utf8) {
	*out = wxString(utf8);
}

wxString CONVTOSTR(const int &value) {
	return wxString(Common::String::format("%d", value));
}

wxString CONVTOSTR(const long &value) {
	return wxString(Common::String::format("%ld", value));
}

wxStringTokenizer::wxStringTokenizer(const wxString &str, Common::u32char_type_t delimiter) {
	const Common::U32String &text = str.ToU32String();
	Common::U32String token;

	for (uint i = 0; i <= text.size(); i++) {
		if (i < text.size() && text[i] != delimiter) {
			token += text[i];
		} else if (!token.empty()) {
			_tokens.push_back(token);
			token.clear();
		}
	}
}

// ---- wxFileName ------------------------------------------------------------------------------------------------------

// The position after the last separator
static uint nameStart(const Common::U32String &path) {
	uint i = path.size();

	while (i > 0 && path[i - 1] != '/' && path[i - 1] != '\\')
		i--;

	return i;
}

// The position of the dot before the extension, or the end of the path
static uint extensionStart(const Common::U32String &path) {
	const uint start = nameStart(path);

	for (uint i = path.size(); i > start; i--) {
		if (path[i - 1] == '.')
			return i - 1;
	}

	return path.size();
}

wxFileName::wxFileName(const wxString &path, const wxString &name) : _fullPath(path.ToU32String()) {
	if (!_fullPath.empty() && _fullPath.lastChar() != '/')
		_fullPath += Common::u32char_type_t('/');

	_fullPath += name.ToU32String();
}

Common::U32String wxFileName::GetPath() const {
	const uint start = nameStart(_fullPath);

	return Common::U32String(_fullPath.c_str(), start ? start - 1 : 0);
}

wxString wxFileName::GetExt() const {
	return wxString(_fullPath).Mid(extensionStart(_fullPath) + 1);
}

void wxFileName::SetExt(const wxString &ext) {
	const wxString path = wxString(_fullPath).Mid(0, extensionStart(_fullPath));

	_fullPath = (path + "." + ext).ToU32String();
}

wxString wxFileName::GetFullName() const {
	return wxString(_fullPath).Mid(nameStart(_fullPath));
}

void wxFileName::SetFullName(const wxString &name) {
	_fullPath = (wxString(_fullPath).Mid(0, nameStart(_fullPath)) + name).ToU32String();
}

wxString wxFileName::GetName() const {
	const uint start = nameStart(_fullPath);
	const uint dot = extensionStart(_fullPath);

	// a dot at the very end is part of the name
	return wxString(_fullPath).Mid(start, dot + 1 == _fullPath.size() ? -1 : static_cast<int>(dot - start));
}

bool wxFileName::Exists() const {
	return wxFile::Exists(GetFullPath());
}

bool wxFileName::DirExists() const {
	return wxDir::Exists(wxString(GetPath()));
}

bool wxFileName::Mkdir() const {
	return Mkdir(wxString(GetPath()));
}

bool wxFileName::Mkdir(const wxString &dir, int /*permissions*/, int /*flags*/) {
	return wxDir::Exists(dir);
}

bool wxFileName::MakeRelativeTo(const wxFileName &base) {
	Common::U32String path = _fullPath;
	Common::U32String dir = base._fullPath;

	path.replace('\\', '/');
	dir.replace('\\', '/');
	if (!dir.empty() && dir.lastChar() != '/')
		dir += Common::u32char_type_t('/');

	// Split off the common leading folders, then climb out of the rest of the base
	uint common = 0;

	for (uint i = 0; i < dir.size() && i < path.size() && dir[i] == path[i]; i++) {
		if (dir[i] == '/')
			common = i + 1;
	}

	wxString result;

	for (uint i = common; i < dir.size(); i++) {
		if (dir[i] == '/')
			result += "../";
	}

	_fullPath = (result + wxString(path).Mid(common)).ToU32String();
	return true;
}

// ---- Files -----------------------------------------------------------------------------------------------------------

typedef Common::HashMap<Common::String, Common::Array<byte> > TempFiles;

static TempFiles *s_tempFiles = nullptr;

void wxDeleteTempFiles() {
	delete s_tempFiles;
	s_tempFiles = nullptr;
}

// The path as UTF-8 with forward slashes and no "./" before it
static Common::String cleanPath(const wxString &path) {
	Common::String result = wxString::encodeUtf8(path.ToU32String());

	result.replace('\\', '/');
	while (result.hasPrefix("./"))
		result.erase(0, 2);

	return result;
}

static bool isIn(const Common::String &path, const char *dir) {
	return path.hasPrefix(dir) || path + "/" == dir;
}

static bool isUserData(const Common::String &path) {
	return isIn(path, kUserDataDir);
}

static bool isTemp(const Common::String &path) {
	return isIn(path, kTempDir);
}

static Common::String savePrefix() {
	return ConfMan.getActiveDomainName() + "-";
}

// Saves have no folders, so only the name of the file is kept
static Common::String saveName(const Common::String &path) {
	const char *slash = strrchr(path.c_str(), '/');

	return savePrefix() + (slash ? slash + 1 : path.c_str());
}

static Common::SeekableReadStream *openForReading(const Common::String &path) {
	if (isTemp(path)) {
		if (!s_tempFiles || !s_tempFiles->contains(path))
			return nullptr;

		const Common::Array<byte> &data = (*s_tempFiles)[path];
		byte *copy = static_cast<byte *>(malloc(MAX<uint>(data.size(), 1)));

		Common::copy(data.begin(), data.end(), copy);
		return new Common::MemoryReadStream(copy, data.size(), DisposeAfterUse::YES);
	}

	if (isUserData(path))
		return g_system->getSavefileManager()->openForLoading(saveName(path));

	return SearchMan.createReadStreamForMember(Common::Path(path));
}

Common::SeekableReadStream *wxFile::CreateReadStream(const wxString &path) {
	const Common::String name = cleanPath(path);

	return name.empty() ? nullptr : openForReading(name);
}

Common::String wxFile::GetSaveFileName(const wxString &path) {
	return saveName(cleanPath(path));
}

wxFile::wxFile(const wxString &path) {
	Open(path, 1);
}

wxFile::~wxFile() {
	Close();
}

bool wxFile::Exists(const wxString &path) {
	const Common::String name = cleanPath(path);

	if (wxDir::Exists(path))
		return true;
	if (isTemp(name))
		return s_tempFiles && s_tempFiles->contains(name);
	if (isUserData(name))
		return g_system->getSavefileManager()->exists(saveName(name));

	return !name.empty() && Common::File::exists(Common::Path(name));
}

long wxFile::Length() const {
	if (_writing)
		return _data.size();

	return _stream ? static_cast<long>(_stream->size()) : 0;
}

bool wxFile::Open(const wxString &path, int mode) {
	if (mode == 2)
		return openForWriting(path, false);

	Close();

	const Common::String name = cleanPath(path);

	if (!name.empty())
		_stream = openForReading(name);

	return _stream != nullptr;
}

bool wxFile::Open(const wxString &path, const wxString &mode) {
	if (mode.StartsWith("r") && !mode.Contains("+"))
		return Open(path, 1);

	if (mode.StartsWith("r") && !Exists(path))
		return false;

	if (!openForWriting(path, mode.StartsWith("w")))
		return false;

	if (mode.StartsWith("a"))
		_pos = _data.size();

	return true;
}

bool wxFile::openForWriting(const wxString &path, bool truncate) {
	Close();
	_path = cleanPath(path);

	if (!isTemp(_path) && !isUserData(_path)) {
		warning("Attempt to write to '%s'", _path.c_str());
		return false;
	}

	Common::SeekableReadStream *existing = truncate ? nullptr : openForReading(_path);

	if (existing) {
		_data.resize(existing->size());
		_data.resize(existing->read(_data.data(), _data.size()));
		delete existing;
	} else {
		// even if nothing is written the file is made
		_dirty = true;
	}

	_writing = true;
	return true;
}

bool wxFile::Eof() const {
	if (_writing)
		return _eof;

	return !_stream || _stream->eos();
}

unsigned long wxFile::Read(void *buffer, unsigned long size) {
	if (!_writing)
		return _stream ? _stream->read(buffer, size) : 0;

	const uint32 left = _pos < _data.size() ? _data.size() - _pos : 0;

	if (size > left) {
		size = left;
		_eof = true;
	}
	if (size)
		memcpy(buffer, &_data[_pos], size);

	_pos += size;
	return size;
}

unsigned long wxFile::Write(const void *buffer, unsigned long size) {
	if (!_writing || !size)
		return 0;

	if (_pos + size > _data.size())
		_data.resize(_pos + size);

	memcpy(&_data[_pos], buffer, size);
	_pos += size;
	_dirty = true;
	return size;
}

unsigned long wxFile::Write(const wxString &text) {
	const Common::String narrow = wxString::encodeUtf8(text.ToU32String());

	return Write(narrow.c_str(), narrow.size());
}

void wxFile::Flush() {
	if (!_writing || !_dirty)
		return;

	_dirty = false;

	if (isTemp(_path)) {
		if (!s_tempFiles)
			s_tempFiles = new TempFiles();

		(*s_tempFiles)[_path] = _data;
		return;
	}

	// Not compressed, so that the original can read it too
	Common::OutSaveFile *file = g_system->getSavefileManager()->openForSaving(saveName(_path), false);
	bool stored = false;

	if (file) {
		file->write(_data.data(), _data.size());
		file->finalize();
		stored = !file->err();
		delete file;
	}
	if (!stored)
		warning("Could not write '%s'", _path.c_str());
}

bool wxFile::Seek(unsigned long offset, int mode) {
	if (!_writing)
		return _stream && _stream->seek(static_cast<int32>(offset), mode);

	int64 pos = static_cast<int32>(offset);

	if (mode == SEEK_CUR)
		pos += _pos;
	else if (mode == SEEK_END)
		pos += _data.size();
	if (pos < 0)
		return false;

	_pos = static_cast<uint32>(pos);
	_eof = false;
	return true;
}

void wxFile::Close() {
	Flush();
	delete _stream;
	_stream = nullptr;
	_writing = _dirty = _eof = false;
	_data.clear();
	_pos = 0;
}

bool wxRemoveFile(const wxString &file) {
	const Common::String name = cleanPath(file);

	if (isTemp(name)) {
		if (!s_tempFiles || !s_tempFiles->contains(name))
			return false;

		s_tempFiles->erase(name);
		return true;
	}

	return isUserData(name) && g_system->getSavefileManager()->removeSavefile(saveName(name));
}

// ---- wxDir -----------------------------------------------------------------------------------------------------------

// Saves have no folders, so a path there without an extension is taken for one: all the files have extensions.
bool wxDir::Exists(const wxString &path) {
	Common::String name = cleanPath(path);

	while (name.hasSuffix("/"))
		name.deleteLastChar();

	if (isTemp(name))
		return name + "/" == kTempDir;
	if (isUserData(name))
		return wxFileName(wxString(name)).GetExt().IsEmpty();

	return name == "." || (!name.empty() && SearchMan.isPathDirectory(Common::Path(name)));
}

bool wxDir::Open(const wxString &path) {
	const Common::String name = cleanPath(path);

	_all.clear();
	_entries.clear();
	_index = 0;

	if (!Exists(path))
		return false;

	if (isTemp(name)) {
		if (s_tempFiles) {
			for (TempFiles::const_iterator i = s_tempFiles->begin(); i != s_tempFiles->end(); ++i)
				_all.push_back(i->_key.c_str() + strlen(kTempDir));
		}
	} else if (isUserData(name)) {
		const Common::String prefix = savePrefix();
		const Common::StringArray saves = g_system->getSavefileManager()->listSavefiles(prefix + "*");

		for (uint i = 0; i < saves.size(); i++)
			_all.push_back(saves[i].c_str() + prefix.size());
	} else {
		SearchMan.getChildren(name == "." ? Common::Path() : Common::Path(name), _all, Common::Archive::kListAll);
	}

	return true;
}

bool wxDir::GetFirst(wxString *filename, const wxString &filespec, int /*flags*/) {
	const Common::String spec = filespec.IsEmpty() ? "*" : wxString::encodeUtf8(filespec.ToU32String());

	_index = 0;
	_entries.clear();
	for (uint i = 0; i < _all.size(); i++) {
		if (_all[i].matchString(spec))
			_entries.push_back(_all[i]);
	}

	return GetNext(filename);
}

bool wxDir::GetNext(wxString *filename) {
	if (_index >= _entries.size())
		return false;

	*filename = wxString(_entries[_index++]);
	return true;
}

wxString wxStandardPathsBase::GetUserDataDir() const {
	return wxString(kUserDataDir);
}

wxString wxStandardPathsBase::GetUserLocalDataDir() const {
	return wxString(kUserDataDir);
}

wxString wxStandardPathsBase::GetTempDir() const {
	return wxString(kTempDir);
}

wxString wxStandardPathsBase::GetExecutablePath() const {
	return wxFileName::GetCwd();
}

wxStandardPathsBase &wxGetAppTraitsStandardPaths() {
	static wxStandardPathsBase instance;
	return instance;
}

// ---- Log, time and system --------------------------------------------------------------------------------------------

int wxLog::loglevel = 0;

void wxLog::logexpanded(const char *fmt, ...) {
	va_list args;

	va_start(args, fmt);
	const Common::String text = Common::String::vformat(fmt, args);
	va_end(args);

	debug("%s", text.c_str());
}

TimeDate wxDateTime::GetTmNow() {
	TimeDate now;

	g_system->getTimeAndDate(now);
	return now;
}

int64 wxGetLocalTimeMillis() {
	// Static timers are made before there is a system
	return g_system ? g_system->getMillis() : 0;
}

void wxMilliSleep(long ms) {
	g_system->delayMillis(ms);
}

bool wxLaunchDefaultBrowser(const wxString &url) {
	return g_system->hasFeature(OSystem::kFeatureOpenUrl) && g_system->openUrl(wxString::encodeUtf8(url.ToU32String()));
}

} // End of namespace Visionnaire

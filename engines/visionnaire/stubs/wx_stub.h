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

#ifndef VISIONNAIRE_STUBS_WX_STUB_H
#define VISIONNAIRE_STUBS_WX_STUB_H

// Stand-in for the wxWidgets subset the engine uses, on top of ScummVM's strings and files.

#include "common/array.h"
#include "common/noncopyable.h"
#include "common/path.h"
#include "common/str-array.h"
#include "common/str.h"
#include "common/stream.h"
#include "common/system.h"
#include "common/ustr.h"

namespace Visionnaire {

class wxString {
public:
	wxString() {}
	// UTF-8, as the game data is; bytes that aren't valid UTF-8 are taken as Latin-1 characters
	wxString(const char *s) : _data(decodeUtf8(s, strlen(s))) {}
	wxString(const Common::String &s) : _data(decodeUtf8(s.c_str(), s.size())) {}
	wxString(const Common::U32String &s) : _data(s) {}
	wxString(const Common::u32char_type_t *s) : _data(s) {}

	bool ToLong(long *value, int base = 10) const;
	bool ToDouble(double *out) const;

	const Common::U32String &ToU32String() const {
		return _data;
	}
	Common::u32char_type_t GetChar(size_t index) const {
		return (index < _data.size()) ? _data[index] : 0;
	}
	const Common::u32char_type_t *wc_str() const {
		return _data.c_str();
	}
	const Common::u32char_type_t *c_str() const {
		return _data.c_str();
	}

	bool IsEmpty() const {
		return _data.empty();
	}
	size_t Length() const {
		return _data.size();
	}
	size_t Len() const {
		return _data.size();
	}
	int CmpNoCase(const wxString &other) const;
	int Cmp(const wxString &other) const;

	wxString &operator+=(const wxString &rhs) {
		_data += rhs._data;
		return *this;
	}
	friend wxString operator+(wxString lhs, const wxString &rhs) {
		lhs += rhs;
		return lhs;
	}
	bool operator==(const wxString &other) const {
		return _data == other._data;
	}
	bool operator!=(const wxString &other) const {
		return _data != other._data;
	}
	bool Contains(const wxString &other) const {
		return Find(other) != -1;
	}
	int Find(const wxString &sub) const;
	int Replace(const wxString &strOld, const wxString &strNew, bool replaceAll = true);
	bool StartsWith(const wxString &prefix) const;
	wxString Mid(int first, int count = -1) const;
	void MakeLower();

	// Converts implicitly to const char *; use c_str() to pass it to a variadic function
	class CharBuffer {
	public:
		explicit CharBuffer(const Common::String &s) : _narrow(s) {}
		operator const char *() const {
			return _narrow.c_str();
		}
		const char *c_str() const {
			return _narrow.c_str();
		}

	private:
		Common::String _narrow;
	};

	// UTF-8
	CharBuffer mb_str() const {
		return CharBuffer(encodeUtf8(_data));
	}

	static Common::U32String decodeUtf8(const char *s, size_t length);
	static Common::String encodeUtf8(const Common::U32String &text) {
		return text.encode(Common::kUtf8);
	}

private:
	Common::U32String _data;
};

/**
 * A file name. Relative names are looked up in the game's files, except for those in the folders that
 * wxStandardPathsBase gives (see wxFile).
 */
class wxFileName {
public:
	wxFileName() {}
	explicit wxFileName(const wxString &fullPath) : _fullPath(fullPath.ToU32String()) {}
	wxFileName(const wxString &path, const wxString &name);

	wxString GetFullPath() const {
		return wxString(_fullPath);
	}
	// The folder, without a trailing separator
	Common::U32String GetPath() const;
	wxString GetExt() const;
	void SetExt(const wxString &ext);
	wxString GetFullName() const;
	void SetFullName(const wxString &name);
	// The name without its folder and extension
	wxString GetName() const;

	bool IsOk() const {
		return !_fullPath.empty();
	}
	bool SameAs(const wxFileName &other) const {
		return _fullPath == other._fullPath;
	}
	bool Exists() const;
	bool FileExists() const {
		return Exists();
	}
	bool DirExists() const;
	bool IsAbsolute() const {
		return !_fullPath.empty() && (_fullPath[0] == '/' || (_fullPath.size() > 1 && _fullPath[1] == ':'));
	}
	void Assign(const wxString &fullPath) {
		_fullPath = fullPath.ToU32String();
	}
	void Clear() {
		_fullPath.clear();
	}

	// There is no current folder, and relative names are what the lookup needs
	void SetCwd() const {}
	void NormalizePath() {}
	bool MakeAbsolute() {
		return true;
	}
	static wxString GetCwd() {
		return wxString(".");
	}

	bool MakeRelativeTo(const wxFileName &base);

	// Only the folders for saves and temporary files can be "made", and they always exist
	bool Mkdir() const;
	static bool Mkdir(const wxString &dir, int permissions = 0777, int flags = 0);

private:
	Common::U32String _fullPath;
};

/** Lists the files and folders in a folder whose names match a wildcard. */
class wxDir {
public:
	static bool Exists(const wxString &path);

	bool Open(const wxString &path);
	bool GetFirst(wxString *filename, const wxString &filespec, int flags);
	bool GetNext(wxString *filename);

private:
	Common::StringArray _all;
	Common::StringArray _entries;
	uint _index = 0;
};

bool wxRemoveFile(const wxString &file);

class wxDateTime {
public:
	static TimeDate GetTmNow();
};

class wxStringTokenizer {
public:
	wxStringTokenizer(const wxString &str, Common::u32char_type_t delimiter);

	bool HasMoreTokens() const {
		return _index < _tokens.size();
	}
	wxString GetNextToken() {
		return wxString(_tokens[_index++]);
	}
	int CountTokens() const {
		return static_cast<int>(_tokens.size() - _index);
	}

private:
	Common::Array<Common::U32String> _tokens;
	uint _index = 0;
};

// Real wxWidgets key-code constants.
constexpr int WXK_BACK = 8;
constexpr int WXK_ESCAPE = 27;

struct wxRealPoint {
	float x;
	float y;

	constexpr wxRealPoint() : x(0.0f), y(0.0f) {}
	constexpr wxRealPoint(float newX, float newY) : x(newX), y(newY) {}
};

struct wxColour {
	byte red;
	byte green;
	byte blue;
	byte alpha;

	constexpr wxColour() : red(0), green(0), blue(0), alpha(255) {}
	constexpr wxColour(byte r, byte g, byte b, byte a = 255) : red(r), green(g), blue(b), alpha(a) {}

	void Set(byte r, byte g, byte b, byte a = 255) {
		red = r;
		green = g;
		blue = b;
		alpha = a;
	}
};

struct wxSize {
	int width;
	int height;

	constexpr wxSize() : width(0), height(0) {}
	constexpr wxSize(int w, int h) : width(w), height(h) {}

	void Set(int newWidth, int newHeight) {
		width = newWidth;
		height = newHeight;
	}
};

struct wxPoint {
	int x;
	int y;

	constexpr wxPoint() : x(0), y(0) {}
	constexpr wxPoint(int newX, int newY) : x(newX), y(newY) {}

	bool operator==(const wxPoint &other) const {
		return x == other.x && y == other.y;
	}
	bool operator!=(const wxPoint &other) const {
		return !(*this == other);
	}
	wxPoint operator+(const wxPoint &other) const {
		return wxPoint{x + other.x, y + other.y};
	}
	wxPoint operator-(const wxPoint &other) const {
		return wxPoint{x - other.x, y - other.y};
	}
	wxPoint &operator+=(const wxPoint &other) {
		x += other.x;
		y += other.y;
		return *this;
	}
	wxPoint &operator-=(const wxPoint &other) {
		x -= other.x;
		y -= other.y;
		return *this;
	}
};

struct wxRect {
	int x;
	int y;
	int width;
	int height;

	constexpr wxRect() : x(0), y(0), width(0), height(0) {}
	constexpr wxRect(int left, int top, int w, int h) : x(left), y(top), width(w), height(h) {}

	int GetWidth() const {
		return width;
	}
	int GetHeight() const {
		return height;
	}
	int GetLeft() const {
		return x;
	}
	int GetTop() const {
		return y;
	}
	int GetRight() const {
		return x + width - 1;
	}
	int GetBottom() const {
		return y + height - 1;
	}
	void SetLeft(int left) {
		x = left;
	}
	void SetTop(int top) {
		y = top;
	}
	void SetWidth(int w) {
		width = w;
	}
	void SetHeight(int h) {
		height = h;
	}
	// Real wxRect::SetRight()/SetBottom(): the width/height that makes that edge the last pixel.
	void SetRight(int right) {
		width = right - x + 1;
	}
	void SetBottom(int bottom) {
		height = bottom - y + 1;
	}
	bool IsEmpty() const {
		return width <= 0 || height <= 0;
	}
	bool Intersects(const wxRect &other) const {
		return x < other.x + other.width && other.x < x + width && y < other.y + other.height &&
		       other.y < y + height;
	}
	bool Contains(const wxPoint &pt) const {
		return pt.x >= x && pt.x < x + width && pt.y >= y && pt.y < y + height;
	}
};

// A floating-point rectangle, used where sub-pixel precision matters (e.g.
// TPictureIO::PreparePaint's scroll-adjusted paint area).
struct FloatRect {
	float x;
	float y;
	float width;
	float height;

	constexpr FloatRect() : x(0.0f), y(0.0f), width(0.0f), height(0.0f) {}
	constexpr FloatRect(float left, float top, float w, float h) : x(left), y(top), width(w), height(h) {}
};

/**
 * A file, in one of three places depending on its name:
 * - one of the game's files, which can only be read;
 * - one in the user data folder, which is a ScummVM save file;
 * - one in the temporary folder, which is kept in memory.
 */
class wxFile : public Common::NonCopyable {
public:
	wxFile() {}
	explicit wxFile(const wxString &path);
	~wxFile();

	static bool Exists(const wxString &path);
	/** The stream of a file for reading, which the caller deletes; null if there is none. */
	static Common::SeekableReadStream *CreateReadStream(const wxString &path);
	/** The name in the save manager of a file in the user data folder. */
	static Common::String GetSaveFileName(const wxString &path);
	long Length() const;
	/** Mode 2 is for reading and writing, any other for reading. */
	bool Open(const wxString &path, int mode);
	/** The mode is that of fopen(). */
	bool Open(const wxString &path, const wxString &mode);
	bool IsOpened() const {
		return _stream != nullptr || _writing;
	}
	bool Eof() const;
	unsigned long Read(void *buffer, unsigned long size);
	unsigned long Write(const void *buffer, unsigned long size);
	unsigned long Write(const wxString &text);
	void Flush();
	bool Seek(unsigned long offset, int mode);
	void Close();

private:
	bool openForWriting(const wxString &path, bool truncate);

	Common::SeekableReadStream *_stream = nullptr;

	// A file being written is kept here, and stored by Flush() and Close()
	bool _writing = false;
	bool _dirty = false;
	bool _eof = false;
	Common::String _path;
	Common::Array<byte> _data;
	uint32 _pos = 0;
};

/** Frees the files in the temporary folder. */
void wxDeleteTempFiles();

class wxLog {
public:
	// Below 0 nothing is logged, above 0 more is.
	static int loglevel;

	static void SetLogLevel(int level) {
		loglevel = level;
	}
	static void logexpanded(const char *fmt, ...) GCC_PRINTF(1, 2);
};

constexpr int wxLANGUAGE_UNKNOWN = 1;

class wxLocale {
public:
	static int GetSystemLanguage() {
		return wxLANGUAGE_UNKNOWN;
	}
	static wxString GetLanguageName(int /*language*/) {
		return wxString();
	}
	static wxString GetLanguageCode(int /*language*/) {
		return wxString();
	}
};

bool wxLaunchDefaultBrowser(const wxString &url);
wxString wxConvertMB2WX(const char *s);

int64 wxGetLocalTimeMillis();
void wxMilliSleep(long ms);

// toUTF(wxString*, const char*) - converts a narrow (assumed UTF-8) C string into a wxString, writing into the
// caller-provided output parameter.
void toUTF(wxString *out, const char *utf8);

wxString CONVTOSTR(const int &value);
wxString CONVTOSTR(const long &value);

class wxStandardPathsBase {
public:
	virtual ~wxStandardPathsBase() {}
	virtual wxString GetUserDataDir() const;
	virtual wxString GetUserLocalDataDir() const;
	virtual wxString GetTempDir() const;
	virtual wxString GetExecutablePath() const;
};

wxStandardPathsBase &wxGetAppTraitsStandardPaths();

// The engine runs in a single thread, so the locks do nothing.
class wxCriticalSection {
public:
	void Enter() {}
	void Leave() {}
};

class wxCriticalSectionLocker {
public:
	explicit wxCriticalSectionLocker(wxCriticalSection &) {}
	~wxCriticalSectionLocker() {}
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_STUBS_WX_STUB_H

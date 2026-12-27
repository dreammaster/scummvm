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

// Stand-in for the (customized) wxWidgets subset used by main().

#include <cstdio>
#include <cstdlib>
#include <cwctype>
#include <string>
#include <vector>

namespace Visionnaire {

enum wxPathFormat {
	wxPATH_NATIVE = 0,
	wxPATH_UNIX = 1,
	wxPATH_MAC = 2,
	wxPATH_DOS = 3,
	wxPATH_BEOS = 4,
	wxPATH_WIN = 5,
	wxPATH_VMS = 6,
};

class wxString {
public:
	wxString() = default;
	wxString(const wchar_t *s) : _data(s) {}
	// Like wxString(const char *) on Linux with a UTF-8 locale (the game data's strings are UTF-8); bytes that are
	// not valid UTF-8 are taken as Latin-1 characters.
	wxString(const char *s) : _data(decodeUtf8(s, std::char_traits<char>::length(s))) {}
	wxString(const std::wstring &s) : _data(s) {}

	bool ToLong(long *value, int base = 10) const {
		if (_data.empty())
			return false;
		wchar_t *end = nullptr;
		long parsed = std::wcstol(_data.c_str(), &end, base);
		if (*end != L'\0')
			return false;
		*value = parsed;
		return true;
	}
	const std::wstring &ToStdWstring() const {
		return _data;
	}
	wchar_t GetChar(size_t index) const {
		return (index < _data.size()) ? _data[index] : L'\0';
	}
	const wchar_t *wc_str() const {
		return _data.c_str();
	}
	const wchar_t *c_str() const {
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
	int CmpNoCase(const wxString &other) const {
		std::wstring a(_data), b(other._data);
		for (wchar_t &c : a)
			c = std::towlower(c);
		for (wchar_t &c : b)
			c = std::towlower(c);
		if (a < b)
			return -1;
		if (a > b)
			return 1;
		return 0;
	}
	int Cmp(const wxString &other) const {
		if (_data < other._data)
			return -1;
		if (_data > other._data)
			return 1;
		return 0;
	}

	wxString &operator+=(const wxString &rhs) {
		_data += rhs._data;
		return *this;
	}
	friend wxString operator+(wxString lhs, const wxString &rhs) {
		lhs += rhs;
		return lhs;
	}
	bool Contains(const wxString &other) const {
		return _data.find(other._data) != std::wstring::npos;
	}
	int Find(const wxString &sub) const {
		std::size_t pos = _data.find(sub._data);
		return pos == std::wstring::npos ? -1 : static_cast<int>(pos);
	}
	int Replace(const wxString &strOld, const wxString &strNew, bool replaceAll = true) {
		int count = 0;
		std::size_t pos = 0;
		while ((pos = _data.find(strOld._data, pos)) != std::wstring::npos) {
			_data.replace(pos, strOld._data.size(), strNew._data);
			pos += strNew._data.size();
			count++;
			if (!replaceAll)
				break;
		}
		return count;
	}

	bool StartsWith(const wxString &prefix) const {
		return _data.compare(0, prefix._data.size(), prefix._data) == 0;
	}
	wxString Mid(int first) const {
		return Mid(first, -1);
	}
	wxString Mid(int first, int count) const {
		if (first < 0 || static_cast<std::size_t>(first) > _data.size())
			return wxString();
		if (count < 0)
			return wxString(_data.substr(first));
		return wxString(_data.substr(first, static_cast<std::size_t>(count)));
	}

	// Stands in for wxString::mb_str(); real wxWidgets returns a
	// wxScopedCharBuffer that is implicitly convertible to const char*.
	class CharBuffer {
	public:
		explicit CharBuffer(std::string s) : _narrow(std::move(s)) {}
		operator const char*() const {
			return _narrow.c_str();
		}

	private:
		std::string _narrow;
	};

	// (UTF-8, as mb_str() gives on Linux with a UTF-8 locale)
	CharBuffer mb_str() const {
		return CharBuffer(encodeUtf8(_data));
	}

	static std::wstring decodeUtf8(const char *s, std::size_t length) {
		std::wstring result;

		result.reserve(length);
		for (std::size_t i = 0; i < length;) {
			unsigned char c = static_cast<unsigned char>(s[i]);
			unsigned long code = c;
			int extra = 0;

			if (c >= 0xF0 && c < 0xF8) {
				extra = 3;
				code = c & 0x07;
			} else if (c >= 0xE0) {
				extra = 2;
				code = c & 0x0F;
			} else if (c >= 0xC0) {
				extra = 1;
				code = c & 0x1F;
			}
			if (c >= 0xF8 || (c >= 0x80 && c < 0xC0))
				extra = -1;

			bool valid = extra >= 0;

			if (extra > 0) {
				valid = i + extra < length;
				for (int k = 1; valid && k <= extra; k++) {
					unsigned char next = static_cast<unsigned char>(s[i + k]);

					if ((next & 0xC0) != 0x80)
						valid = false;
					else
						code = (code << 6) | (next & 0x3F);
				}
			}
			if (!valid || extra < 0) {
				result += static_cast<wchar_t>(c);
				i++;
				continue;
			}
			if (code >= 0x10000 && sizeof(wchar_t) == 2) {
				code -= 0x10000;
				result += static_cast<wchar_t>(0xD800 + (code >> 10));
				result += static_cast<wchar_t>(0xDC00 + (code & 0x3FF));
			} else {
				result += static_cast<wchar_t>(code);
			}
			i += extra + 1;
		}
		return result;
	}

	static std::string encodeUtf8(const std::wstring &text) {
		std::string result;

		for (std::size_t i = 0; i < text.size(); i++) {
			unsigned long code = static_cast<unsigned long>(text[i]) & 0xFFFFFFFFUL;

			if (sizeof(wchar_t) == 2 && code >= 0xD800 && code < 0xDC00 && i + 1 < text.size() &&
			    static_cast<unsigned long>(text[i + 1]) >= 0xDC00 && static_cast<unsigned long>(text[i + 1]) < 0xE000) {
				code = 0x10000 + ((code - 0xD800) << 10) + (static_cast<unsigned long>(text[i + 1]) - 0xDC00);
				i++;
			}
			if (code < 0x80) {
				result += static_cast<char>(code);
			} else if (code < 0x800) {
				result += static_cast<char>(0xC0 | (code >> 6));
				result += static_cast<char>(0x80 | (code & 0x3F));
			} else if (code < 0x10000) {
				result += static_cast<char>(0xE0 | (code >> 12));
				result += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
				result += static_cast<char>(0x80 | (code & 0x3F));
			} else {
				result += static_cast<char>(0xF0 | (code >> 18));
				result += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
				result += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
				result += static_cast<char>(0x80 | (code & 0x3F));
			}
		}
		return result;
	}

	void MakeLower() {
		for (wchar_t &c : _data)
			c = std::towlower(c);
	}
	bool ToDouble(double *out) const {
		std::string narrow(_data.begin(), _data.end());
		char *end = nullptr;
		double value = std::strtod(narrow.c_str(), &end);
		if (end == narrow.c_str())
			return false;
		while (*end == ' ' || *end == '\t')
			++end;
		if (*end != '\0')
			return false;
		*out = value;
		return true;
	}

private:
	std::wstring _data;
};

class wxFileName {
public:
	wxFileName() = default;
	explicit wxFileName(const std::wstring &fullPath) : _fullPath(fullPath) {}
	wxFileName(const std::wstring &path, const std::wstring &name)
		: _fullPath(path.empty() || path.back() == L'/' ? path + name : path + L"/" + name) {}

	wxString GetFullPath() const {
		return wxString(_fullPath);
	}
	// Real wxFileName::GetPath() default behavior: the directory portion,
	// without a trailing separator (empty if there isn't one).
	std::wstring GetPath() const {
		std::size_t pos = _fullPath.find_last_of(L"/\\");
		return (pos == std::wstring::npos) ? std::wstring() : _fullPath.substr(0, pos);
	}
	// Real wxFileName::GetExt() behavior: everything after the last '.' in
	// the name portion (empty if there isn't one).
	wxString GetExt() const {
		std::size_t slash = _fullPath.find_last_of(L"/\\");
		std::size_t dot = _fullPath.find_last_of(L'.');
		if (dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash))
			return wxString();
		return wxString(_fullPath.substr(dot + 1));
	}
	void SetExt(const wxString &ext) {
		std::size_t slash = _fullPath.find_last_of(L"/\\");
		std::size_t dot = _fullPath.find_last_of(L'.');
		if (dot != std::wstring::npos && (slash == std::wstring::npos || dot > slash))
			_fullPath = _fullPath.substr(0, dot);
		_fullPath += L"." + ext.ToStdWstring();
	}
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
	bool IsAbsolute() const {
		return !_fullPath.empty() && (_fullPath[0] == L'/' || (_fullPath.size() > 1 && _fullPath[1] == L':'));
	}
	void Assign(const wxString &fullPath) {
		_fullPath = fullPath.ToStdWstring();
	}
	void SetCwd() const;
	void NormalizePath() {}
	void Clear() {
		_fullPath.clear();
	}
	bool MakeAbsolute();
	bool DirExists() const;
	bool Mkdir() const;
	wxString GetFullName() const {
		std::size_t pos = _fullPath.find_last_of(L"/\\");
		return wxString(pos == std::wstring::npos ? _fullPath : _fullPath.substr(pos + 1));
	}
	wxString GetName() const {
		wxString ext = GetExt();
		std::wstring fullName = GetFullName().ToStdWstring();
		if (ext.ToStdWstring().empty())
			return wxString(fullName);
		return wxString(fullName.substr(0, fullName.size() - ext.ToStdWstring().size() - 1));
	}
	void SetFullName(const wxString &name) {
		std::size_t pos = _fullPath.find_last_of(L"/\\");
		_fullPath = (pos == std::wstring::npos) ? name.ToStdWstring() : _fullPath.substr(0, pos + 1) + name.ToStdWstring();
	}

	bool MakeRelativeTo(const wxFileName &base);

	static bool Mkdir(const wxString &dir, int permissions = 0777, int flags = 0);
	static wxString GetCwd();

private:
	std::wstring _fullPath;
};

// GetFirst()/GetNext() list matching entries of an opened directory one at a time; `filespec` is a wildcard ('*'
// and '?') matched against the entry name, and a flags value of 0 lists files and directories alike, excluding
// "." and "..".
class wxDir {
public:
	static bool Exists(const wxString &path);

	bool Open(const wxString &path);
	bool GetFirst(wxString *filename, const wxString &filespec, int flags);
	bool GetNext(wxString *filename);

private:
	std::vector<std::wstring> _all;
	std::vector<std::wstring> _entries;
	std::size_t _index = 0;
};

bool wxRemoveFile(wxString file);

class wxDateTime {
public:
	static struct tm *GetTmNow();
};

class wxStringTokenizer {
public:
	wxStringTokenizer(const wxString &str, wchar_t delimiter) {
		std::wstring s = str.ToStdWstring();
		std::size_t pos = 0;
		while (pos < s.size()) {
			std::size_t next = s.find(delimiter, pos);
			if (next == std::wstring::npos) {
				if (pos < s.size())
					_tokens.push_back(s.substr(pos));
				break;
			}
			if (next > pos)
				_tokens.push_back(s.substr(pos, next - pos));
			pos = next + 1;
		}
	}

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
	std::vector<std::wstring> _tokens;
	std::size_t _index = 0;
};

// Real wxWidgets key-code constants.
constexpr int WXK_BACK = 8;
constexpr int WXK_ESCAPE = 27;

struct wxRealPoint {
	float x = 0.0f;
	float y = 0.0f;
};

// A colour of four bytes, red first (the layout of wxColour in the original: Set() stores them in this order).
struct wxColour {
	unsigned char red = 0;
	unsigned char green = 0;
	unsigned char blue = 0;
	unsigned char alpha = 255;

	wxColour() = default;
	wxColour(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255) : red(r), green(g), blue(b), alpha(a) {}

	void Set(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255) {
		red = r;
		green = g;
		blue = b;
		alpha = a;
	}
};

struct wxSize {
	int width = 0;
	int height = 0;

	void Set(int newWidth, int newHeight) {
		width = newWidth;
		height = newHeight;
	}
};

struct wxPoint {
	int x = 0;
	int y = 0;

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
	int x = 0;
	int y = 0;
	int width = 0;
	int height = 0;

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
	float x = 0.0f;
	float y = 0.0f;
	float width = 0.0f;
	float height = 0.0f;
};

// The kinds of the entries of a command line description (wxCmdLineEntryType) ...
enum wxCmdLineEntryType {
	wxCMD_LINE_SWITCH = 0,
	wxCMD_LINE_OPTION = 1,
	wxCMD_LINE_PARAM = 2,
	wxCMD_LINE_USAGE_TEXT = 3,
	wxCMD_LINE_NONE = 4
};

// ... the type of the value of an option or parameter (wxCmdLineParamType) ...
enum wxCmdLineParamType {
	wxCMD_LINE_VAL_STRING = 0,
	wxCMD_LINE_VAL_NUMBER = 1,
	wxCMD_LINE_VAL_DATE = 2,
	wxCMD_LINE_VAL_DOUBLE = 3,
	wxCMD_LINE_VAL_NONE = 4
};

// ... and the flags (wxCMD_LINE_OPTION_MANDATORY ...). A parameter without wxCMD_LINE_PARAM_OPTIONAL is mandatory.
constexpr int wxCMD_LINE_OPTION_MANDATORY = 0x01;
constexpr int wxCMD_LINE_PARAM_OPTIONAL = 0x02;
constexpr int wxCMD_LINE_PARAM_MULTIPLE = 0x04;
constexpr int wxCMD_LINE_OPTION_HELP = 0x08;
constexpr int wxCMD_LINE_NEEDS_SEPARATOR = 0x10;

// One entry of the description of a command line (as in wxWidgets 3: narrow strings).
struct wxCmdLineEntryDesc {
	wxCmdLineEntryType kind;
	const char *shortName;
	const char *longName;
	const char *description;
	wxCmdLineParamType type;
	int flags;
};

/**
 * The parser of the command line, as wxWidgets' wxCmdLineParser (the part the engine uses): a switch or an
 * option is given by its short name (`-w`, `-ll warning`, `-ll=warning`) or its long name (`--window`,
 * `--loglevel=warning`); what is not an option is a parameter.
 */
class wxCmdLineParser {
public:
	wxCmdLineParser() = default;
	~wxCmdLineParser() = default;

	void SetCmdLine(int argc, char **argv);
	/** `desc` ends with an entry of the kind wxCMD_LINE_NONE; the strings must stay alive. */
	void SetDesc(const wxCmdLineEntryDesc *desc);
	int Parse(bool giveUsage = true);
	void Usage() const;

	/** The switch or option is on the command line (by short or long name). */
	bool Found(const wxString &name) const;
	/** The option is on the command line; its value is put into `value`. */
	bool Found(const wxString &name, wxString *value) const;
	bool Found(const wxString &name, long *value) const;

	size_t GetParamCount() const {
		return _params.size();
	}
	wxString GetParam(size_t n = 0) const {
		return (n < _params.size()) ? wxString(_params[n]) : wxString();
	}

private:
	struct Option {
		wxCmdLineEntryDesc desc;
		bool present = false;
		std::wstring text;
		long number = 0;
	};

	Option *find(const std::wstring &name, bool shortName);
	const Option *find(const wxString &name) const;
	bool store(Option &option, const std::wstring &value, std::wstring &error);

	std::vector<std::wstring> _args; ///< the arguments without the name of the program
	std::wstring _programName;
	std::vector<Option> _options;
	std::vector<wxCmdLineEntryDesc> _paramDescs;
	std::vector<std::wstring> _params;
};

class wxFile {
public:
	wxFile() = default;
	explicit wxFile(const wxString &path);
	~wxFile();

	static bool Exists(const wxString &path);
	long Length() const;
	bool Open(const wxString &path, int mode);
	bool Open(const wxString &path, const wxString &mode);
	bool IsOpened() const {
		return _handle != nullptr;
	}
	bool Eof() const;
	unsigned long Read(char *buffer, unsigned long size);
	unsigned long Read(void *buffer, unsigned long size) {
		return Read(static_cast<char *>(buffer), size);
	}
	unsigned long Write(const void *buffer, unsigned long size);
	unsigned long Write(const wxString &text);
	void Flush();
	bool Seek(unsigned long offset, int mode);
	void Close();

private:
	std::FILE *_handle = nullptr;
};

class wxLog {
public:
	// Signed so `js` (jump-if-negative) checks against it stay meaningful.
	static int loglevel;

	static void SetVerbose(bool verbose);
	static void SetLogLevel(int level) {
		loglevel = level;
	}
	/** Makes `target` the place the messages go to; returns the one before (whose owner the caller becomes). */
	static class wxLogStderr *SetActiveTarget(class wxLogStderr *target);
	static void logexpanded(const wchar_t *fmt, ...);
};

/** A log target that writes to a file (stderr for wxLogStderr() without one). */
class wxLogStderr {
public:
	explicit wxLogStderr(std::FILE *fp) : _fp(fp) {}

	std::FILE *GetFile() const {
		return _fp;
	}

private:
	std::FILE *_fp;
};

bool wxInitialize();
void wxUninitialize();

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

inline bool wxLaunchDefaultBrowser(const wxString &/*url*/) {
	return false;
}
wxString wxConvertMB2WX(const char *s);

long long wxGetLocalTimeMillis();
/** Makes the time of the engine (wxGetLocalTimeMillis, wxMilliSleep, SDL_GetTicks) go `scale` times as fast as the clock of the system: a headless
 *  run that waits for what the game waits for (a pause of two seconds, a cutscene) gets there sooner. 1: as it is. */
void SetEngineTimeScale(double scale);
void wxMilliSleep(long ms);

// toUTF(wxString*, const char*) - converts a narrow (assumed UTF-8) C string into a wxString, writing into the
// caller-provided output parameter.
void toUTF(wxString *out, const char *utf8);

wxString CONVTOSTR(const int &value);
wxString CONVTOSTR(const long &value);

// Stand-in for wxWidgets' wxStandardPathsBase, which real TStandardPaths (see t_standard_paths.h) holds a pointer
// to and forwards most calls to.
class wxStandardPathsBase {
public:
	virtual ~wxStandardPathsBase() = default;
	virtual wxString GetUserDataDir() const;
	virtual wxString GetUserLocalDataDir() const;
	virtual wxString GetTempDir() const;
	virtual wxString GetExecutablePath() const;
};

wxStandardPathsBase &wxGetAppTraitsStandardPaths();

// wxCriticalSection is a plain mutex wrapper in real wxWidgets; several
// classes (e.g. TComposedFile) embed one as an instance member.
class wxCriticalSection {
public:
	void Enter();
	void Leave();
};

class wxCriticalSectionLocker {
public:
	explicit wxCriticalSectionLocker(wxCriticalSection &cs) : _cs(cs) {
		_cs.Enter();
	}
	~wxCriticalSectionLocker() {
		_cs.Leave();
	}

private:
	wxCriticalSection &_cs;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_STUBS_WX_STUB_H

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

#define FORBIDDEN_SYMBOL_ALLOW_ALL


#include "common/system.h"
#include "engines/engine.h"

#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vscommon/scripting/lua_api.h"
#include "visionnaire/vscommon/scripting/lua_std_libs.h"

// All the files are read and written with wxFile: the files of the game can only be read, and those in the folder of the
// user (localAppDir) are ScummVM's save files, which have no folders and no dates.

namespace Visionnaire {

static wxString utf(const char *text) {
	wxString result;

	toUTF(&result, text);
	return result;
}

/** nil, the message and the number of an error of the C library. */
static int pushError(lua_State *state, const char *name, const char *message, int number) {
	lua_pushnil(state);
	if (name)
		lua_pushfstring(state, "%s: %s", name, message);
	else
		lua_pushstring(state, message);
	lua_pushinteger(state, number);
	return 3;
}

static int pushNotFound(lua_State *state, const char *name) {
	return pushError(state, name, "No such file or directory", 2);
}

static int pushDenied(lua_State *state, const char *name) {
	return pushError(state, name, "Permission denied", 13);
}

static int pushTrue(lua_State *state) {
	lua_pushboolean(state, 1);
	return 1;
}

/** Makes a library: a global, and in package.loaded for require(). */
static void openLibrary(lua_State *state, const char *name, const luaL_Reg *functions) {
	luaL_newlib(state, functions);
	lua_getfield(state, LUA_REGISTRYINDEX, "_LOADED");
	lua_pushvalue(state, -2);
	lua_setfield(state, -2, name);
	lua_pop(state, 1);
	lua_pushvalue(state, -1);
	lua_setglobal(state, name);
}

// ---------------------------------------------------------------------------------------------------------------------
// io

static const char *const kFileHandle = "FILE*";

/** An open file. The whole of it is in memory: scripts read it in small pieces. */
class ScriptFile {
public:
	bool open(const char *name, const char *mode) {
		const bool update = strchr(mode, '+') != nullptr;

		_readable = *mode == 'r' || update;
		_writable = *mode != 'r' || update;
		_append = *mode == 'a';
		if (!_file.Open(utf(name), wxString(mode)))
			return false;

		if (*mode != 'w') {
			_file.Seek(0, SEEK_SET);
			_data.resize(_file.Length());
			_size = _data.empty() ? 0 : _file.Read(_data.data(), _data.size());
		}

		return true;
	}

	void flush() {
		if (_dirty) {
			_file.Seek(0, SEEK_SET);
			_file.Write(_data.data(), _size);
			_dirty = false;
		}
		_file.Flush();
	}

	void close() {
		flush();
		_file.Close();
	}

	bool isReadable() const {
		return _readable;
	}

	bool isWritable() const {
		return _writable;
	}

	int peek() const {
		return _pos < _size ? _data[_pos] : -1;
	}

	const char *current() const {
		return reinterpret_cast<const char *>(_data.data()) + _pos;
	}

	uint32 left() const {
		return _pos < _size ? _size - _pos : 0;
	}

	void skip(uint32 count) {
		_pos += count;
	}

	void write(const char *text, uint32 size) {
		if (_append)
			_pos = _size;
		if (!size)
			return;

		if (_pos + size > _data.size())
			_data.resize((_pos + size) * 2);

		memcpy(&_data[_pos], text, size);
		_pos += size;
		_size = MAX(_size, _pos);
		_dirty = true;
	}

	bool seek(int64 offset, int mode) {
		if (mode == SEEK_CUR)
			offset += _pos;
		else if (mode == SEEK_END)
			offset += _size;
		if (offset < 0 || offset > 0x7FFFFFFF)
			return false;

		_pos = static_cast<uint32>(offset);
		return true;
	}

	uint32 pos() const {
		return _pos;
	}

private:
	wxFile _file;
	Common::Array<byte> _data; // with room for more than _size
	uint32 _size = 0;
	uint32 _pos = 0;
	bool _readable = false;
	bool _writable = false;
	bool _append = false;
	bool _dirty = false;
};

/** The userdata of a file. The console files have none: they read nothing, and what is written to them is lost. */
struct LuaFile {
	ScriptFile *file;
	bool console;
	bool closed;
};

static LuaFile *toLuaFile(lua_State *state, int index) {
	return static_cast<LuaFile *>(luaL_checkudata(state, index, kFileHandle));
}

static LuaFile *toOpenFile(lua_State *state, int index) {
	LuaFile *file = toLuaFile(state, index);

	if (file->closed)
		luaL_error(state, "attempt to use a closed file");
	return file;
}

static LuaFile *newFile(lua_State *state, bool console) {
	LuaFile *result = static_cast<LuaFile *>(lua_newuserdata(state, sizeof(LuaFile)));

	result->file = nullptr;
	result->console = console;
	result->closed = !console;
	luaL_getmetatable(state, kFileHandle);
	lua_setmetatable(state, -2);
	return result;
}

/** Leaves the file on the stack, or nothing if it could not be opened. */
static bool openFile(lua_State *state, const char *name, const char *mode) {
	LuaFile *result = newFile(state, false);

	result->file = new ScriptFile();
	if (result->file->open(name, mode)) {
		result->closed = false;
		return true;
	}

	delete result->file;
	result->file = nullptr;
	lua_pop(state, 1);
	return false;
}

/** The results of opening the file `name` that failed. */
static int pushOpenError(lua_State *state, const char *name) {
	return wxFile::Exists(utf(name)) || wxDir::Exists(utf(name)) ? pushDenied(state, name) : pushNotFound(state, name);
}

/** The error of the functions that need the file. */
static int raiseOpenError(lua_State *state, const char *name) {
	pushOpenError(state, name);
	lua_pop(state, 1);

	const char *message = lua_tostring(state, -1);

	if (isLua54())
		return luaL_error(state, "cannot open file '%s' (%s)", name, message + strlen(name) + 2);
	return luaL_argerror(state, 1, message);
}

static void deleteFile(LuaFile *file) {
	if (file->file)
		file->file->close();
	delete file->file;
	file->file = nullptr;
	file->closed = true;
}

static int f_close(lua_State *state) {
	LuaFile *file = toOpenFile(state, 1);

	if (file->console) {
		lua_pushnil(state);
		lua_pushstring(state, "cannot close standard file");
		return 2;
	}

	deleteFile(file);
	return pushTrue(state);
}

static int f_gc(lua_State *state) {
	deleteFile(toLuaFile(state, 1));
	return 0;
}

static int f_tostring(lua_State *state) {
	LuaFile *file = toLuaFile(state, 1);

	if (file->closed)
		lua_pushliteral(state, "file (closed)");
	else
		lua_pushfstring(state, "file (%p)", static_cast<void *>(file));
	return 1;
}

static int readNumber(lua_State *state, ScriptFile &file) {
	char text[200];
	uint32 size = 0;

	while (file.peek() == ' ' || (file.peek() >= '\t' && file.peek() <= '\r'))
		file.skip(1);
	while (size < sizeof(text) - 1 && file.peek() > 0 && strchr("0123456789abcdefxABCDEFX.+-pP", file.peek())) {
		text[size++] = static_cast<char>(file.peek());
		file.skip(1);
	}

	text[size] = 0;
	lua_pushlstring(state, text, size);
	if (!lua_isnumber(state, -1)) {
		lua_pop(state, 1);
		return 0;
	}

	const lua_Number value = lua_tonumber(state, -1);

	lua_pop(state, 1);
	if (isLua54() && !strpbrk(text, ".eEpPxX") && value >= -9e15 && value <= 9e15)
		lua_pushinteger(state, static_cast<lua_Integer>(value));
	else
		lua_pushnumber(state, value);
	return 1;
}

static int readLine(lua_State *state, ScriptFile &file, bool keepNewLine) {
	const uint32 left = file.left();

	if (!left)
		return 0;

	const char *start = file.current();
	const char *end = static_cast<const char *>(memchr(start, '\n', left));
	const uint32 size = end ? end - start : left;

	lua_pushlstring(state, start, end && keepNewLine ? size + 1 : size);
	file.skip(end ? size + 1 : size);
	return 1;
}

static int readChars(lua_State *state, ScriptFile &file, lua_Number count) {
	const uint32 left = file.left();

	if (!left)
		return 0;

	const uint32 size = count < left ? static_cast<uint32>(MAX<lua_Number>(count, 0)) : left;

	lua_pushlstring(state, file.current(), size);
	file.skip(size);
	return 1;
}

static int readAll(lua_State *state, ScriptFile &file) {
	const uint32 left = file.left();

	lua_pushlstring(state, left ? file.current() : "", left);
	file.skip(left);
	return 1;
}

/** The formats of read(): a number (that many bytes), "*n", "*l", "*L", "*a" (the star is optional in later versions). */
static int readFormats(lua_State *state, LuaFile *handle, int first) {
	ScriptFile empty;
	ScriptFile &file = handle->file ? *handle->file : empty;
	const int top = lua_gettop(state);
	int results = 0;

	if (handle->file && !file.isReadable())
		return pushError(state, nullptr, "Bad file descriptor", 9);

	if (top < first) {
		if (!readLine(state, file, false))
			lua_pushnil(state);
		return 1;
	}

	for (int arg = first; arg <= top; arg++) {
		int ok = 0;

		if (lua_type(state, arg) == LUA_TNUMBER) {
			ok = readChars(state, file, lua_tonumber(state, arg));
		} else {
			const char *format = lua_tostring(state, arg);

			if (format && *format == '*')
				format++;
			switch (format ? *format : 0) {
			case 'n':
				ok = readNumber(state, file);
				break;
			case 'l':
				ok = readLine(state, file, false);
				break;
			case 'L':
				ok = readLine(state, file, true);
				break;
			case 'a':
				ok = readAll(state, file);
				break;
			default:
				return luaL_argerror(state, arg, "invalid format");
			}
		}

		results++;
		if (!ok) {
			lua_pushnil(state);
			break;
		}
	}

	return results;
}

/** Writes the arguments from `first` on. False if the file is only for reading. */
static bool writeValues(lua_State *state, LuaFile *file, int first) {
	const int top = lua_gettop(state);

	for (int arg = first; arg <= top; arg++) {
		size_t size;
		const bool isNumber = lua_type(state, arg) == LUA_TNUMBER;
		const char *text = luaL_checklstring(state, arg, &size);

		// Lua 5.4 writes a whole number without the ".0" that it has as a string
		if (isNumber && size > 2 && !strcmp(text + size - 2, ".0"))
			size -= 2;
		if (file->file && !file->file->isWritable())
			return false;
		if (file->file)
			file->file->write(text, size);
	}

	return true;
}

static bool isOpenMode(const char *mode) {
	if (!*mode || !strchr("rwa", *mode++))
		return false;
	if (*mode == '+')
		mode++;
	if (*mode == 'b')
		mode++;
	if (*mode == '+')
		mode++;
	return !*mode;
}

static int io_open(lua_State *state) {
	const char *name = luaL_checkstring(state, 1);
	const char *mode = luaL_optstring(state, 2, "r");

	if (!isOpenMode(mode))
		return luaL_argerror(state, 2, "invalid mode");

	return openFile(state, name, mode) ? 1 : pushOpenError(state, name);
}

// The default files are in the registry
static const char *const kDefaultInput = "VisionaireInput";
static const char *const kDefaultOutput = "VisionaireOutput";

static LuaFile *pushDefault(lua_State *state, const char *which) {
	lua_getfield(state, LUA_REGISTRYINDEX, which);

	LuaFile *file = static_cast<LuaFile *>(lua_touserdata(state, -1));

	if (file->closed)
		luaL_error(state, "standard file is closed");
	return file;
}

/** io.input() and io.output(): the default file, after it was changed to the argument, if there is one. */
static int setDefault(lua_State *state, const char *which, const char *mode) {
	if (!lua_isnoneornil(state, 1)) {
		const char *name = lua_tostring(state, 1);

		if (!name) {
			toOpenFile(state, 1);
			lua_pushvalue(state, 1);
		} else if (!openFile(state, name, mode)) {
			return raiseOpenError(state, name);
		}
		lua_setfield(state, LUA_REGISTRYINDEX, which);
	}

	lua_getfield(state, LUA_REGISTRYINDEX, which);
	return 1;
}

static int io_input(lua_State *state) {
	return setDefault(state, kDefaultInput, "r");
}

static int io_output(lua_State *state) {
	return setDefault(state, kDefaultOutput, "w");
}

static int io_close(lua_State *state) {
	if (lua_isnone(state, 1))
		lua_getfield(state, LUA_REGISTRYINDEX, kDefaultOutput);
	return f_close(state);
}

static int io_type(lua_State *state) {
	luaL_checkany(state, 1);

	const LuaFile *file = static_cast<LuaFile *>(lua_touserdata(state, 1));

	luaL_getmetatable(state, kFileHandle);
	if (!file || !lua_getmetatable(state, 1) || !lua_rawequal(state, -2, -1))
		lua_pushnil(state);
	else
		lua_pushstring(state, file->closed ? "closed file" : "file");
	return 1;
}

static int f_read(lua_State *state) {
	return readFormats(state, toOpenFile(state, 1), 2);
}

static int io_read(lua_State *state) {
	LuaFile *file = pushDefault(state, kDefaultInput);

	lua_insert(state, 1);
	return readFormats(state, file, 2);
}

static int f_write(lua_State *state) {
	if (!writeValues(state, toOpenFile(state, 1), 2))
		return pushError(state, nullptr, "Bad file descriptor", 9);

	lua_pushvalue(state, 1);
	return 1;
}

static int io_write(lua_State *state) {
	pushDefault(state, kDefaultOutput);
	lua_insert(state, 1);
	return f_write(state);
}

static int f_seek(lua_State *state) {
	static const int modes[] = {SEEK_SET, SEEK_CUR, SEEK_END};
	static const char *const names[] = {"set", "cur", "end", nullptr};
	ScriptFile *file = toOpenFile(state, 1)->file;
	const int mode = luaL_checkoption(state, 2, "cur", names);
	const lua_Number offset = luaL_optnumber(state, 3, 0);

	if (!file || !file->seek(static_cast<int64>(offset), modes[mode]))
		return pushError(state, nullptr, "Invalid argument", 22);

	lua_pushinteger(state, file->pos());
	return 1;
}

static int f_flush(lua_State *state) {
	LuaFile *file = toOpenFile(state, 1);

	if (file->file)
		file->file->flush();
	return pushTrue(state);
}

static int io_flush(lua_State *state) {
	LuaFile *file = pushDefault(state, kDefaultOutput);

	if (file->file)
		file->file->flush();
	return pushTrue(state);
}

static int f_setvbuf(lua_State *state) {
	toOpenFile(state, 1);
	return pushTrue(state);
}

/** The iterator of lines(): the upvalues are the file, whether to close it at the end, the number of formats and these. */
static int linesIterator(lua_State *state) {
	LuaFile *file = static_cast<LuaFile *>(lua_touserdata(state, lua_upvalueindex(1)));
	const int formats = static_cast<int>(lua_tointeger(state, lua_upvalueindex(3)));

	if (file->closed)
		return luaL_error(state, "file is already closed");

	lua_settop(state, 0);
	for (int i = 1; i <= formats; i++)
		lua_pushvalue(state, lua_upvalueindex(3 + i));

	const int results = readFormats(state, file, 1);

	if (lua_toboolean(state, -results))
		return results;

	if (lua_toboolean(state, lua_upvalueindex(2)))
		deleteFile(file);
	return 0;
}

/** Makes the iterator: the file is in the first slot, and the formats follow it. */
static int pushLines(lua_State *state, bool closeAtEnd) {
	const int formats = lua_gettop(state) - 1;

	lua_pushboolean(state, closeAtEnd);
	lua_insert(state, 2);
	lua_pushinteger(state, formats);
	lua_insert(state, 3);
	lua_pushcclosure(state, linesIterator, 3 + formats);
	return 1;
}

static int f_lines(lua_State *state) {
	toOpenFile(state, 1);
	return pushLines(state, false);
}

static int io_lines(lua_State *state) {
	if (lua_isnone(state, 1))
		lua_pushnil(state);

	if (lua_isnoneornil(state, 1)) {
		pushDefault(state, kDefaultInput);
		lua_replace(state, 1);
		return pushLines(state, false);
	}

	const char *name = luaL_checkstring(state, 1);

	if (!openFile(state, name, "r"))
		return raiseOpenError(state, name);

	lua_replace(state, 1);
	return pushLines(state, true);
}

static int io_popen(lua_State *state) {
	return pushError(state, luaL_checkstring(state, 1), "Function not implemented", 38);
}

/** The name of a new file in the temporary folder. */
static const char *pushTempName(lua_State *state) {
	static int number = 0;

	return lua_pushfstring(state, "%slua_%06d", wxGetAppTraitsStandardPaths().GetTempDir().mb_str().c_str(), ++number);
}

static int io_tmpfile(lua_State *state) {
	const char *name = pushTempName(state);

	return openFile(state, name, "w+b") ? 1 : pushOpenError(state, name);
}

static const luaL_Reg kIoFunctions[] = {
	{"close", io_close},
	{"flush", io_flush},
	{"input", io_input},
	{"lines", io_lines},
	{"open", io_open},
	{"output", io_output},
	{"popen", io_popen},
	{"read", io_read},
	{"tmpfile", io_tmpfile},
	{"type", io_type},
	{"write", io_write},
	{nullptr, nullptr}
};

static const luaL_Reg kFileMethods[] = {
	{"close", f_close},
	{"flush", f_flush},
	{"lines", f_lines},
	{"read", f_read},
	{"seek", f_seek},
	{"setvbuf", f_setvbuf},
	{"write", f_write},
	{"__gc", f_gc},
	{"__tostring", f_tostring},
	{nullptr, nullptr}
};

static void openIo(lua_State *state) {
	luaL_newmetatable(state, kFileHandle);
	lua_pushvalue(state, -1);
	lua_setfield(state, -2, "__index");
	luaL_setfuncs(state, kFileMethods, 0);
	lua_pop(state, 1);

	openLibrary(state, "io", kIoFunctions);

	newFile(state, true);
	lua_pushvalue(state, -1);
	lua_setfield(state, LUA_REGISTRYINDEX, kDefaultInput);
	lua_setfield(state, -2, "stdin");
	newFile(state, true);
	lua_pushvalue(state, -1);
	lua_setfield(state, LUA_REGISTRYINDEX, kDefaultOutput);
	lua_setfield(state, -2, "stdout");
	newFile(state, true);
	lua_setfield(state, -2, "stderr");
	lua_pop(state, 1);
}

// ---------------------------------------------------------------------------------------------------------------------
// os

static int os_clock(lua_State *state) {
	lua_pushnumber(state, g_system->getMillis() / 1000.0);
	return 1;
}

static void setField(lua_State *state, const char *key, int value) {
	lua_pushinteger(state, value);
	lua_setfield(state, -2, key);
}

/** A field of the table of os.time(); without a `fallback` it has to be there. */
static int getField(lua_State *state, const char *key, int fallback) {
	lua_getfield(state, 1, key);

	int result = fallback;

	if (lua_isnumber(state, -1))
		result = static_cast<int>(lua_tonumber(state, -1));
	else if (fallback < 0)
		return luaL_error(state, "field '%s' missing in date table", key);
	lua_pop(state, 1);
	return result;
}

// ScummVM only knows the local time, so times here are seconds since 1970 of the local clock

/** Days from 1970-01-01 to a date of the Gregorian calendar; `month` is 1 to 12. */
static int64 daysFromCivil(int64 year, int month, int64 day) {
	year -= month <= 2;

	const int64 era = (year >= 0 ? year : year - 399) / 400;
	const int64 yearOfEra = year - era * 400;
	const int64 dayOfYear = (153 * (month > 2 ? month - 3 : month + 9) + 2) / 5 + day - 1;
	const int64 dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;

	return era * 146097 + dayOfEra - 719468;
}

/** The seconds of a date and time; fields out of their range carry over, as with mktime(). */
static int64 secondsFromFields(int64 year, int64 month, int64 day, int64 hour, int64 minute, int64 second) {
	int64 month0 = month - 1;
	const int64 carry = (month0 >= 0 ? month0 : month0 - 11) / 12;

	month0 -= carry * 12;

	const int64 days = daysFromCivil(year + carry, static_cast<int>(month0) + 1, 1) + day - 1;

	return days * 86400 + hour * 3600 + minute * 60 + second;
}

/** The date and time of `seconds`, and the day of the year counted from 0. */
static void fieldsFromSeconds(int64 seconds, TimeDate &date, int &yearDay) {
	int64 days = seconds / 86400;
	int rest = static_cast<int>(seconds % 86400);

	if (rest < 0) {
		rest += 86400;
		days--;
	}

	const int64 shifted = days + 719468;
	const int64 era = (shifted >= 0 ? shifted : shifted - 146096) / 146097;
	const int64 dayOfEra = shifted - era * 146097;
	const int64 yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096) / 365;
	const int64 dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
	const int64 shiftedMonth = (5 * dayOfYear + 2) / 153;
	const int month = static_cast<int>(shiftedMonth < 10 ? shiftedMonth + 3 : shiftedMonth - 9);
	const int64 year = yearOfEra + era * 400 + (month <= 2);

	date.tm_year = static_cast<int>(year - 1900);
	date.tm_mon = month - 1;
	date.tm_mday = static_cast<int>(dayOfYear - (153 * shiftedMonth + 2) / 5 + 1);
	date.tm_hour = rest / 3600;
	date.tm_min = rest / 60 % 60;
	date.tm_sec = rest % 60;
	date.tm_wday = static_cast<int>((days % 7 + 11) % 7); // 1970-01-01 was a Thursday
	yearDay = static_cast<int>(days - daysFromCivil(year, 1, 1));
}

static int64 currentSeconds() {
	TimeDate now;
	g_system->getTimeAndDate(now);

	return secondsFromFields(now.tm_year + 1900, now.tm_mon + 1, now.tm_mday, now.tm_hour, now.tm_min, now.tm_sec);
}

/** Adds what strftime() makes of one conversion in the C locale. False if there is no such conversion. */
static bool formatDate(Common::String &result, char conversion, const TimeDate &date, int yearDay) {
	static const char *const days[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
	static const char *const months[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September",
	                                     "October", "November", "December"
	                                    };
	const char *day = days[date.tm_wday % 7];
	const char *month = months[date.tm_mon % 12];
	const int year = date.tm_year + 1900;
	const int hour12 = date.tm_hour % 12 ? date.tm_hour % 12 : 12;

	switch (conversion) {
	case 'a':
		result += Common::String(day, 3);
		break;
	case 'A':
		result += day;
		break;
	case 'b':
	case 'h':
		result += Common::String(month, 3);
		break;
	case 'B':
		result += month;
		break;
	case 'c':
		result += Common::String::format("%.3s %.3s %2d %02d:%02d:%02d %d", day, month, date.tm_mday, date.tm_hour, date.tm_min,
		                                 date.tm_sec, year);
		break;
	case 'd':
		result += Common::String::format("%02d", date.tm_mday);
		break;
	case 'D':
	case 'x':
		result += Common::String::format("%02d/%02d/%02d", date.tm_mon + 1, date.tm_mday, year % 100);
		break;
	case 'e':
		result += Common::String::format("%2d", date.tm_mday);
		break;
	case 'F':
		result += Common::String::format("%d-%02d-%02d", year, date.tm_mon + 1, date.tm_mday);
		break;
	case 'H':
		result += Common::String::format("%02d", date.tm_hour);
		break;
	case 'I':
		result += Common::String::format("%02d", hour12);
		break;
	case 'j':
		result += Common::String::format("%03d", yearDay + 1);
		break;
	case 'm':
		result += Common::String::format("%02d", date.tm_mon + 1);
		break;
	case 'M':
		result += Common::String::format("%02d", date.tm_min);
		break;
	case 'n':
		result += '\n';
		break;
	case 'p':
		result += date.tm_hour < 12 ? "AM" : "PM";
		break;
	case 'R':
		result += Common::String::format("%02d:%02d", date.tm_hour, date.tm_min);
		break;
	case 'S':
		result += Common::String::format("%02d", date.tm_sec);
		break;
	case 't':
		result += '\t';
		break;
	case 'T':
	case 'X':
		result += Common::String::format("%02d:%02d:%02d", date.tm_hour, date.tm_min, date.tm_sec);
		break;
	case 'U':
		result += Common::String::format("%02d", (yearDay + 7 - date.tm_wday) / 7);
		break;
	case 'w':
		result += Common::String::format("%d", date.tm_wday);
		break;
	case 'W':
		result += Common::String::format("%02d", (yearDay + 7 - (date.tm_wday + 6) % 7) / 7);
		break;
	case 'y':
		result += Common::String::format("%02d", year % 100);
		break;
	case 'Y':
		result += Common::String::format("%d", year);
		break;
	case 'Z':
		break;
	case '%':
		result += '%';
		break;
	default:
		return false;
	}

	return true;
}

static int os_date(lua_State *state) {
	const char *format = luaL_optstring(state, 1, "%c");
	const double when = lua_isnoneornil(state, 2) ? static_cast<double>(currentSeconds()) : luaL_checknumber(state, 2);

	// (the UTC that '!' asks for is not known)
	if (*format == '!')
		format++;

	// (some thirty million years each way)
	if (!(when > -1e15 && when < 1e15)) {
		lua_pushnil(state);
		return 1;
	}

	TimeDate date;
	int yearDay;
	fieldsFromSeconds(static_cast<int64>(when), date, yearDay);

	if (!strncmp(format, "*t", 2)) {
		lua_createtable(state, 0, 9);
		setField(state, "sec", date.tm_sec);
		setField(state, "min", date.tm_min);
		setField(state, "hour", date.tm_hour);
		setField(state, "day", date.tm_mday);
		setField(state, "month", date.tm_mon + 1);
		setField(state, "year", date.tm_year + 1900);
		setField(state, "wday", date.tm_wday + 1);
		setField(state, "yday", yearDay + 1);
		return 1;
	}

	char wrong = 0;

	{
		Common::String result;

		for (; *format && !wrong; format++) {
			if (*format != '%')
				result += *format;
			else if (!*++format)
				break;
			else if (!formatDate(result, *format, date, yearDay))
				wrong = *format;
		}
		lua_pushlstring(state, result.c_str(), result.size());
	}

	return wrong ? luaL_error(state, "invalid conversion specifier '%%%c'", wrong) : 1;
}

static int os_time(lua_State *state) {
	int64 result;

	if (lua_isnoneornil(state, 1)) {
		result = currentSeconds();
	} else {
		luaL_checktype(state, 1, LUA_TTABLE);

		const int year = getField(state, "year", -1);
		const int month = getField(state, "month", -1);
		const int day = getField(state, "day", -1);
		const int hour = getField(state, "hour", 12);
		const int minute = getField(state, "min", 0);
		const int second = getField(state, "sec", 0);

		result = secondsFromFields(year, month, day, hour, minute, second);
	}

	lua_pushinteger(state, static_cast<lua_Integer>(result));
	return 1;
}

static int os_difftime(lua_State *state) {
	lua_pushnumber(state, luaL_checknumber(state, 1) - luaL_optnumber(state, 2, 0));
	return 1;
}

static int os_getenv(lua_State *state) {
	luaL_checkstring(state, 1);
	lua_pushnil(state);
	return 1;
}

static int os_remove(lua_State *state) {
	const char *name = luaL_checkstring(state, 1);

	if (wxRemoveFile(utf(name)))
		return pushTrue(state);
	return pushOpenError(state, name);
}

/** Copies a file and removes the first. */
static bool moveFile(const char *from, const char *to) {
	wxFile in(utf(from));
	wxFile out;

	if (!in.IsOpened() || !out.Open(utf(to), wxString("w")))
		return false;

	Common::Array<byte> data(in.Length());

	if (!data.empty())
		out.Write(data.data(), in.Read(data.data(), data.size()));
	in.Close();
	out.Close();
	return wxRemoveFile(utf(from));
}

static int os_rename(lua_State *state) {
	const char *from = luaL_checkstring(state, 1);
	const char *to = luaL_checkstring(state, 2);

	if (!wxFile::Exists(utf(from)))
		return pushNotFound(state, from);

	// Scripts rename a file or a folder to itself to find out whether it exists
	if (strcmp(from, to) != 0 && (wxDir::Exists(utf(from)) || !moveFile(from, to)))
		return pushDenied(state, from);
	return pushTrue(state);
}

static int os_tmpname(lua_State *state) {
	pushTempName(state);
	return 1;
}

static int os_exit(lua_State *state) {
	Engine::quitGame();
	return luaL_error(state, "the game was ended by a script");
}

static int os_setlocale(lua_State *state) {
	const char *locale = luaL_optstring(state, 1, nullptr);

	if (!locale || !*locale || !strcmp(locale, "C"))
		lua_pushstring(state, "C");
	else
		lua_pushnil(state);
	return 1;
}

// There is no shell
static int os_execute(lua_State *state) {
	if (lua_isnoneornil(state, 1)) {
		lua_pushboolean(state, 0);
		return 1;
	}

	if (g_engineVersion == EngineVersion::k2009) {
		lua_pushinteger(state, 1);
		return 1;
	}

	lua_pushnil(state);
	lua_pushstring(state, "exit");
	lua_pushinteger(state, 1);
	return 3;
}

static const luaL_Reg kOsFunctions[] = {
	{"clock", os_clock},
	{"date", os_date},
	{"difftime", os_difftime},
	{"execute", os_execute},
	{"exit", os_exit},
	{"getenv", os_getenv},
	{"remove", os_remove},
	{"rename", os_rename},
	{"setlocale", os_setlocale},
	{"time", os_time},
	{"tmpname", os_tmpname},
	{nullptr, nullptr}
};

// ---------------------------------------------------------------------------------------------------------------------
// lfs (LuaFileSystem 1.6.3)

static int lfs_currentdir(lua_State *state) {
	lua_pushstring(state, wxFileName::GetCwd().mb_str().c_str());
	return 1;
}

static int lfs_chdir(lua_State *state) {
	const char *path = luaL_checkstring(state, 1);

	return !strcmp(path, ".") ? pushTrue(state) : pushDenied(state, path);
}

static int lfs_mkdir(lua_State *state) {
	const char *path = luaL_checkstring(state, 1);

	return wxFile::Exists(utf(path)) ? pushError(state, path, "File exists", 17) : pushDenied(state, path);
}

static int lfs_rmdir(lua_State *state) {
	const char *path = luaL_checkstring(state, 1);

	return wxDir::Exists(utf(path)) ? pushTrue(state) : pushNotFound(state, path);
}

/** The iterator of dir(): the upvalues are the table of the names and the next index. */
static int dirIterator(lua_State *state) {
	const int index = static_cast<int>(lua_tointeger(state, lua_upvalueindex(2)));

	lua_rawgeti(state, lua_upvalueindex(1), index);
	if (lua_isnil(state, -1))
		return 0;

	lua_pushinteger(state, index + 1);
	lua_replace(state, lua_upvalueindex(2));
	return 1;
}

static int lfs_dir(lua_State *state) {
	const char *path = luaL_checkstring(state, 1);

	if (!wxDir::Exists(utf(path)))
		return luaL_error(state, "cannot open %s: No such file or directory", path);

	lua_newtable(state);
	lua_pushstring(state, ".");
	lua_rawseti(state, -2, 1);
	lua_pushstring(state, "..");
	lua_rawseti(state, -2, 2);

	wxDir dir;
	wxString name;
	int count = 2;

	if (dir.Open(utf(path))) {
		for (bool more = dir.GetFirst(&name, wxString(), 0); more; more = dir.GetNext(&name)) {
			lua_pushstring(state, name.mb_str().c_str());
			lua_rawseti(state, -2, ++count);
		}
	}

	lua_pushinteger(state, 1);
	lua_pushcclosure(state, dirIterator, 2);
	return 1;
}

static int lfs_attributes(lua_State *state) {
	static const char *const numbers[] = {"dev", "ino", "uid", "gid", "rdev", "access", "modification", "change"};
	const char *path = luaL_checkstring(state, 1);
	const char *wanted = lua_isstring(state, 2) ? lua_tostring(state, 2) : nullptr;
	const bool isDir = wxDir::Exists(utf(path));

	if (!wxFile::Exists(utf(path)))
		return pushNotFound(state, path);

	lua_newtable(state);
	for (uint i = 0; i < ARRAYSIZE(numbers); i++)
		setField(state, numbers[i], 0);
	setField(state, "nlink", 1);
	setField(state, "size", isDir ? 0 : wxFile(utf(path)).Length());
	lua_pushstring(state, isDir ? "directory" : "file");
	lua_setfield(state, -2, "mode");
	lua_pushstring(state, isDir ? "rwxr-xr-x" : "rw-r--r--");
	lua_setfield(state, -2, "permissions");

	if (wanted) {
		lua_getfield(state, -1, wanted);
		if (lua_isnil(state, -1))
			return luaL_error(state, "invalid attribute name '%s'", wanted);
	}

	return 1;
}

static int lfs_touch(lua_State *state) {
	const char *path = luaL_checkstring(state, 1);

	return wxFile::Exists(utf(path)) ? pushTrue(state) : pushNotFound(state, path);
}

static const luaL_Reg kLfsFunctions[] = {
	{"attributes", lfs_attributes},
	{"chdir", lfs_chdir},
	{"currentdir", lfs_currentdir},
	{"dir", lfs_dir},
	{"mkdir", lfs_mkdir},
	{"rmdir", lfs_rmdir},
	{"symlinkattributes", lfs_attributes},
	{"touch", lfs_touch},
	{nullptr, nullptr}
};

static int openLfs(lua_State *state) {
	openLibrary(state, "lfs", kLfsFunctions);
	lua_pushliteral(state, "LuaFileSystem 1.6.3");
	lua_setfield(state, -2, "_VERSION");
	// (scripts leave the table among the global variables, which the savegames have)
	lua_pushstring(state, "LuaFileSystem 1.6.3, a library developed to complement the set of functions related to file systems "
		"offered by the standard Lua distribution");
	lua_setfield(state, -2, "_DESCRIPTION");
	return 1;
}

// ---------------------------------------------------------------------------------------------------------------------
// package and require

/** The file that the templates of `path` give for the module `name`; if there is none, pushes nil and the names tried. */
static bool pushFileOfModule(lua_State *state, const char *name, const char *path) {
	Common::String module(name);
	Common::String tried;

	module.replace('.', '/');

	while (*path) {
		const char *end = strchr(path, ';');
		const Common::String part = end ? Common::String(path, end - path) : Common::String(path);
		Common::String file;

		for (uint i = 0; i < part.size(); i++) {
			if (part[i] == '?')
				file += module;
			else
				file += part[i];
		}

		if (wxFile::Exists(utf(file.c_str())) && !wxDir::Exists(utf(file.c_str()))) {
			lua_pushstring(state, file.c_str());
			return true;
		}

		tried += "\n\tno file '" + file + "'";
		path = end ? end + 1 : path + part.size();
	}

	lua_pushnil(state);
	lua_pushstring(state, tried.c_str());
	return false;
}

static int package_searchpath(lua_State *state) {
	return pushFileOfModule(state, luaL_checkstring(state, 1), luaL_checkstring(state, 2)) ? 1 : 2;
}

/** luaL_loadfile(): leaves the function or a message, and gives a status that is not 0 for an error. */
int LuaLoadFile(lua_State *state, const char *fileName) {
	wxFile file(utf(fileName));

	if (!file.IsOpened()) {
		lua_pushfstring(state, "cannot open %s", fileName);
		return LUA_ERRFILE;
	}

	Common::Array<byte> data(file.Length());
	uint32 size = data.empty() ? 0 : file.Read(data.data(), data.size());
	const char *text = size ? reinterpret_cast<const char *>(data.data()) : "";

	// a byte order mark and a first line that starts with # are skipped
	if (size >= 3 && !memcmp(text, "\xEF\xBB\xBF", 3)) {
		text += 3;
		size -= 3;
	}
	if (size && *text == '#') {
		while (size && *text != '\n') {
			text++;
			size--;
		}
	}

	return luaL_loadbuffer(state, text, size, Common::String::format("@%s", fileName).c_str());
}

static int base_loadfile(lua_State *state) {
	if (LuaLoadFile(state, luaL_checkstring(state, 1)) != 0) {
		lua_pushnil(state);
		lua_insert(state, -2);
		return 2;
	}

	// loadfile(name, mode, env)
	if (!isLua54() && lua_istable(state, 3)) {
		lua_pushvalue(state, 3);
		lua_setfenv(state, -2);
	}
	return 1;
}

static int base_dofile(lua_State *state) {
	const char *name = luaL_checkstring(state, 1);
	const int top = lua_gettop(state);

	if (LuaLoadFile(state, name) != 0)
		return lua_error(state);

	lua_call(state, 0, LUA_MULTRET);
	return lua_gettop(state) - top;
}

// The searchers of require() give a loader and its second argument, or a text that says what was not found. Their
// upvalue is the table `package`.
static int searchPreload(lua_State *state) {
	const char *name = luaL_checkstring(state, 1);

	lua_getfield(state, lua_upvalueindex(1), "preload");
	lua_getfield(state, -1, name);
	if (lua_isnil(state, -1))
		lua_pushfstring(state, "\n\tno field package.preload['%s']", name);
	return 1;
}

static int searchFile(lua_State *state) {
	const char *name = luaL_checkstring(state, 1);

	lua_getfield(state, lua_upvalueindex(1), "path");
	if (!lua_isstring(state, -1))
		return luaL_error(state, "'package.path' must be a string");
	if (!pushFileOfModule(state, name, lua_tostring(state, -1)))
		return 1;

	const char *file = lua_tostring(state, -1);

	if (LuaLoadFile(state, file) != 0)
		return luaL_error(state, "error loading module '%s' from file '%s':\n\t%s", name, file, lua_tostring(state, -1));

	lua_insert(state, -2);
	return 2;
}

static int require(lua_State *state) {
	const char *name = luaL_checkstring(state, 1);

	lua_settop(state, 1);
	lua_getfield(state, LUA_REGISTRYINDEX, "_LOADED"); // 2
	lua_getfield(state, 2, name);
	if (lua_toboolean(state, -1))
		return 1;
	lua_settop(state, 2);

	lua_getfield(state, lua_upvalueindex(1), "searchers"); // 3
	if (!lua_istable(state, 3))
		return luaL_error(state, "'package.searchers' must be a table");

	lua_pushstring(state, ""); // 4: what was tried
	for (int i = 1;; i++) {
		lua_rawgeti(state, 3, i);
		if (lua_isnil(state, -1))
			return luaL_error(state, "module '%s' not found:%s", name, lua_tostring(state, 4));

		lua_pushvalue(state, 1);
		lua_call(state, 1, 2);
		if (lua_isfunction(state, -2))
			break;

		lua_pop(state, 1);
		if (lua_isstring(state, -1))
			lua_concat(state, 2);
		else
			lua_pop(state, 1);
	}

	// the loader and its second argument
	lua_pushvalue(state, 1);
	lua_insert(state, -2);
	lua_call(state, 2, 1);

	if (!lua_isnil(state, -1))
		lua_setfield(state, 2, name);

	lua_getfield(state, 2, name);
	if (lua_isnil(state, -1)) {
		lua_pushboolean(state, 1);
		lua_pushvalue(state, -1);
		lua_setfield(state, 2, name);
	}
	return 1;
}

/** package.seeall(module): the global variables are seen through the module. */
static int packageSeeall(lua_State *state) {
	luaL_checktype(state, 1, LUA_TTABLE);

	if (!lua_getmetatable(state, 1)) {
		lua_createtable(state, 0, 1);
		lua_pushvalue(state, -1);
		lua_setmetatable(state, 1);
	}

	lua_pushglobaltable(state);
	lua_setfield(state, -2, "__index");
	return 0;
}

/**
 * module(name, ...) of Lua 5.1: the table package.loaded[name] (or the global of that name, made if there is none) becomes
 * the environment of the function that calls it, with _M, _NAME and _PACKAGE in it; the functions that follow the name are
 * called with the table.
 */
static int module(lua_State *state) {
	const char *name = luaL_checkstring(state, 1);
	const int loaded = lua_gettop(state) + 1;

	lua_getfield(state, LUA_REGISTRYINDEX, "_LOADED");
	lua_getfield(state, loaded, name);

	if (!lua_istable(state, -1)) {
		lua_pop(state, 1);
		if (luaL_findtable(state, LUA_GLOBALSINDEX, name, 1) != nullptr)
			return luaL_error(state, "name conflict for module '%s'", name);

		lua_pushvalue(state, -1);
		lua_setfield(state, loaded, name);
	}

	lua_getfield(state, -1, "_NAME");
	if (lua_isnil(state, -1)) {
		const char *dot = strrchr(name, '.');

		lua_pop(state, 1);
		lua_pushvalue(state, -1);
		lua_setfield(state, -2, "_M");
		lua_pushstring(state, name);
		lua_setfield(state, -2, "_NAME");
		lua_pushlstring(state, name, dot ? static_cast<size_t>(dot - name + 1) : 0);
		lua_setfield(state, -2, "_PACKAGE");
	} else {
		lua_pop(state, 1);
	}

	lua_Debug caller;

	if (lua_getstack(state, 1, &caller) == 0 || lua_getinfo(state, "f", &caller) == 0)
		return luaL_error(state, "'module' not called from a Lua function");

	lua_pushvalue(state, -2);
	if (lua_setfenv(state, -2) == 0)
		return luaL_error(state, "'module' not called from a Lua function");
	lua_pop(state, 1);

	for (int i = 2; i < loaded; i++) {
		if (lua_isfunction(state, i)) {
			lua_pushvalue(state, i);
			lua_pushvalue(state, -2);
			lua_call(state, 1, 0);
		}
	}

	return 0;
}

static void pushWithPackage(lua_State *state, lua_CFunction function) {
	lua_pushvalue(state, 1);
	lua_pushcclosure(state, function, 1);
}

/** Gets a table of the registry, which is made if there is none. */
static void pushRegistryTable(lua_State *state, const char *name) {
	lua_getfield(state, LUA_REGISTRYINDEX, name);
	if (lua_istable(state, -1))
		return;

	lua_pop(state, 1);
	lua_newtable(state);
	lua_pushvalue(state, -1);
	lua_setfield(state, LUA_REGISTRYINDEX, name);
}

static const luaL_Reg kPackageFunctions[] = {
	{"searchpath", package_searchpath},
	{nullptr, nullptr}
};

// (a function for Lua, so that `package` is in its first slot)
static int openPackage(lua_State *state) {
	openLibrary(state, "package", kPackageFunctions);

	pushRegistryTable(state, "_PRELOAD");
	lua_setfield(state, 1, "preload");
	pushRegistryTable(state, "_LOADED");
	lua_setfield(state, 1, "loaded");
	lua_pushliteral(state, "./?.lua;./lua/?.lua");
	lua_setfield(state, 1, "path");
	lua_pushliteral(state, "");
	lua_setfield(state, 1, "cpath");
	lua_pushliteral(state, "/\n;\n?\n!\n-\n");
	lua_setfield(state, 1, "config");

	lua_newtable(state);
	pushWithPackage(state, searchPreload);
	lua_rawseti(state, -2, 1);
	pushWithPackage(state, searchFile);
	lua_rawseti(state, -2, 2);

	if (!isLua54()) {
		lua_pushvalue(state, -1);
		lua_setfield(state, 1, "loaders");
		lua_pushcfunction(state, packageSeeall);
		lua_setfield(state, 1, "seeall");
		lua_pushcfunction(state, module);
		lua_setglobal(state, "module");
	}

	lua_setfield(state, 1, "searchers");
	pushWithPackage(state, require);
	lua_setglobal(state, "require");
	return 0;
}

// ---------------------------------------------------------------------------------------------------------------------
// socket: the original has LuaSocket built in, of which the games use only the clock

static int socket_gettime(lua_State *state) {
	lua_pushnumber(state, lua_tonumber(state, lua_upvalueindex(1)) + g_system->getMillis() / 1000.0);
	return 1;
}

static int openSocket(lua_State *state) {
	lua_newtable(state);
	lua_pushnumber(state, static_cast<lua_Number>(currentSeconds()) - g_system->getMillis() / 1000.0);
	lua_pushcclosure(state, socket_gettime, 1);
	lua_setfield(state, -2, "gettime");
	return 1;
}

// ---------------------------------------------------------------------------------------------------------------------
// utf8: the original has the library lua-utf8
// TODO: its remaining functions, and characters beyond ASCII in the sets and dots of patterns

/** The code point at the start of s (up to `end`) and the bytes it takes; a byte that does not start a sequence is itself. */
static uint32 decodeUtf8(const char *s, const char *end, int &size) {
	unsigned char c = static_cast<unsigned char>(*s);
	int more = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : (c >= 0xC0) ? 1 : 0;
	uint32 code = (more == 0) ? c : (c & (0x3F >> more));

	size = 1;
	for (int i = 1; i <= more; i++) {
		if (s + i >= end || (static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) {
			size = 1;
			return c;
		}
		code = (code << 6) | (static_cast<unsigned char>(s[i]) & 0x3F);
	}
	size = more + 1;
	return code;
}

static void appendUtf8(Common::String &out, uint32 code) {
	if (code < 0x80) {
		out += static_cast<char>(code);
	} else if (code < 0x800) {
		out += static_cast<char>(0xC0 | (code >> 6));
		out += static_cast<char>(0x80 | (code & 0x3F));
	} else if (code < 0x10000) {
		out += static_cast<char>(0xE0 | (code >> 12));
		out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
		out += static_cast<char>(0x80 | (code & 0x3F));
	} else {
		out += static_cast<char>(0xF0 | (code >> 18));
		out += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
		out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
		out += static_cast<char>(0x80 | (code & 0x3F));
	}
}

static Common::Array<uint32> decodeAll(const char *s, size_t length) {
	Common::Array<uint32> codes;
	const char *end = s + length;

	while (s < end) {
		int size;

		codes.push_back(decodeUtf8(s, end, size));
		s += size;
	}
	return codes;
}

static Common::String encodeAll(const Common::Array<uint32> &codes, size_t from, size_t to) {
	Common::String out;

	for (size_t i = from; i < to; i++)
		appendUtf8(out, codes[i]);
	return out;
}

/** A place that counts from the end when negative, kept inside 0..count+1 (as Lua's string.sub does). */
static long utf8Place(long place, long count) {
	if (place < 0)
		place = count + place + 1;
	if (place < 0)
		place = 0;
	return place;
}

static int utf8_len(lua_State *state) {
	size_t length;
	const char *s = luaL_checklstring(state, 1, &length);
	Common::Array<uint32> codes = decodeAll(s, length);
	long count = static_cast<long>(codes.size());
	long from = utf8Place(luaL_optinteger(state, 2, 1), count);
	long to = utf8Place(luaL_optinteger(state, 3, -1), count);

	if (from < 1)
		from = 1;
	if (to > count)
		to = count;
	lua_pushinteger(state, to >= from ? to - from + 1 : 0);
	return 1;
}

static int utf8_sub(lua_State *state) {
	size_t length;
	const char *s = luaL_checklstring(state, 1, &length);
	Common::Array<uint32> codes = decodeAll(s, length);
	long count = static_cast<long>(codes.size());
	long from = utf8Place(luaL_optinteger(state, 2, 1), count);
	long to = utf8Place(luaL_optinteger(state, 3, -1), count);

	if (from < 1)
		from = 1;
	if (to > count)
		to = count;
	Common::String result = (from <= to) ? encodeAll(codes, from - 1, to) : Common::String();

	lua_pushlstring(state, result.c_str(), result.size());
	return 1;
}

static int utf8_char(lua_State *state) {
	int count = lua_gettop(state);
	Common::String result;

	for (int i = 1; i <= count; i++)
		appendUtf8(result, static_cast<uint32>(luaL_checkinteger(state, i)));
	lua_pushlstring(state, result.c_str(), result.size());
	return 1;
}

static int utf8_byte(lua_State *state) {
	size_t length;
	const char *s = luaL_checklstring(state, 1, &length);
	Common::Array<uint32> codes = decodeAll(s, length);
	long count = static_cast<long>(codes.size());
	long from = utf8Place(luaL_optinteger(state, 2, 1), count);
	long to = utf8Place(luaL_optinteger(state, 3, from), count);

	if (from < 1)
		from = 1;
	if (to > count)
		to = count;
	for (long i = from; i <= to; i++)
		lua_pushinteger(state, codes[i - 1]);
	return (to >= from) ? static_cast<int>(to - from + 1) : 0;
}

static int utf8_reverse(lua_State *state) {
	size_t length;
	const char *s = luaL_checklstring(state, 1, &length);
	Common::Array<uint32> codes = decodeAll(s, length);
	Common::String result;

	for (size_t i = codes.size(); i > 0; i--)
		appendUtf8(result, codes[i - 1]);
	lua_pushlstring(state, result.c_str(), result.size());
	return 1;
}

/** The case of a code point: ASCII, Latin-1, Latin Extended-A, Greek and Cyrillic (the original has the whole table of Unicode). */
static uint32 toLowerCode(uint32 code) {
	if (code < 0x80)
		return (code >= 'A' && code <= 'Z') ? code + 32 : code;
	if ((code >= 0xC0 && code <= 0xDE && code != 0xD7) || (code >= 0x391 && code <= 0x3A9) || (code >= 0x410 && code <= 0x42F))
		return code + 32;
	if (code >= 0x400 && code <= 0x40F)
		return code + 80;
	if (code >= 0x100 && code <= 0x17F && code != 0x130 && code != 0x131 && code != 0x138 && code != 0x149 && code != 0x178 &&
	        code != 0x17F) {
		bool oddIsUpper = (code >= 0x139 && code <= 0x148) || (code >= 0x179 && code <= 0x17E);

		return ((code & 1) == (oddIsUpper ? 1u : 0u)) ? code + 1 : code;
	}
	return code;
}

static uint32 toUpperCode(uint32 code) {
	if (code < 0x80)
		return (code >= 'a' && code <= 'z') ? code - 32 : code;
	if ((code >= 0xE0 && code <= 0xFE && code != 0xF7) || (code >= 0x3B1 && code <= 0x3C9 && code != 0x3C2) ||
	        (code >= 0x430 && code <= 0x44F))
		return code - 32;
	if (code >= 0x450 && code <= 0x45F)
		return code - 80;
	if (code == 0xFF)
		return 0x178;
	if (code >= 0x100 && code <= 0x17F && code != 0x130 && code != 0x131 && code != 0x138 && code != 0x149 && code != 0x178 &&
	        code != 0x17F) {
		bool oddIsUpper = (code >= 0x139 && code <= 0x148) || (code >= 0x179 && code <= 0x17E);

		return ((code & 1) == (oddIsUpper ? 0u : 1u)) ? code - 1 : code;
	}
	return code;
}

static int utf8Case(lua_State *state, bool upper) {
	size_t length;
	const char *s = luaL_checklstring(state, 1, &length);
	Common::Array<uint32> codes = decodeAll(s, length);

	for (uint32 &code : codes) {
		code = upper ? toUpperCode(code) : toLowerCode(code);
	}
	Common::String result = encodeAll(codes, 0, codes.size());

	lua_pushlstring(state, result.c_str(), result.size());
	return 1;
}

static int utf8_lower(lua_State *state) {
	return utf8Case(state, false);
}

static int utf8_upper(lua_State *state) {
	return utf8Case(state, true);
}


/** utf8.find(): string.find() with places in characters. */
static int utf8_find(lua_State *state) {
	size_t length;
	const char *s = luaL_checklstring(state, 1, &length);
	const char *end = s + length;
	const char *start = s;
	long init = static_cast<long>(luaL_optinteger(state, 3, 1));
	int size;

	if (init < 0) {
		long count = 0;

		for (const char *p = s; p < end; p += size, count++)
			decodeUtf8(p, end, size);
		init = MAX<long>(count + init + 1, 1);
	}

	for (long i = 1; i < init; i++, start += size) {
		if (start >= end) {
			lua_pushnil(state);
			return 1;
		}
		decodeUtf8(start, end, size);
	}

	lua_settop(state, 4);
	lua_pushinteger(state, start - s + 1);
	lua_replace(state, 3);
	lua_getglobal(state, "string");
	lua_getfield(state, -1, "find");
	lua_replace(state, 5);
	lua_insert(state, 1);
	lua_call(state, 4, LUA_MULTRET);

	if (lua_isnil(state, 1))
		return 1;

	// the end is the last byte of a character, so the characters up to it are counted
	for (int result = 1; result <= 2; result++) {
		const char *stop = s + lua_tointeger(state, result) - (result == 1 ? 1 : 0);
		int count = result == 1 ? 1 : 0;

		for (const char *p = s; p < stop; p += size, count++)
			decodeUtf8(p, end, size);
		lua_pushinteger(state, count);
		lua_replace(state, result);
	}

	return lua_gettop(state);
}

static const luaL_Reg kUtf8Functions[] = {
	{"byte", utf8_byte},
	{"find", utf8_find},
	{"lower", utf8_lower},
	{"reverse", utf8_reverse},
	{"sub", utf8_sub},
	{"upper", utf8_upper},
	{nullptr, nullptr}
};

// Lua 5.4 has its own
static const luaL_Reg kUtf8Functions51[] = {
	{"char", utf8_char},
	{"len", utf8_len},
	{nullptr, nullptr}
};

static void openUtf8(lua_State *state) {
	static const char *const same[] = {"format", "gmatch", "gsub", "match", "rep"};

	lua_getglobal(state, "utf8");
	if (!lua_istable(state, -1)) {
		lua_pop(state, 1);
		openLibrary(state, "utf8", kUtf8Functions51);
		lua_pushstring(state, "[%z\1-\x7F\xC2-\xF4][\x80-\xBF]*");
		lua_setfield(state, -2, "charpattern");
	}
	luaL_setfuncs(state, kUtf8Functions, 0);

	lua_getglobal(state, "string");
	for (uint i = 0; i < ARRAYSIZE(same); i++) {
		lua_getfield(state, -1, same[i]);
		lua_setfield(state, -3, same[i]);
	}
	lua_pop(state, 2);
}

// ---------------------------------------------------------------------------------------------------------------------

void OpenLuaStdLibs(lua_State *state) {
	openUtf8(state);
	openIo(state);

	openLibrary(state, "os", kOsFunctions);
	lua_pop(state, 1);

	lua_pushcfunction(state, openPackage);
	lua_call(state, 0, 0);
	lua_pushcfunction(state, base_loadfile);
	lua_setglobal(state, "loadfile");
	lua_pushcfunction(state, base_dofile);
	lua_setglobal(state, "dofile");

	// (Lua 5.1 opens it with the first require("lfs"))
	if (isLua54()) {
		openLfs(state);
		lua_pop(state, 1);
	} else {
		lua_getfield(state, LUA_REGISTRYINDEX, "_PRELOAD");
		lua_pushcfunction(state, openLfs);
		lua_setfield(state, -2, "lfs");
		lua_pushcfunction(state, openSocket);
		lua_setfield(state, -2, "socket");
		lua_pop(state, 1);
	}
}

} // End of namespace Visionnaire

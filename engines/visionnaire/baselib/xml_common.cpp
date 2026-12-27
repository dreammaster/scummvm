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

#include "visionnaire/baselib/xml_common.h"

#include <cstdlib>
#include <string>

#include "visionnaire/utils/diagnostics.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/baselib/xmlCommon.cpp";

int ConvertToInt(const char *begin, const char *end) {
	std::string text(begin, end);
	return (int)strtol(text.c_str(), nullptr, 10);
}

float ConvertToFloat(const char *begin, const char *end) {
	std::string text(begin, end);
	return (float)strtod(text.c_str(), nullptr);
}

bool ConvertToBool(const char *begin, const char *end) {
	if (end - begin == 1) {
		int c = *begin & ~0x20;
		if (c == 'F')
			return false;
		if (c == 'T')
			return true;
	}

	x_assert(false, "false", kSourceFile, 0x154);
	return false;
}

wxString ConvertToString(const char *begin, const char *end) {
	std::string text(begin, end);
	wxString result;
	toUTF(&result, text.c_str());
	return result;
}

wxFileName ConvertToFileName(const char *begin, const char *end) {
	std::string text(begin, end);
	wxString name;
	toUTF(&name, text.c_str());
	name.Replace(L"\\", L"/", true);

	wxFileName result(name.ToStdWstring());
	result.NormalizePath();
	return result;
}

long dtol(const char *text) {
	bool negative = (*text == '-');
	if (negative)
		text++;

	int value = 0;
	for (; *text; text++)
		value = value * 10 + (*text - '0');
	return negative ? -value : value;
}

void normalizepath(char *path) {
	for (; *path; path++) {
		if (*path == '\\')
			*path = '/';
	}
}

} // End of namespace Visionnaire

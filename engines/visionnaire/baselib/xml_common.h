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

#ifndef VISIONNAIRE_BASELIB_XML_COMMON_H
#define VISIONNAIRE_BASELIB_XML_COMMON_H

#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

/** The decimal value of the characters (strtol, base 10). */
int ConvertToInt(const char *begin, const char *end);
/** The value of the characters read with strtod, as a float. */
float ConvertToFloat(const char *begin, const char *end);
bool ConvertToBool(const char *begin, const char *end);
/** The characters as a (UTF-8 decoded) string. */
wxString ConvertToString(const char *begin, const char *end);
/** The characters as a file name, with any backslashes turned into forward
 *  slashes and the path normalized. */
wxFileName ConvertToFileName(const char *begin, const char *end);

/** Parses an optionally '-'-prefixed run of decimal digits; the characters
 *  aren't validated. */
long dtol(const char *text);
/** Turns every backslash into a forward slash, in place. */
void normalizepath(char *path);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_XML_COMMON_H

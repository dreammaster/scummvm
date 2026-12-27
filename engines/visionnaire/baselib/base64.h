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

#ifndef VISIONNAIRE_BASELIB_BASE64_H
#define VISIONNAIRE_BASELIB_BASE64_H

#include "common/str.h"

namespace Visionnaire {

/** The bytes of a base64 text (it ends at the first `=` or character that is not base64). */
Common::String base64_decode(const Common::String &text);
/** The base64 text of the bytes. */
Common::String base64_encode(const unsigned char *data, unsigned int length);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_BASE64_H

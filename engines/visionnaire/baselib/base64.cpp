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

#include "visionnaire/baselib/base64.h"

namespace Visionnaire {

static const char kAlphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static int base64Value(char c) {
	if (c >= 'A' && c <= 'Z')
		return c - 'A';

	if (c >= 'a' && c <= 'z')
		return c - 'a' + 26;

	if (c >= '0' && c <= '9')
		return c - '0' + 52;

	if (c == '+')
		return 62;

	if (c == '/')
		return 63;

	return -1;
}

Common::String base64_decode(const Common::String &text) {
	Common::String result;
	unsigned int accumulator = 0;
	int bits = 0;

	for (char c : text) {
		int value = base64Value(c);

		if (value < 0)
			break;

		accumulator = (accumulator << 6) | value;
		bits += 6;

		if (bits >= 8) {
			bits -= 8;
			result += static_cast<char>((accumulator >> bits) & 0xFF);
		}
	}

	return result;
}

Common::String base64_encode(const unsigned char *data, unsigned int length) {
	Common::String result;

	for (unsigned int i = 0; i < length; i += 3) {
		unsigned int chunk = data[i] << 16;
		unsigned int count = length - i;

		if (count > 1)
			chunk |= data[i + 1] << 8;

		if (count > 2)
			chunk |= data[i + 2];

		result += kAlphabet[(chunk >> 18) & 0x3F];
		result += kAlphabet[(chunk >> 12) & 0x3F];
		result += (count > 1) ? kAlphabet[(chunk >> 6) & 0x3F] : '=';
		result += (count > 2) ? kAlphabet[chunk & 0x3F] : '=';
	}

	return result;
}

} // End of namespace Visionnaire

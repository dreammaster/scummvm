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

#include "common/scummsys.h"

#include "visionnaire/baselib/sha1.h"

namespace Visionnaire {

static inline uint32 rotateLeft(uint32 value, int bits) {
	return (value << bits) | (value >> (32 - bits));
}

static void processBlock(const unsigned char *block, uint32 *state) {
	uint32 w[80];

	for (int i = 0; i < 16; i++) {
		w[i] = (static_cast<uint32>(block[4 * i]) << 24) | (static_cast<uint32>(block[4 * i + 1]) << 16) |
		       (static_cast<uint32>(block[4 * i + 2]) << 8) | static_cast<uint32>(block[4 * i + 3]);
	}

	for (int i = 16; i < 80; i++)
		w[i] = rotateLeft(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

	uint32 a = state[0];
	uint32 b = state[1];
	uint32 c = state[2];
	uint32 d = state[3];
	uint32 e = state[4];

	for (int i = 0; i < 80; i++) {
		uint32 f;
		uint32 k;

		if (i < 20) {
			f = (b & c) | (~b & d);
			k = 0x5A827999;
		} else if (i < 40) {
			f = b ^ c ^ d;
			k = 0x6ED9EBA1;
		} else if (i < 60) {
			f = (b & c) | (b & d) | (c & d);
			k = 0x8F1BBCDC;
		} else {
			f = b ^ c ^ d;
			k = 0xCA62C1D6;
		}

		uint32 temp = rotateLeft(a, 5) + f + e + k + w[i];

		e = d;
		d = c;
		c = rotateLeft(b, 30);
		b = a;
		a = temp;
	}

	state[0] += a;
	state[1] += b;
	state[2] += c;
	state[3] += d;
	state[4] += e;
}

void sha1::calc(const void *src, int bytelength, unsigned char *hash) {
	uint32 state[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
	const unsigned char *data = static_cast<const unsigned char *>(src);
	uint64 bits = static_cast<uint64>(bytelength) * 8;
	int offset = 0;

	for (; bytelength - offset >= 64; offset += 64)
		processBlock(data + offset, state);

	unsigned char tail[128];
	int rest = bytelength - offset;

	memset(tail, 0, sizeof(tail));
	memcpy(tail, data + offset, rest);
	tail[rest] = 0x80;

	int tailLength = (rest < 56) ? 64 : 128;

	for (int i = 0; i < 8; i++)
		tail[tailLength - 1 - i] = static_cast<unsigned char>(bits >> (8 * i));

	for (int i = 0; i < tailLength; i += 64)
		processBlock(tail + i, state);

	for (int i = 0; i < 5; i++) {
		hash[4 * i] = static_cast<unsigned char>(state[i] >> 24);
		hash[4 * i + 1] = static_cast<unsigned char>(state[i] >> 16);
		hash[4 * i + 2] = static_cast<unsigned char>(state[i] >> 8);
		hash[4 * i + 3] = static_cast<unsigned char>(state[i]);
	}
}

void sha1::toHexString(const unsigned char *hash, char *hexstring) {
	static const char kHex[] = "0123456789abcdef";

	for (int i = 0; i < 20; i++) {
		hexstring[2 * i] = kHex[hash[i] >> 4];
		hexstring[2 * i + 1] = kHex[hash[i] & 0xF];
	}

	hexstring[40] = '\0';
}

} // End of namespace Visionnaire

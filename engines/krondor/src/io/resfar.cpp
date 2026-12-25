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

#include <mem.h>
#include "krondor/src/include/structs.h"
#include "krondor/src/io/resfar.h"
#include "krondor/src/io/resource.h"

namespace Krondor {
namespace Src {

#define CHUNK_SIZE 128

long res_fread_far(void huge *dest, long size, long count, ResFile *file) {
	long remaining;
	int n;
	char buf[CHUNK_SIZE];

	remaining = size * count;
	while (remaining > 0) {
		n = remaining > sizeof(buf) ? sizeof(buf) : remaining;
		res_fread(buf, n, 1, file);
		_fmemcpy(dest, buf, n);
		*(unsigned char huge **)&dest += n;
		remaining -= n;
	}
	return count;
}

long res_fwrite_far(void huge *src, long size, long count, ResFile *file) {
	long remaining;
	char buf[CHUNK_SIZE];
	int n;

	remaining = size * count;
	while (remaining > 0) {
		n = remaining > sizeof(buf) ? sizeof(buf) : remaining;
		_fmemcpy(buf, src, n);
		res_fwrite(buf, n, 1, file);
		*(unsigned char huge **)&src += n;
		remaining -= n;
	}
	return remaining;
}

} // namespace Src
} // namespace Krondor

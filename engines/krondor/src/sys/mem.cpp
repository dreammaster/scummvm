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

#include <alloc.h>
#include <mem.h>
#include "krondor/src/include/structs.h"
#include "krondor/src/sys/mem.h"
#include "krondor/src/sys/farthunk.h"
#include "krondor/src/sys/panic.h"
#include "krondor/src/sys/dosmem.h"
#include "krondor/src/sys/farptr.h"

namespace Krondor {
namespace Src {

unsigned char _dgroup_lead_14a[2] = {0x00, 0x00};

char far g_skyHorizonStripsMemHdr[4] = {0x4d, 0x45, 0x4d};

void *galloc_safe_zcalloc(unsigned int size) {
	void *block;

	heapcheck() != -1 || panic_fatal_error_exit(g_skyHorizonStripsMemHdr, 34, "Heap Corrupt!");
	if (size == 0) {
		size++;
	}
	block = my_malloc(size);
	if (block != (void *)0) {
		memset(block, 0, size);
	}
	return block;
}

void galloc_zfree(void *ptr) {
	my_free(ptr);
}

unsigned char far *galloc_calloc_far(unsigned long size, int flags) {
	unsigned char huge *ptr;

	ptr = alloc_far(size, flags);

	if (ptr && size != 0xffffffffUL) {
		memset_far(ptr, 0, size);
	}
	return ptr;
}

void galloc_safe_farfree(void huge *ptr) {
	if (ptr) {
		_freemem(ptr);
	}
}

} // namespace Src
} // namespace Krondor

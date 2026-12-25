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

#include "krondor/src/stream/resload/relbuf.h"
#include "krondor/src/sys/farthunk.h"
#include "krondor/src/audio/res/pool.h"
#include "krondor/src/sys/dosmem.h"

namespace Krondor {
namespace Src {

void release_buffer(void far *ptr, int allocTag) {
	if (pool_is_managed_ptr((unsigned long)ptr) != 0)
		return;
	if (allocTag == 6 || allocTag == 8) {
		my_free((void *)ptr);
		return;
	}
	if (allocTag != 4) {
		_freemem(ptr);
	}
	return;
}

} // namespace Src
} // namespace Krondor

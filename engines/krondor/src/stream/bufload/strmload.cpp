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

#include "krondor/src/stream/bufload/strmload.h"
#include "krondor/src/audio/res/pool.h"
#include "krondor/src/stream/resload/relbuf.h"
#include "krondor/src/stream/codec/stream.h"

namespace Krondor {
namespace Src {

void far *stream_load_to_buffer(ResFile *file, unsigned long size, unsigned long *out_desc,
								unsigned short allocTag) {
	register int stream_id;
	unsigned long stream_size_full;
	void far *block_far;

	block_far = (void far *)0;
	if ((stream_id = stream_open(0, file, "r", size)) >= 0) {

		stream_size_full = stream_size(stream_id);

		if ((block_far = pool_acquire_buffer(stream_size_full, allocTag)) != (void far *)0) {

			if ((unsigned long)stream_read(stream_id, block_far, (unsigned short)stream_size_full) !=
				stream_size_full) {
				release_buffer(block_far, allocTag);
				block_far = (void far *)0;
			}
		}
		stream_close(stream_id);
	}
	if ((out_desc != (unsigned long *)0) && (block_far != (void far *)0)) {
		*out_desc = stream_size_full;
	}
	return block_far;
}

} // namespace Src
} // namespace Krondor

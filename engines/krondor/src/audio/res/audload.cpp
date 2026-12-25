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

#include "krondor/src/include/structs.h"
#include "krondor/src/audio/res/audresin.h"
#include "krondor/src/audio/res/audload.h"
#include "krondor/src/io/resource.h"
#include "krondor/src/io/resfar.h"
#include "krondor/src/audio/res/pool.h"
#include "krondor/src/stream/resload/relbuf.h"
#include "krondor/src/audio/res/audres.h"
#include "krondor/src/stream/bufload/strmload.h"

namespace Krondor {
namespace Src {

int music_chunk_load_and_link(ResFile *file, char mode) {
	long size;
	unsigned short out_size[2];
	AudioListNode far *node;
	unsigned short scratch;
	int allocTag;

	res_fread(&size, 4, 1, file);
	res_fread(&scratch, 2, 1, file);

	if ((node = pool_acquire_buffer(sizeof(AudioListNode), 3)) == 0)
		return 0;

	node->wId = scratch;
	res_fread(&scratch, 1, 1, file);
	*(unsigned short far *)&node->bPriority = (unsigned char)scratch;
	res_fread(&scratch, 1, 1, file);
	node->wFlags = (unsigned char)scratch;

	allocTag = (node->wFlags & 1) ? 4 : 7;

	size = size - 4;
	node->pData = 0;

	if (mode == 'c') {
		if ((node->pData = pool_acquire_buffer(size, allocTag)) == 0 ||
			res_fread_far(node->pData, size, 1, file) != 1) {
			release_buffer(node, 3);
			return 0;
		}
	} else if (g_nAudioStreamCodec != 0) {
		if ((node->pData = audres_load_chunk_by_mode(file, (unsigned)size,
													 (unsigned)((unsigned long)size >> 16),
													 (unsigned *)out_size, allocTag)) == 0) {
			release_buffer(node, 3);
			return 0;
		}
	} else {
		if ((node->pData =
				 stream_load_to_buffer(file, size, (unsigned long *)out_size, allocTag)) == 0) {
			release_buffer(node, 3);
			return 0;
		}
	}

	node->pNext = g_pActiveAudioListHead;
	node->wSortKey = out_size[0];
	g_pActiveAudioListHead = node;
	return 1;
}

} // namespace Src
} // namespace Krondor
